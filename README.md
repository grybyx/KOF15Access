# KOF15Access – Accessibility mod for THE KING OF FIGHTERS XV

> Pre-release (beta), version 0.1.8. Tested with the Steam version 2.52 in story mode, versus against the CPU and the menus.

**English** · [Deutsch](#kof15access--zugänglichkeits-mod-für-the-king-of-fighters-xv)

KOF15Access makes [THE KING OF FIGHTERS XV](https://store.steampowered.com/app/1498570/THE_KING_OF_FIGHTERS_XV/) playable for blind and visually impaired players. Menus are spoken with a Windows SAPI voice in the game's language, and sound cues tell you where your opponent is during a fight.

## About the game

THE KING OF FIGHTERS XV is SNK's 2D fighting game from 2022. You build a team of three fighters and fight 3-on-3 team battles. The cast is large and grows with DLC fighters. Besides the story mode it offers versus, training and missions, and online play with rollback netcode.

Steam: https://store.steampowered.com/app/1498570/THE_KING_OF_FIGHTERS_XV/

## Important: made for offline play

This mod is made for offline play: story, versus against the CPU or a friend on the same PC, training and all menus. It does not change any game files, but it hooks into the running game.

No anti-cheat system is known for THE KING OF FIGHTERS XV on PC, and I found no reports of players being banned for using mods. There is also no official statement from SNK that mods are allowed online. **If you play online with this or any other mod, you do so at your own risk. A ban cannot be ruled out.**

## Download

Get the latest ZIP from the [releases page](https://github.com/grybyx/KOF15Access/releases).

## Features

- Spoken mod menu before the very first start. Afterwards F11 (or View plus right stick click) opens it. Every function can be switched on or off there.
- Automatic language detection: the mod reads the game's language and speaks the mod menu and its own announcements in German if the game is German, otherwise in English. Texts from the game are spoken with a voice of the game's language, not the Windows default voice. The language is already known at the first start (from the last run, the Unreal settings or the game's Steam language).
- Reads menu selections with value, position and help text, dialogs, new screen texts, subtitles and story captions.
- Character select with fighter names, costume and color select, and the team order select (which button belongs to which fighter).
- Battle:
  - Locator tone from the opponent's side from "Ready, Go" of each round. Faster means closer, lower means the opponent is weakened, higher means the opponent is in the air.
  - Side switch: three bright bell tones from the opponent's direction (the spoken "opponent left/right" can be added in the mod menu).
  - Short falling tone when the opponent crouches (measured from the head height of his skeleton), opponent jump, hit and damage tones.
  - Low health warnings, power stocks, MAX mode, stun and guard crush, combo counts.
  - Round announcements with both fighters' names and a time warning.
- Ctrl or any controller button stops the current announcement (configurable).

## Installation

1. In Steam, right click the game, then choose Manage, Browse local files. The folder `THE KING OF FIGHTERS XV` opens.
2. Copy the folder `KOFXV` from the ZIP into it and confirm merging. Afterwards `KOFXV\Binaries\Win64` contains `xinput1_3.dll` and the folder `KOFAccess` next to `KOFXV-Win64-Shipping.exe`.
3. Start the game through Steam. On the first start the mod menu speaks before the game window appears. "Save and close" starts the game.

Requirements: Windows 10 or 11 with at least one SAPI voice (German and/or English voices recommended).

Uninstall: delete `xinput1_3.dll` and the folder `KOFAccess` from `KOFXV\Binaries\Win64`.

## Controls (short)

| Key | Function |
| --- | --- |
| F1 | Key help |
| F2 | Read the whole screen |
| F3 | Repeat selection |
| F4 | Opponent position |
| F5 | Battle status |
| F6 | Preview the tones |
| F7 / Shift+F7 | Speech rate |
| F8 | Locator on/off |
| F9 | Repeat last announcement |
| F10 or Ctrl | Stop speech |
| F11 | Mod menu |

Controller: right stick click = battle status, left stick click = opponent position, View plus right stick click = mod menu.

## Reporting bugs

Run `KOFAccess_Daten_sammeln.bat` in `KOFXV\Binaries\Win64\KOFAccess`. It puts a ZIP with the logs on your desktop. Turn on "Detailed log" in the mod menu before playing, and describe briefly what went wrong.

## Building

The mod is built on Linux without the Windows SDK: clang/lld (freestanding, own Win32 declarations), llvm-dlltool for the import libraries and Go for the 32-bit speech server. Run `./build.sh`; the results are in `out/`.

## License and credits

GPL-3.0, see [LICENSE](LICENSE). THE KING OF FIGHTERS XV is a trademark of SNK Corporation. This is an unofficial fan project.

Links:
- Donation: https://buymeacoffee.com/blindretrogamer/
- Accessibility Mods by Grybyx: https://github.com/grybyx/

---

# KOF15Access – Zugänglichkeits-Mod für THE KING OF FIGHTERS XV

> Vorabversion (Beta), Version 0.1.8. Getestet mit der Steam-Version 2.52 im Story-Modus, im Versus gegen die CPU und in den Menüs.

[English](#kof15access--accessibility-mod-for-the-king-of-fighters-xv) · **Deutsch**

KOF15Access macht [THE KING OF FIGHTERS XV](https://store.steampowered.com/app/1498570/THE_KING_OF_FIGHTERS_XV/) für blinde und sehbehinderte Spieler spielbar. Menüs werden mit einer Windows-SAPI-Stimme in der Sprache des Spiels gesprochen, und Töne zeigen dir im Kampf, wo dein Gegner steht.

## Über das Spiel

THE KING OF FIGHTERS XV ist SNKs 2D-Kampfspiel von 2022. Du stellst ein Team aus drei Kämpfern zusammen und trittst in 3-gegen-3-Teamkämpfen an. Die Kämpferauswahl ist groß und wächst mit DLC-Kämpfern. Neben dem Story-Modus gibt es Versus, Training und Missionen sowie Online-Kämpfe mit Rollback-Netcode.

Steam: https://store.steampowered.com/app/1498570/THE_KING_OF_FIGHTERS_XV/

## Wichtig: für das Offline-Spiel gedacht

Dieser Mod ist für das Offline-Spiel gedacht: Story, Versus gegen die CPU oder gegen jemanden am selben PC, Training und alle Menüs. Er verändert keine Spieldateien, hängt sich aber in das laufende Spiel ein.

Für THE KING OF FIGHTERS XV auf dem PC ist kein Anti-Cheat-System bekannt, und ich habe keine Berichte über Sperren wegen Mods gefunden. Es gibt aber auch keine offizielle Aussage von SNK, dass Mods online erlaubt sind. **Wer mit diesem oder einem anderen Mod online spielt, tut das auf eigenes Risiko. Eine Sperre ist nicht auszuschließen.**

## Download

Die neueste ZIP-Datei gibt es auf der [Release-Seite](https://github.com/grybyx/KOF15Access/releases).

## Funktionen

- Gesprochenes Mod-Menü vor dem allerersten Start. Danach öffnet F11 (oder Ansicht-Taste plus rechten Stick drücken) es. Dort lässt sich jede Funktion ein- und ausschalten.
- Automatische Spracherkennung: Der Mod liest die Sprache des Spiels und spricht Mod-Menü und eigene Ansagen auf Deutsch, wenn das Spiel deutsch ist, sonst auf Englisch. Texte aus dem Spiel werden mit einer Stimme der Spielsprache gesprochen, nicht mit der Windows-Standardstimme. Die Sprache ist schon beim ersten Start bekannt (vom letzten Start, aus den Unreal-Einstellungen oder aus der Steam-Sprache des Spiels).
- Liest Menüauswahl mit Wert, Position und Hilfetext, Dialoge, neue Bildschirmtexte, Untertitel und Story-Texte vor.
- Charakterauswahl mit Kämpfernamen, Kostüm- und Farbauswahl sowie die Reihenfolge der Teamkämpfer (welche Taste zu welchem Kämpfer gehört).
- Kampf:
  - Peilton von der Seite des Gegners ab „Ready, Go“ jeder Runde. Schneller heißt näher, tiefer heißt, der Gegner ist geschwächt, höher heißt, der Gegner ist in der Luft.
  - Seitenwechsel: drei helle Glockentöne aus der Richtung des Gegners (die Ansage „Gegner links/rechts“ lässt sich im Mod-Menü dazuschalten).
  - Kurzer fallender Ton, wenn der Gegner sich duckt (gemessen an der Kopfhöhe seines Skeletts), Töne für Sprung des Gegners, Treffer und Schaden.
  - Warnungen bei wenig Energie, Power-Balken, MAX-Modus, Benommenheit und Guard Crush, Combo-Zähler.
  - Rundenansagen mit den Namen beider Kämpfer und eine Zeitwarnung.
- Strg oder jede Controller-Taste unterbricht die aktuelle Ansage (einstellbar).

## Installation

1. In Steam mit der Kontexttaste auf das Spiel, dann „Verwalten“, „Lokale Dateien durchsuchen“. Der Ordner `THE KING OF FIGHTERS XV` öffnet sich.
2. Den Ordner `KOFXV` aus der ZIP-Datei hineinkopieren und das Zusammenführen bestätigen. Danach liegen in `KOFXV\Binaries\Win64` neben `KOFXV-Win64-Shipping.exe` die Datei `xinput1_3.dll` und der Ordner `KOFAccess`.
3. Das Spiel über Steam starten. Beim ersten Start spricht das Mod-Menü, bevor das Spielfenster erscheint. „Speichern und schließen“ startet das Spiel.

Voraussetzungen: Windows 10 oder 11 mit mindestens einer SAPI-Stimme (deutsche und/oder englische Stimmen empfohlen).

Deinstallation: `xinput1_3.dll` und den Ordner `KOFAccess` aus `KOFXV\Binaries\Win64` löschen.

## Steuerung (Kurzfassung)

| Taste | Funktion |
| --- | --- |
| F1 | Tastenübersicht |
| F2 | Ganzen Bildschirm vorlesen |
| F3 | Auswahl wiederholen |
| F4 | Position des Gegners |
| F5 | Kampfstatus |
| F6 | Töne vorhören |
| F7 / Umschalt+F7 | Sprechtempo |
| F8 | Peilton an/aus |
| F9 | Letzte Ansage wiederholen |
| F10 oder Strg | Sprache stoppen |
| F11 | Mod-Menü |

Controller: rechten Stick drücken = Kampfstatus, linken Stick drücken = Position des Gegners, Ansicht-Taste plus rechten Stick drücken = Mod-Menü.

## Fehler melden

`KOFAccess_Daten_sammeln.bat` in `KOFXV\Binaries\Win64\KOFAccess` starten. Sie legt eine ZIP-Datei mit den Protokollen auf den Desktop. Vor dem Spielen im Mod-Menü „Ausführliches Protokoll“ einschalten und kurz beschreiben, was nicht stimmte.

## Selbst bauen

Der Mod wird unter Linux ohne Windows-SDK gebaut: clang/lld (freestanding, eigene Win32-Deklarationen), llvm-dlltool für die Importbibliotheken und Go für den 32-Bit-Sprachserver. `./build.sh` ausführen; die Ergebnisse liegen in `out/`.

## Lizenz und Dank

GPL-3.0, siehe [LICENSE](LICENSE). THE KING OF FIGHTERS XV ist eine Marke der SNK Corporation. Dies ist ein inoffizielles Fanprojekt.

Links:
- Donation: https://buymeacoffee.com/blindretrogamer/
- Accessibility Mods by Grybyx: https://github.com/grybyx/
