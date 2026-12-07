KOFAccess 0.1.8 - Accessibility mod for THE KING OF FIGHTERS XV (Steam)
=======================================================================

New in version 0.1.8
--------------------
- Side switch: three bright bell tones from the opponent's direction. The announcement
  "opponent left/right" is now optional (mod menu, Battle, "Announce side switch": off, bells,
  bells and speech; default bells). The new side must be stable for 150 ms, so short
  overlaps no longer ring.
- New: tone when the opponent crouches (short falling tone from his side; F4 also says
  "crouching"). The mod measures the head height of the opponent's skeleton. Can be switched
  off in the mod menu ("Tone when opponent crouches").
- Menus: values like "NoFocus" or "Unselected" are no longer taken as a selection.
- Safer reading of game texts.
- Because of the new options the mod menu appears once at start.

New in version 0.1.7
--------------------
- Costume and color select after picking a fighter is spoken: on opening "Choose costume and
  color: costume Standard, color 1", then every change ("color 2").
- Team order select: names and buttons are read directly from the name plates
  (0.1.6 did not find them and said "fighter 1 in slot 1").
- Main menu: the whole list is no longer read when entering it.
- Values are no longer spoken twice ("1" followed by "CPU level, 1").
- Fighter names come from the game (0.1.5 said "<missing String Table Entry>").
- Fixed the bursts of errors in the log at scene and round changes.
- The game language is now known before the game starts (last detected language, Unreal settings
  or the Steam language of the game), so the first-start mod menu already speaks it.

Important: offline use
----------------------
This mod is made for offline play (story, versus against the CPU, training, menus). It does not
change game data, but it hooks into the running game. No anti-cheat is known for this game and
no bans because of mods were found, but online play with any mod is at your own risk.

What it does
------------
- Spoken mod menu before the very first start; afterwards F11 (or View plus right stick click) opens it.
- Reads menu selections with value and position, help texts, new screen texts, subtitles and story
  captions with a SAPI voice of the game's language (not the Windows default voice).
- Command lists: direction and button symbols become words ("quarter circle forward plus light punch").
- Battle: locator tone from the opponent's side from "Ready, Go" of each round (faster = closer,
  lower = opponent weakened, higher = opponent in the air),
  side switch (three bells), opponent crouch and jump, hit and damage tones, low health warnings, power stocks and MAX mode,
  stun and guard crush, combo counts, rounds with both fighters, time warning.
- Team order select: tells which button belongs to which fighter and confirms each press.
- Ctrl or any controller button stops the current announcement (button behaviour configurable).
- The mod speaks German if the game is German, otherwise English (can be fixed in the mod menu).

Installation
------------
1. In Steam: right click the game, Manage, Browse local files. The folder
   "THE KING OF FIGHTERS XV" opens.
2. Copy the folder "KOFXV" from this ZIP into it and confirm merging. Afterwards
   "KOFXV\Binaries\Win64" contains "xinput1_3.dll" and the folder "KOFAccess" next to
   "KOFXV-Win64-Shipping.exe".
3. Start the game through Steam. On the first start the mod menu speaks before the game window
   appears; "Save and close" starts the game.
Uninstall: delete "xinput1_3.dll" and the folder "KOFAccess" from "KOFXV\Binaries\Win64".

Mod menu
--------
Up/down (arrows, d-pad, left stick): select. Left/right: change value. Enter, Space or A: toggle or run.
F1 or Y: explain. Backspace, Escape or B: discard and close. F11: save and close. Ctrl: stop speech.

Keys in game
------------
F1 key help, F2 read screen, F3 repeat selection, F4 opponent position, F5 battle status,
F6 preview tones, F7 / Shift+F7 speech rate, F8 locator on/off, F9 repeat last announcement,
F10 or Ctrl stop speech, F11 mod menu, Ctrl+F12 write screen layout to the log.
Controller: click right stick (R3) battle status, click left stick (L3) opponent position,
View plus right stick click (Share plus R3) mod menu.

Sending data
------------
Run "KOFAccess_Daten_sammeln.bat" in "KOFXV\Binaries\Win64\KOFAccess". It puts a ZIP with date and
time in its name on your desktop. Turn on "Detailed log" in the mod menu before playing.

Links
-----
Donation: https://buymeacoffee.com/blindretrogamer/
Accessibility Mods by Grybyx: https://github.com/grybyx/


===========================================================================

KOFAccess 0.1.8 – Zugänglichkeits-Mod für THE KING OF FIGHTERS XV (Steam)
=========================================================================

Neu in Version 0.1.8
--------------------
- Seitenwechsel: drei helle Glockentöne aus der Richtung des Gegners. Die Ansage
  „Gegner links/rechts“ ist jetzt nur noch zuschaltbar (Mod-Menü, Kampf, „Seitenwechsel melden“:
  aus, Glockentöne, Glockentöne und Sprache; Vorgabe Glockentöne). Die neue Seite muss 150 ms
  stabil sein, kurzes Überlappen klingelt nicht mehr.
- Neu: Ton, wenn der Gegner sich duckt (kurzer fallender Ton von seiner Seite; F4 sagt dann
  auch „duckt“). Der Mod misst dazu die Kopfhöhe am Skelett des Gegners. Im Mod-Menü
  abschaltbar („Ton beim Ducken des Gegners“).
- Menüs: Werte wie „NoFocus“ oder „Unselected“ gelten nicht mehr als Auswahl.
- Spieltexte werden sicherer gelesen.
- Wegen der neuen Einstellungen erscheint das Mod-Menü einmal beim Start.

Neu in Version 0.1.7
--------------------
- Kostüm- und Farbauswahl nach der Figurenwahl wird jetzt gesprochen: beim Öffnen
  „Kostüm und Farbe wählen: Kostüm Standard, Farbe 1“, danach jede Änderung („Farbe 2“).
- Reihenfolge der Teamkämpfer: Namen und Tasten werden jetzt direkt aus den Namensschildern
  gelesen (0.1.6 fand sie nicht und sagte „Kämpfer 1 auf Platz 1“).
- Hauptmenü: Beim ersten Betreten wird nicht mehr die ganze Liste vorgelesen.
- Werte werden nicht mehr doppelt gesagt („1“ und danach „CPU-Level, 1“).
- Die Spielsprache ist jetzt schon vor dem Spielstart bekannt (zuletzt erkannte Sprache,
  Unreal-Einstellungen oder Steam-Sprache des Spiels), damit spricht schon das Mod-Menü beim
  ersten Start die Sprache des Spiels.

Wichtig: Offline-Nutzung
------------------------
Dieser Mod ist für das Offline-Spiel gedacht (Story, Versus gegen die CPU, Training, Menüs).
Er verändert keine Spieldateien, hängt sich aber in das laufende Spiel ein. Für dieses Spiel ist
kein Anti-Cheat-System bekannt, und es wurden keine Sperren wegen Mods gefunden. Online-Spiel mit
einem Mod geschieht trotzdem auf eigenes Risiko.

Neu in Version 0.1.6
--------------------
- Kämpfernamen: 0.1.5 sagte „<missing String Table Entry>“ statt der Namen, auch beim
  Rundenstart. Die Namen kommen jetzt aus einer anderen Spielfunktion, sonst aus der eigenen
  Liste. Namen von Zusatzkämpfern lernt der Mod zusätzlich in der Charakterauswahl.
- Reihenfolge der Teamkämpfer: Die Namensschilder werden jetzt auf mehreren Wegen gesucht
  (in 0.1.5 fand der Mod sie nicht und sagte „? auf Platz 1“). Ohne Namen sagt er „Kämpfer 1“ usw.
- Optionen: Beim Wechsel der Seite (z. B. zu ANZEIGE) werden die verdeckten anderen Seiten
  nicht mehr mitgelesen.
- Hauptmenü: Beim Zurückkehren wird nicht mehr die ganze Liste vorgelesen, nur der gewählte Punkt.
- Positionen zählen nur sichtbare Einträge (vorher „13 von 18“ nach „11 von 18“).
- Werte werden nicht mehr doppelt gesagt („CPU-Level, 1“ und danach „1“).
- Fehlerserien im Protokoll beim Szenen- und Rundenwechsel behoben: Der Mod las Speicher
  bereits gelöschter Spielobjekte. Das unterbrach kurz die Ansagen.

Neu in Version 0.1.5
--------------------
- Peilton erst ab „Ready, Go“ jeder Runde, nicht schon während Einlauf und Rundenansage.
- Peilton: Je schwächer der Gegner, desto tiefer der Ton (abschaltbar im Mod-Menü,
  „Ortung: Tonhöhe nach Gegnerenergie“). Das Tempo hängt jetzt stärker vom Abstand ab:
  ganz nah sehr schnell, auf Startabstand etwa drei Töne pro Sekunde, weit nur noch einer.
- Reihenfolge der Teamkämpfer: Der Mod sagt, welche Taste zu welchem Kämpfer gehört,
  zum Beispiel „King: Taste X. Athena: Taste A. Terry: Taste Y. Gegner: Isla, Heidern, Dolores.“
  Jeder Druck wird bestätigt („King auf Platz 1“), am Ende die ganze Reihenfolge.
  F3 wiederholt die Erklärung.
- Kämpfernamen kommen jetzt aus dem Spiel, auch für Zusatzkämpfer aus den DLCs.
- Charakterauswahl: Der Name wird nicht mehr doppelt gesagt („Terry“ und „TERRY BOGARD“).
- Verdeckte Fenster und unbenutzte Textvarianten werden nicht mehr vorgelesen
  (Ursache für Schnipsel wie „EIN“ im Hauptmenü). Das gilt auch für F2.
- Nach dem Kampf schweigt die Punktetafel (Bonus, Leben, Zeit, Gesamt);
  der Spruch des Siegers wird weiter vorgelesen.
- Beim Szenenwechsel pausiert die Auswertung kurz, das vermeidet die Fehlerserien im Protokoll.
- Wegen der neuen Einstellung erscheint das Mod-Menü nach dem Update einmal beim Start.

Neu in Version 0.1.4
--------------------
- Kampf: Seite des Gegners wird nicht mehr beim Kämpferwechsel im Teamkampf falsch gelernt
  (Ursache für „Piepen rechts, Gegner links“). Die Richtung wird einmal je Kampf aus der
  Startaufstellung gelernt; im Teamkampf wird der jeweils aktive Kämpfer verfolgt.
- Kampf: Profil, Fairplay-Punkte, Ranglisten und Pausenmenü werden nicht mehr vorgelesen.
  Menütexte schweigen während des Kampfs, außer in der Pause und nach dem Kampfende.
- Rundenansage mit richtiger Nummer; „Runde gewonnen“ und „Power“ nicht mehr doppelt.
- Menüs: keine „ItemName WBP…“-Ansagen mehr; „CPU-Level“ und ähnliche Fenster sagen nur noch
  den Wert statt des ganzen Fensters; kein ungewolltes Vorlesen des ganzen Hauptmenüs.
- Fehler beim Szenenwechsel schalten die Spielauswertung nicht mehr dauerhaft ab.

Neu in Version 0.1.3
--------------------
- Strg unterbricht die Sprache jetzt auch im Mod-Menü.
- Mod-Menü: neue Einträge „Donation“ und „Accessibility Mods by Grybyx“ vor „Speichern“ und
  „Verwerfen“; sie öffnen die Seiten im Browser. „Speichern und schließen“ steht zusätzlich am Ende.
- Controller-Einträge nennen auch die PlayStation-Namen (L3, R3, Share).
- Ausführliches Protokoll ist bei Neuinstallationen aus (bestehende Einstellung bleibt).
- Englische Anleitung: KOFAccess_README_EN.txt.

Neu in Version 0.1.2
--------------------
- Behoben: Die Stimmensuche war in 0.1.1 noch falsch (falsche Funktion der SAPI-Schnittstelle).
  Jetzt werden die installierten Stimmen wirklich gefunden und eine deutsche Stimme gezielt gewählt.
- Optionen und andere SNK-Menüs: Der gewählte Eintrag soll jetzt über die Auswahl-Animation des
  Spiels erkannt werden (noch ungetestet), mit Name, aktuellem Wert und Position (z. B. „Gesamtlautstärke, 70%, 1 von 7“).
  Änderst du einen Wert mit links und rechts, wird nur der neue Wert gesagt.
- Hilfetexte und Werte werden beim schnellen Blättern nicht mehr als „Zähler“ stummgeschaltet.
- Platzhalter, die das Spiel nie anzeigt, werden nicht mehr vorgelesen („@MenuItem“, „Text Block“,
  „ItemName WBP…“, „＠1“). Leere Einträge („, 1 von 4“) entfallen.
- Fenster, die nur im Hintergrund geladen sind (Profil, Folgen-Liste, Pausenmenü), sollen nicht
  mehr vorgelesen werden. Während des laufenden Kampfs schweigen Menü- und Bildschirmtexte ganz,
  außer im Pausenmenü und beim Ergebnis.
- Tastenhinweise werden verständlich: „B: Zurück“, „A: Bestätigen“, „Menü“ statt „Orange.XboxB, SpaceA“.
- Charakterauswahl: Nach jeder Bewegung wird der Name des Kämpfers sofort gesagt.
- Mehrere Auswahl-Meldungen auf einmal (z. B. „Ja, Nein, Ja, Nein“ beim Öffnen einer Abfrage) werden
  zu einer zusammengefasst.
- Kampf: Rundenbeginn wird erst angesagt, wenn beide Kämpfer feststehen („Runde 1: Ash gegen Isla“).

Neu in Version 0.1.1
--------------------
- Behoben: Der Sprachserver fand keine einzige SAPI-Stimme. Deshalb sprach bisher die
  Windows-Standardstimme statt einer Stimme der Spielsprache, und das Leiserstellen des Spiels
  während der Ansagen wirkte nicht. Jetzt wird wieder gezielt eine deutsche Stimme gewählt
  (einstellbar im Mod-Menü).
- Menüs: Der Mod liest den Cursor des Spiels direkt aus (SNKs „UnaryCursor“). Damit sollte
  das Blättern in Menüs wie der Benutzervereinbarung („Annehmen, 1 von 4“) angesagt werden.
- Zusätzliches Ersatzverfahren: Nach jedem Steuerkreuz-Druck sagt der Mod den Eintrag an,
  der sich in Druckrichtung verändert hat. Das greift auch in Menüs, die der Mod noch nicht kennt.
- Wird ein neues Fenster aktiv, liest der Mod Titel und Text einmal vor. Die erste Auswahl wird
  danach angehängt, statt den Text abzuschneiden.
- Neu: Jede Controller-Taste unterbricht die laufende Ansage (wie Strg). Einstellung im Mod-Menü
  „Controller-Taste unterbricht die Sprache“: aus, außer im Kampf (Standard), immer.
  „Außer im Kampf“, damit Hinweise wie „Gegner benommen“ beim Drücken nicht verschluckt werden.
- Wegen der neuen Einstellung erscheint das Mod-Menü nach dem Update einmal beim Start.
- Mehr Protokoll für die Weiterentwicklung (Aufbau der Menü-Widgets).

Neu in Version 0.1.0
--------------------
- Erste Fassung. Sie ist fertig gebaut, aber noch nicht im Spiel getestet.
- Gesprochenes Mod-Menü vor dem ersten Spielstart, danach jederzeit mit F11.
- Menüauswahl, Hilfetexte, neue Bildschirmtexte, Untertitel und Story-Texte werden vorgelesen,
  in einer SAPI-Stimme der Spielsprache (nicht der Windows-Standardstimme).
- Befehlslisten: Richtungs- und Tastensymbole werden in Worte übersetzt
  (zum Beispiel „Viertelkreis vorwärts plus leichter Schlag“).
- Kampf: Peilton zum Gegner (Seite, Nähe, in der Luft), Seitenwechsel, Sprung des Gegners,
  Treffer- und Schadenstöne, Energie-Warnungen, Power-Balken und MAX-Modus,
  Benommen und Deckungsbruch, Combo-Zähler, Runden, Kämpfer, Zeitwarnung.
- F5 sagt den Kampfstatus, F4 die Position des Gegners.

Installation
------------
1. Spielordner öffnen: In Steam mit der Kontexttaste auf das Spiel,
   „Verwalten“, „Lokale Dateien durchsuchen“. Es öffnet sich der Ordner
   „THE KING OF FIGHTERS XV“.
2. Den Ordner „KOFXV“ aus diesem ZIP in diesen Spielordner kopieren.
   Windows fragt, ob der Ordner zusammengeführt werden soll: mit Ja bestätigen.
   Danach liegen im Ordner „KOFXV\Binaries\Win64“ neben der Datei
   „KOFXV-Win64-Shipping.exe“ die Datei „xinput1_3.dll“ und der Ordner „KOFAccess“.
3. Spiel wie gewohnt über Steam starten.
   Beim ersten Start spricht der Mod sein Einrichtungsmenü, bevor das Spielfenster erscheint.
   Erst „Speichern und schließen“ startet das Spiel.

Falls ein Virenscanner die Dateien meldet: Beide Dateien sind selbst gebaut und nicht signiert.
Das ist bei Mods üblich. Bei Bedarf den Ordner als Ausnahme eintragen.

Deinstallation: „xinput1_3.dll“ und den Ordner „KOFAccess“ aus „KOFXV\Binaries\Win64“ löschen.

Mod-Menü
--------
Pfeil hoch und runter oder Steuerkreuz und linker Stick: Eintrag wählen.
Pfeil links und rechts oder Steuerkreuz links und rechts: Wert ändern.
Eingabe, Leertaste oder A: umschalten oder auslösen.
F1 oder Y: Eintrag erklären.
Rücktaste, Escape oder B: verwerfen und schließen.
F11: speichern und schließen.
Solange das Menü offen ist, bekommt das Spiel keine Eingaben. Im Kampf wird das Spiel angehalten
(nicht online, abschaltbar).

Tasten im Spiel
---------------
F1   Tastenübersicht
F2   Bildschirm vorlesen (alle sichtbaren Texte)
F3   Aktuelle Auswahl wiederholen
F4   Position des Gegners (Seite, Nähe, in der Luft)
F5   Kampfstatus (Energie, Power, Runde, Zeit, Siege)
F6   Töne vorhören
F7   Sprechtempo schneller, Umschalt+F7 langsamer
F8   Gegner-Ortung an oder aus
F9   Letzte Ansage wiederholen
F10 oder Strg   Sprache stoppen (jede Controller-Taste ebenso, einstellbar)
F11  Mod-Menü
Strg+F12   Bildschirmaufbau ins Protokoll schreiben (für die Weiterentwicklung)

Controller: rechten Stick drücken = Kampfstatus, linken Stick drücken = Gegnerposition,
Ansicht-Taste halten und rechten Stick drücken = Mod-Menü. Alles im Mod-Menü abschaltbar,
falls du die Stick-Tasten im Spiel belegt hast.

Die Töne
--------
Peilton: kurzer Ton von der Seite des Gegners, ab „Ready, Go“ jeder Runde.
         Schneller heißt näher. Tiefer heißt: der Gegner ist geschwächt (abschaltbar).
         Höherer Ton heißt: der Gegner ist in der Luft.
Seitenwechsel: drei helle Glockentöne aus der neuen Richtung des Gegners (auf Wunsch dazu
         „Gegner rechts“ oder „Gegner links“).
Gegner duckt: kurzer fallender Ton von seiner Seite.
Gegner springt: steigender Ton von seiner Seite.
Treffer: heller, kurzer Ton von der Seite des Gegners.
Schaden: tiefer, rauer Ton.
Power-Balken voll: zwei helle Töne, dazu „Power 2“.
MAX-Modus: steigender Gleitton.
Wenig Energie (abschaltbar): tiefer Puls alle zweieinhalb Sekunden.

Was du wissen solltest
----------------------
- Die Menüerkennung arbeitet mit mehreren Verfahren gleichzeitig. Wenn eine Menüauswahl
  nicht angesagt wird, hilft F2.
- Die Seite des Gegners wird zu Rundenbeginn gelernt: Spieler 1 steht links.
- Die Zeitwarnung kommt nur, wenn das Spiel die Zeit in Sekunden meldet.
- Online funktionieren Ansagen und Töne, das Spiel wird dort aber nie pausiert.

Daten für die Weiterentwicklung
-------------------------------
Nach dem Spielen im Ordner „KOFXV\Binaries\Win64\KOFAccess“ die Datei
„KOFAccess_Daten_sammeln.bat“ starten. Sie legt eine ZIP-Datei mit Datum und Uhrzeit
im Namen auf den Desktop. Diese ZIP schickst du mir, am besten mit einem Satz, was auffiel,
und der ungefähren Uhrzeit.

Links
-----
Donation: https://buymeacoffee.com/blindretrogamer/
Accessibility Mods by Grybyx: https://github.com/grybyx/
