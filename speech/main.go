// KOFAccessSpeech - 32-Bit-Sprachserver fuer KOFAccess
// SAPI-Stimme je Sprache, Ton-Mixer (waveOut), Audio-Ducking (Core Audio) fuer den Spielprozess.
// Befehle kommen zeilenweise ueber die Standardeingabe (UTF-8, Felder durch Tab getrennt):
//   S<flags>\t<lang>\t<text>   Sprechen. flags: i = Laufendes abbrechen, q = anhaengen. lang = LCID hex (407, 409 ...)
//   X                          Sprache stoppen
//   C\t<key>\t<value>          Einstellung: rate, volume, voice407 (Stimme je Sprache), duck, duckon, ducktones, pid, tonevol
//   B\tfreq\tms\tpan\tvol\twave\tendfreq\tdelay    Ton (wave: 0 Sinus, 1 Dreieck, 2 Rechteck, 3 Rauschen, 4 Glocke)
//   L\t<text>                  Protokollzeile
//   Q                          Beenden
package main

import (
	"bufio"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"runtime"
	"strconv"
	"strings"
	"sync"
	"syscall"
	"time"
	"unsafe"
)

var (
	ole32    = syscall.NewLazyDLL("ole32.dll")
	winmm    = syscall.NewLazyDLL("winmm.dll")
	kernel32 = syscall.NewLazyDLL("kernel32.dll")

	pCoInitializeEx   = ole32.NewProc("CoInitializeEx")
	pCoCreateInstance = ole32.NewProc("CoCreateInstance")
	pCoTaskMemFree    = ole32.NewProc("CoTaskMemFree")

	pWaveOutOpen            = winmm.NewProc("waveOutOpen")
	pWaveOutPrepareHeader   = winmm.NewProc("waveOutPrepareHeader")
	pWaveOutWrite           = winmm.NewProc("waveOutWrite")
	pWaveOutReset           = winmm.NewProc("waveOutReset")
	pWaveOutUnprepareHeader = winmm.NewProc("waveOutUnprepareHeader")
	pWaveOutClose           = winmm.NewProc("waveOutClose")
	pGetCurrentProcessId    = kernel32.NewProc("GetCurrentProcessId")
)

type GUID struct {
	D1 uint32
	D2 uint16
	D3 uint16
	D4 [8]byte
}

func mkguid(s string) GUID {
	// "XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX"
	s = strings.Trim(s, "{}")
	var g GUID
	p := strings.Split(s, "-")
	v, _ := strconv.ParseUint(p[0], 16, 32)
	g.D1 = uint32(v)
	v, _ = strconv.ParseUint(p[1], 16, 16)
	g.D2 = uint16(v)
	v, _ = strconv.ParseUint(p[2], 16, 16)
	g.D3 = uint16(v)
	rest := p[3] + p[4]
	for i := 0; i < 8; i++ {
		b, _ := strconv.ParseUint(rest[i*2:i*2+2], 16, 8)
		g.D4[i] = byte(b)
	}
	return g
}

var (
	CLSID_SpVoice               = mkguid("96749377-3391-11D2-9EE3-00C04F797396")
	IID_ISpVoice                = mkguid("6C44DF74-72B9-4992-A1EC-EF996E0422D4")
	CLSID_SpObjectTokenCategory = mkguid("A910187F-0C7A-45AC-92CC-59EDAFB77B53")
	IID_ISpObjectTokenCategory  = mkguid("2D3D3845-39AF-4850-BBF9-40B49780011D")
	CLSID_MMDeviceEnumerator    = mkguid("BCDE0395-E52F-467C-8E3D-C4579291692E")
	IID_IMMDeviceEnumerator     = mkguid("A95664D2-9614-4F35-A746-DE8DB63617E6")
	IID_IAudioSessionManager2   = mkguid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F")
	IID_IAudioSessionControl2   = mkguid("BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D")
	IID_ISimpleAudioVolume      = mkguid("87CE5498-68D6-44E5-9215-6DA47EF883D8")
)

// Zeiger, die als uintptr uebergeben werden, muessen auf dem Heap liegen (sonst verschiebt Go den Stack
// und COM schreibt Rueckgabewerte ins Leere - Fehler in 0.1.0: keine Stimmen gefunden).
//
//go:uintptrescapes
func vcall(obj uintptr, idx int, args ...uintptr) uintptr {
	if obj == 0 {
		return 0x80004003
	}
	vtbl := *(*uintptr)(unsafe.Pointer(obj))
	fn := *(*uintptr)(unsafe.Pointer(vtbl + uintptr(idx)*unsafe.Sizeof(uintptr(0))))
	a := make([]uintptr, 0, len(args)+1)
	a = append(a, obj)
	a = append(a, args...)
	r, _, _ := syscall.SyscallN(fn, a...)
	return r
}
func release(obj uintptr) {
	if obj != 0 {
		vcall(obj, 2)
	}
}
func failed(hr uintptr) bool { return int32(hr) < 0 }

func wstr(s string) *uint16 {
	p, err := syscall.UTF16PtrFromString(s)
	if err != nil {
		p, _ = syscall.UTF16PtrFromString(strings.ReplaceAll(s, "\x00", " "))
	}
	return p
}
func fromW(p uintptr) string {
	if p == 0 {
		return ""
	}
	var u []uint16
	for i := 0; i < 4096; i++ {
		c := *(*uint16)(unsafe.Pointer(p + uintptr(i)*2))
		if c == 0 {
			break
		}
		u = append(u, c)
	}
	return syscall.UTF16ToString(u)
}

// ---------------------------------------------------------------- Protokoll
var logMu sync.Mutex
var logFile *os.File

func logf(f string, a ...interface{}) {
	logMu.Lock()
	defer logMu.Unlock()
	if logFile == nil {
		return
	}
	fmt.Fprintf(logFile, "%s %s\r\n", time.Now().Format("15:04:05.000"), fmt.Sprintf(f, a...))
}

// ---------------------------------------------------------------- SAPI
type voiceInfo struct {
	token uintptr
	name  string // Attribut Name
	desc  string // Beschreibung (Standardwert)
	langs []string
}

var voices []voiceInfo

func enumCategory(path string) {
	var cat uintptr
	hr, _, _ := pCoCreateInstance.Call(uintptr(unsafe.Pointer(&CLSID_SpObjectTokenCategory)), 0, 1|4, uintptr(unsafe.Pointer(&IID_ISpObjectTokenCategory)), uintptr(unsafe.Pointer(&cat)))
	if failed(hr) || cat == 0 {
		logf("Kategorie nicht erzeugt %x", hr)
		return
	}
	defer release(cat)
	if failed(vcall(cat, 15, uintptr(unsafe.Pointer(wstr(path))), 0)) {
		logf("Kategorie %s fehlt", path)
		return
	}
	var en uintptr
	// ISpObjectTokenCategory: 15 SetId, 16 GetId, 17 GetDataKey, 18 EnumTokens (0.1.1 rief faelschlich 17 auf)
	if hr := vcall(cat, 18, 0, 0, uintptr(unsafe.Pointer(&en))); failed(hr) || en == 0 {
		logf("EnumTokens %s fehlgeschlagen: %x", path, hr)
		return
	}
	defer release(en)
	var n uint32
	vcall(en, 8, uintptr(unsafe.Pointer(&n)))
	for i := uint32(0); i < n; i++ {
		var tok uintptr
		if failed(vcall(en, 7, uintptr(i), uintptr(unsafe.Pointer(&tok)))) || tok == 0 {
			continue
		}
		var pdesc uintptr
		vcall(tok, 6, 0, uintptr(unsafe.Pointer(&pdesc)))
		desc := fromW(pdesc)
		if pdesc != 0 {
			pCoTaskMemFree.Call(pdesc)
		}
		var attr uintptr
		name, lang := "", ""
		if !failed(vcall(tok, 9, uintptr(unsafe.Pointer(wstr("Attributes"))), uintptr(unsafe.Pointer(&attr)))) && attr != 0 {
			var p uintptr
			if !failed(vcall(attr, 6, uintptr(unsafe.Pointer(wstr("Name"))), uintptr(unsafe.Pointer(&p)))) {
				name = fromW(p)
				pCoTaskMemFree.Call(p)
			}
			p = 0
			if !failed(vcall(attr, 6, uintptr(unsafe.Pointer(wstr("Language"))), uintptr(unsafe.Pointer(&p)))) {
				lang = fromW(p)
				pCoTaskMemFree.Call(p)
			}
			release(attr)
		}
		if name == "" {
			name = desc
		}
		dup := false
		for _, v := range voices {
			if strings.EqualFold(v.name, name) {
				dup = true
			}
		}
		if dup {
			release(tok)
			continue
		}
		var ls []string
		for _, l := range strings.Split(lang, ";") {
			l = strings.ToLower(strings.TrimSpace(l))
			l = strings.TrimLeft(l, "0")
			if l != "" {
				ls = append(ls, l)
			}
		}
		voices = append(voices, voiceInfo{token: tok, name: name, desc: desc, langs: ls})
		logf("Stimme: %s [%s] (%s)", name, strings.Join(ls, ","), path)
	}
}

func primaryLang(l string) uint64 {
	v, _ := strconv.ParseUint(l, 16, 32)
	return v & 0x3ff
}

// sucht die Stimme fuer eine Sprache: zuerst die eingestellte, dann gleiche Sprache exakt, dann gleiche Hauptsprache
func findVoice(lang string, wanted string) int {
	lang = strings.TrimLeft(strings.ToLower(lang), "0")
	if wanted != "" {
		for i, v := range voices {
			if strings.EqualFold(v.name, wanted) {
				for _, l := range v.langs {
					if primaryLang(l) == primaryLang(lang) {
						return i
					}
				}
			}
		}
	}
	for i, v := range voices {
		for _, l := range v.langs {
			if l == lang {
				return i
			}
		}
	}
	for i, v := range voices {
		for _, l := range v.langs {
			if primaryLang(l) == primaryLang(lang) {
				return i
			}
		}
	}
	return -1
}

type speakReq struct {
	flags string
	lang  string
	text  string
}

var (
	cmdCh      = make(chan []string, 256)
	speaking   bool
	speakingMu sync.Mutex
)

func setSpeaking(b bool) {
	speakingMu.Lock()
	speaking = b
	speakingMu.Unlock()
}
func isSpeaking() bool {
	speakingMu.Lock()
	defer speakingMu.Unlock()
	return speaking
}

func xmlEscape(s string) string {
	r := strings.NewReplacer("&", "&amp;", "<", "&lt;", ">", "&gt;")
	return r.Replace(s)
}

func sapiLoop(dir string) {
	runtime.LockOSThread()
	pCoInitializeEx.Call(0, 2) // apartment
	enumCategory(`HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices`)
	enumCategory(`HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech_OneCore\Voices`)
	enumCategory(`HKEY_CURRENT_USER\SOFTWARE\Microsoft\Speech\Voices`)
	// Stimmenliste fuer das Mod-Menue
	var sb strings.Builder
	sb.WriteString("\xEF\xBB\xBF")
	for _, v := range voices {
		sb.WriteString(v.name + "\t" + strings.Join(v.langs, ";") + "\r\n")
	}
	os.WriteFile(filepath.Join(dir, "KOFAccessVoices.txt"), []byte(sb.String()), 0644)
	logf("%d Stimmen gefunden", len(voices))

	var voice uintptr
	hr, _, _ := pCoCreateInstance.Call(uintptr(unsafe.Pointer(&CLSID_SpVoice)), 0, 1|4, uintptr(unsafe.Pointer(&IID_ISpVoice)), uintptr(unsafe.Pointer(&voice)))
	if failed(hr) || voice == 0 {
		logf("SpVoice nicht erzeugt: %x", hr)
	}
	rate := 2
	volume := 100
	wantedVoice := map[string]string{}
	curVoice := -1
	badVoice := map[int]bool{}
	missingLogged := map[string]bool{}
	if voice != 0 {
		vcall(voice, 28, uintptr(int32(rate)))
		vcall(voice, 30, uintptr(uint16(volume)))
	}
	duck := newDucker()
	status := make([]byte, 128)
	tick := time.NewTicker(40 * time.Millisecond)
	defer tick.Stop()
	for {
		select {
		case c, ok := <-cmdCh:
			if !ok {
				duck.restore()
				return
			}
			switch c[0][0] {
			case 'S':
				if voice == 0 || len(c) < 3 {
					continue
				}
				flags := c[0][1:]
				lang := c[1]
				text := c[2]
				if lang != "" && lang != "-" {
					key := strings.TrimLeft(strings.ToLower(lang), "0")
					idx := findVoice(lang, wantedVoice[key])
					if idx < 0 && !missingLogged[key] {
						missingLogged[key] = true
						logf("Keine SAPI-Stimme fuer Sprache %s installiert, die bisherige Stimme bleibt", lang)
					}
					if idx >= 0 && idx != curVoice && !badVoice[idx] {
						if strings.Contains(flags, "i") {
							vcall(voice, 20, uintptr(unsafe.Pointer(wstr(""))), 2|1, 0)
						}
						if !failed(vcall(voice, 18, voices[idx].token)) {
							curVoice = idx
							logf("Stimme gewechselt: %s", voices[idx].name)
						} else {
							badVoice[idx] = true
							logf("Stimme %s laesst sich nicht setzen", voices[idx].name)
							// naechste passende Stimme
							for j, v := range voices {
								if badVoice[j] {
									continue
								}
								ok := false
								for _, l := range v.langs {
									if primaryLang(l) == primaryLang(key) {
										ok = true
									}
								}
								if ok && !failed(vcall(voice, 18, v.token)) {
									curVoice = j
									logf("Ersatzstimme: %s", v.name)
									break
								}
							}
						}
					}
				}
				f := uintptr(1 | 0x10) // async, kein XML
				if strings.Contains(flags, "i") {
					f |= 2
				}
				vcall(voice, 20, uintptr(unsafe.Pointer(wstr(text))), f, 0)
				setSpeaking(true)
			case 'X':
				if voice != 0 {
					vcall(voice, 20, uintptr(unsafe.Pointer(wstr(""))), 2|1, 0)
				}
			case 'C':
				if len(c) < 3 {
					continue
				}
				k, v := c[1], c[2]
				n, _ := strconv.Atoi(v)
				switch {
				case k == "rate":
					rate = n
					if voice != 0 {
						vcall(voice, 28, uintptr(int32(rate)))
					}
				case k == "volume":
					volume = n
					if voice != 0 {
						vcall(voice, 30, uintptr(uint16(volume)))
					}
				case strings.HasPrefix(k, "voice"):
					wantedVoice[strings.TrimLeft(strings.ToLower(k[5:]), "0")] = v
					curVoice = -1
				case k == "duck":
					duck.level = float32(n) / 100
				case k == "duckon":
					duck.onSpeech = n != 0
				case k == "ducktones":
					duck.onTones = n != 0
				case k == "pid":
					duck.pid = uint32(n)
				case k == "tonevol":
					mixer.setVolume(float64(n) / 100)
				}
			}
		case <-tick.C:
			if voice != 0 && isSpeaking() {
				vcall(voice, 22, uintptr(unsafe.Pointer(&status[0])), 0)
				st := *(*uint32)(unsafe.Pointer(&status[12]))
				if st != 2 {
					setSpeaking(false)
				}
			}
			duck.update(isSpeaking(), mixer.active())
		}
	}
}

// ---------------------------------------------------------------- Ducking (Core Audio)
type session struct {
	vol  uintptr
	orig float32
}
type ducker struct {
	pid      uint32
	level    float32
	onSpeech bool
	onTones  bool
	cur      float32 // 1 = normal
	sessions []session
	lastEnum time.Time
	failedAt time.Time
}

func newDucker() *ducker {
	return &ducker{level: 0.6, onSpeech: true, cur: 1}
}

func (d *ducker) enum() {
	for _, s := range d.sessions {
		release(s.vol)
	}
	d.sessions = nil
	if d.pid == 0 {
		return
	}
	var en uintptr
	hr, _, _ := pCoCreateInstance.Call(uintptr(unsafe.Pointer(&CLSID_MMDeviceEnumerator)), 0, 1|4, uintptr(unsafe.Pointer(&IID_IMMDeviceEnumerator)), uintptr(unsafe.Pointer(&en)))
	if failed(hr) || en == 0 {
		return
	}
	defer release(en)
	var dev uintptr
	if failed(vcall(en, 4, 0, 1, uintptr(unsafe.Pointer(&dev)))) || dev == 0 {
		return
	}
	defer release(dev)
	var mgr uintptr
	if failed(vcall(dev, 3, uintptr(unsafe.Pointer(&IID_IAudioSessionManager2)), 1|4|16, 0, uintptr(unsafe.Pointer(&mgr)))) || mgr == 0 {
		return
	}
	defer release(mgr)
	var se uintptr
	if failed(vcall(mgr, 5, uintptr(unsafe.Pointer(&se)))) || se == 0 {
		return
	}
	defer release(se)
	var n int32
	vcall(se, 3, uintptr(unsafe.Pointer(&n)))
	for i := int32(0); i < n; i++ {
		var ctl uintptr
		if failed(vcall(se, 4, uintptr(i), uintptr(unsafe.Pointer(&ctl)))) || ctl == 0 {
			continue
		}
		var ctl2 uintptr
		if !failed(vcall(ctl, 0, uintptr(unsafe.Pointer(&IID_IAudioSessionControl2)), uintptr(unsafe.Pointer(&ctl2)))) && ctl2 != 0 {
			var pid uint32
			vcall(ctl2, 14, uintptr(unsafe.Pointer(&pid)))
			if pid == d.pid {
				var sv uintptr
				if !failed(vcall(ctl2, 0, uintptr(unsafe.Pointer(&IID_ISimpleAudioVolume)), uintptr(unsafe.Pointer(&sv)))) && sv != 0 {
					var v float32
					vcall(sv, 4, uintptr(unsafe.Pointer(&v)))
					d.sessions = append(d.sessions, session{vol: sv, orig: v})
				}
			}
			release(ctl2)
		}
		release(ctl)
	}
	d.lastEnum = time.Now()
}

func (d *ducker) apply(f float32) {
	for _, s := range d.sessions {
		v := s.orig * f
		vcall(s.vol, 3, uintptr(math.Float32bits(v)), 0)
	}
}

func (d *ducker) update(speech, tones bool) {
	want := (speech && d.onSpeech) || (tones && d.onTones)
	target := float32(1)
	if want {
		target = d.level
	}
	if d.cur == target {
		if !want && len(d.sessions) > 0 && time.Since(d.lastEnum) > 3*time.Second {
			for _, s := range d.sessions {
				release(s.vol)
			}
			d.sessions = nil
		}
		return
	}
	if len(d.sessions) == 0 || time.Since(d.lastEnum) > 5*time.Second {
		if d.cur == 1 { // nur im Normalzustand neu einlesen, sonst stimmt die Ausgangslautstaerke nicht
			d.enum()
		}
	}
	if want {
		d.cur = target // sofort leiser
	} else {
		d.cur += 0.1 // sanft wieder lauter
		if d.cur > 1 {
			d.cur = 1
		}
	}
	d.apply(d.cur)
}

func (d *ducker) restore() {
	d.apply(1)
}

// ---------------------------------------------------------------- Ton-Mixer (waveOut)
const sampleRate = 44100
const bufFrames = 882 // 20 ms
const nBufs = 4

type tone struct {
	f0, f1   float64
	dur      int // Samples
	pos      int
	delay    int
	pan      float64
	vol      float64
	wave     int
	phase    float64
	phase2   float64 // Oberton der Glocke
	noiseVal float64
	seed     uint32
}

type mixerT struct {
	mu     sync.Mutex
	tones  []*tone
	volume float64
	last   time.Time
}

var mixer = &mixerT{volume: 0.7}

func (m *mixerT) setVolume(v float64) {
	m.mu.Lock()
	m.volume = v
	m.mu.Unlock()
}
func (m *mixerT) add(t *tone) {
	m.mu.Lock()
	if len(m.tones) < 64 {
		m.tones = append(m.tones, t)
	}
	m.last = time.Now()
	m.mu.Unlock()
}
func (m *mixerT) active() bool {
	m.mu.Lock()
	defer m.mu.Unlock()
	return len(m.tones) > 0 || time.Since(m.last) < 150*time.Millisecond
}

func (m *mixerT) render(out []int16) {
	buf := make([]float64, len(out))
	m.mu.Lock()
	keep := m.tones[:0]
	gv := m.volume
	for _, t := range m.tones {
		lg := math.Sqrt(0.5 * (1 - t.pan))
		rg := math.Sqrt(0.5 * (1 + t.pan))
		for i := 0; i < len(out)/2; i++ {
			if t.delay > 0 {
				t.delay--
				continue
			}
			if t.pos >= t.dur {
				break
			}
			fr := float64(t.pos) / float64(t.dur)
			f := t.f0 + (t.f1-t.f0)*fr
			t.phase += f / sampleRate
			if t.phase >= 1 {
				t.phase -= math.Floor(t.phase)
			}
			var s float64
			switch t.wave {
			case 1:
				s = 4*math.Abs(t.phase-0.5) - 1
			case 2:
				if t.phase < 0.5 {
					s = 0.6
				} else {
					s = -0.6
				}
			case 3:
				// Rauschen, mit Tonhoehe als grober Tiefpass
				if t.pos%int(math.Max(1, sampleRate/(f*2))) == 0 {
					t.seed = t.seed*1664525 + 1013904223
					t.noiseVal = float64(int32(t.seed))/2147483648.0
				}
				s = t.noiseVal * 0.7
			case 4:
				// Glocke: Grundton + 2,76-facher Oberton, exponentiell abklingend
				t.phase2 += f * 2.76 / sampleRate
				if t.phase2 >= 1 {
					t.phase2 -= math.Floor(t.phase2)
				}
				el := float64(t.pos) / sampleRate
				s = (0.75*math.Sin(2*math.Pi*t.phase)*math.Exp(-el*9) + 0.35*math.Sin(2*math.Pi*t.phase2)*math.Exp(-el*18))
			default:
				s = math.Sin(2 * math.Pi * t.phase)
			}
			// Huellkurve
			a := 1.0
			att := sampleRate * 4 / 1000
			rel := sampleRate * 12 / 1000
			if t.pos < att {
				a = float64(t.pos) / float64(att)
			}
			if t.dur-t.pos < rel {
				a = math.Min(a, float64(t.dur-t.pos)/float64(rel))
			}
			s *= a * t.vol * gv * 0.5
			buf[i*2] += s * lg
			buf[i*2+1] += s * rg
			t.pos++
		}
		if t.pos < t.dur {
			keep = append(keep, t)
		}
	}
	m.tones = keep
	m.mu.Unlock()
	for i, v := range buf {
		if v > 1 {
			v = 1
		} else if v < -1 {
			v = -1
		}
		out[i] = int16(v * 32000)
	}
}

type waveHdr struct {
	lpData          uintptr
	dwBufferLength  uint32
	dwBytesRecorded uint32
	dwUser          uintptr
	dwFlags         uint32
	dwLoops         uint32
	lpNext          uintptr
	reserved        uintptr
}

type waveFormatEx struct {
	wFormatTag      uint16
	nChannels       uint16
	nSamplesPerSec  uint32
	nAvgBytesPerSec uint32
	nBlockAlign     uint16
	wBitsPerSample  uint16
	cbSize          uint16
}

func mixerLoop() {
	runtime.LockOSThread()
	wf := waveFormatEx{1, 2, sampleRate, sampleRate * 4, 4, 16, 0}
	var h uintptr
	r, _, _ := pWaveOutOpen.Call(uintptr(unsafe.Pointer(&h)), 0xFFFFFFFF, uintptr(unsafe.Pointer(&wf)), 0, 0, 0)
	if r != 0 {
		logf("waveOutOpen Fehler %d", r)
		return
	}
	bufs := make([][]int16, nBufs)
	hdrs := make([]*waveHdr, nBufs)
	for i := range bufs {
		bufs[i] = make([]int16, bufFrames*2)
		hdrs[i] = &waveHdr{lpData: uintptr(unsafe.Pointer(&bufs[i][0])), dwBufferLength: bufFrames * 4}
		pWaveOutPrepareHeader.Call(h, uintptr(unsafe.Pointer(hdrs[i])), unsafe.Sizeof(waveHdr{}))
		hdrs[i].dwFlags |= 1 // WHDR_DONE, damit es sofort gefuellt wird
	}
	for {
		did := false
		for i := range hdrs {
			if hdrs[i].dwFlags&1 != 0 {
				mixer.render(bufs[i])
				hdrs[i].dwFlags &^= 1
				pWaveOutWrite.Call(h, uintptr(unsafe.Pointer(hdrs[i])), unsafe.Sizeof(waveHdr{}))
				did = true
			}
		}
		if !did {
			time.Sleep(3 * time.Millisecond)
		}
		runtime.KeepAlive(bufs)
	}
}

func parseTone(c []string) {
	g := func(i int, d float64) float64 {
		if i < len(c) {
			if v, err := strconv.ParseFloat(strings.Replace(c[i], ",", ".", 1), 64); err == nil {
				return v
			}
		}
		return d
	}
	f := g(1, 440)
	ms := g(2, 100)
	t := &tone{f0: f, f1: g(6, f), dur: int(ms * sampleRate / 1000), pan: math.Max(-1, math.Min(1, g(3, 0))), vol: math.Max(0, math.Min(2, g(4, 1))), wave: int(g(5, 0)), delay: int(g(7, 0) * sampleRate / 1000), seed: uint32(time.Now().UnixNano())}
	if t.dur < 10 {
		t.dur = 10
	}
	mixer.add(t)
}

func main() {
	exe, _ := os.Executable()
	dir := filepath.Dir(exe)
	logFile, _ = os.Create(filepath.Join(dir, "KOFAccessSpeech.log"))
	pid, _, _ := pGetCurrentProcessId.Call()
	logf("KOFAccessSpeech 0.1.3 gestartet, PID %d", pid)
	go mixerLoop()
	done := make(chan bool)
	go func() { sapiLoop(dir); done <- true }()
	rd := bufio.NewReaderSize(os.Stdin, 65536)
	for {
		line, err := rd.ReadString('\n')
		line = strings.TrimRight(line, "\r\n")
		if line != "" {
			c := strings.Split(line, "\t")
			switch c[0][0] {
			case 'B':
				parseTone(c)
			case 'L':
				if len(c) > 1 {
					logf("Mod: %s", strings.Join(c[1:], " "))
				}
			case 'Q':
				err = fmt.Errorf("quit")
			default:
				cmdCh <- c
			}
		}
		if err != nil {
			break
		}
	}
	close(cmdCh)
	select {
	case <-done:
	case <-time.After(2 * time.Second):
	}
	logf("Ende")
}
