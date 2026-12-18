# Rift

Eigenes Firmware-Projekt für den **M5Stack M5StickS3** und das **LilyGO T-Embed CC1101 / CC1101 Plus** mit eigenem Design: Drehendes **Portal** als Boot-Logo, in der Mitte steht **RIFT**.

Funktional ist Rift die Vereinigung aus zwei Firmwares:

- **[Bruce](https://github.com/brucedevices/firmware)** (AGPL-3.0) – WiFi, BLE, IR, BadUSB, JS-Interpreter, Dateimanager, WebUI, …
- **[Momentum S3](https://github.com/s3-hacks/momentum-s3)** (GPL-3.0) – Universal-Fernbedienungen, Bad KB, Snake, Dice, Flashlight, …

![Boot-Animation](docs/boot.gif)

*(Vorschau aus dem echten Renderer-Code, `tools/portal_preview.cpp` – so läuft die Boot-Animation auf dem Stick.)*

## Das Design

Alles, was man sieht, wird von Rift selbst gezeichnet (`overlay/src/modules/rift/`), nicht von Bruces Oberfläche:

| | |
|---|---|
| **Start** | Das Portal ist der Start: Es erscheint, sobald die gespeicherten Einstellungen geladen sind (Bruchteil einer Sekunde nach dem Einschalten), und zwar gleich in der eingestellten **Drehrichtung** und den eigenen **Farben**. Danach läuft es **parallel zur restlichen Initialisierung**. Es gibt keinen „Booting“-Text und keine zusätzliche Wartezeit danach. Ist alles bereit, fliegt die Ansicht ins Portal und das Hauptmenü erscheint. Jede Taste überspringt das Ende, mit „Instant Boot“ entfällt es ganz. |
| **Farben** | Portal-Cyan (`#46E0FF`), Violett (`#9B4DFF`), schwarzer Hintergrund; Fehler rot, Warnung bernstein, Erfolg mint. |
| **Hauptmenü** | Eigenes „Orbit“-Menü: Alle Einträge sitzen als Punkte auf einem Ring, der sich so dreht, dass der gewählte oben steht. In der Mitte sein Icon (eigener Icon-Satz), rechts Name und eine kurze Beschreibung. |
| **Untermenüs** | Zeigt immer nur 1–3 Einträge auf einmal (nicht die volle Liste wie bei Bruce), wählbar in zwei Layouts – siehe **Listen-Layout** unten. |
| **Listen** | Gewählter Eintrag als Umriss-Kapsel statt gefülltem Balken. |
| **Meldungen** | Dunkle Platte mit Farbbalken links (rot/bernstein/cyan/mint) statt buntem Streifen. Fortschrittsmeldungen nutzen dieselbe Platte. |
| **Statusleiste** | **RIFT** mittig oben, Akku (5 Segmente + Prozent) rechts, WLAN-Symbol links – nur wenn WLAN an ist (daneben ein Bluetooth-Symbol bei bestehender Verbindung). Violetter Rahmen mit cyanfarbenen Eck-Klammern. |
| **Schriftart** | Eigene Schriften statt Bruces Pixel-Font: **Orbitron** für Titel/Überschriften, **DejaVu** für Fließtext – auf jedem Rift-Bildschirm (Menüs, Titel, Fußzeilen, Meldungen). |
| **Namen** | Überall Rift: Info-Bildschirm, BLE-Name, Web-UI, WLAN-AP (`RiftNet` / `riftportal`), Ordner (`/RiftIR`, `/RiftPCAP`, …) und Konfigurationsdatei (`rift.conf`). |

### Farben

**Setup → Colors** stellt Primär- und Sekundärfarbe unabhängig voneinander ein: Jede über eine Palette von ~15 Farben (jeder Eintrag in seiner echten Farbe dargestellt, aktuelle Wahl mit Häkchen). Für einen exakten eigenen Farbton bleibt **Advanced (RGB)** – Bruces bestehender Kanal-für-Kanal-Regler – erhalten.

### Listen-Layout

**Setup → Display & UI → List Layout** schaltet für **alle** Rift-Untermenüs um:

- **Vertikal (Rail)** – Standard. Gewählter Eintrag in der Mitte, bis zu zwei Nachbarn darüber/darunter an einer Schiene, Scroll-Leiste rechts.
- **Horizontal (1/Seite)** – nur der gewählte Eintrag, groß, mit Pfeilen links/rechts; Vorgänger/Nachfolger stehen klein darunter. Nächster/Vorheriger blättert durch.

Gilt auch für Module, die bisher ihre eigene winzige Liste gezeichnet haben: **BLE → Bad BLE → BLE Spam** (Angriffstyp wählen, dann Gerät/Meldung) läuft jetzt über dasselbe Rift-Menü statt über eine eigene kleine Schriftzeile mit Scrollbalken.

### Schriftart

**Setup → Display & UI → Font**:

- **Rift** (Standard) – Orbitron für Titel/Überschriften.
- **Minimal** – ein schlichter, dünnerer Schriftschnitt (Roboto Thin) für Titel/Überschriften statt Orbitron.

Fließtext (Beschreibungen, Listen, Meldungen) bleibt in beiden Fällen bei DejaVu.

### Boot-Animation in den eigenen Farben

Das Portal beim Start übernimmt automatisch die unter **Setup → Colors** gewählten Farben, und zwar ab dem ersten Bild: der innere, helle Rand in Primär-, der äußere Rand/Kern/Textschimmer in Sekundärfarbe. Bei Standardfarben bleibt es Cyan/Violett wie bisher.

![Boot-Animation mit Standardfarben](docs/boot_colors_default.png)
![Boot-Animation, Beispiel Rot/Grün](docs/boot_colors_variant1.png)
![Boot-Animation, Beispiel Gelb/Blau](docs/boot_colors_variant2.png)

Menüs, Icons, Farbpalette und Listen-Layout:

![Hauptmenü](docs/ui_main_menu.png)
![Untermenüs – u. a. Farbpalette und Listen-Layout, vertikal und horizontal](docs/ui_submenus.png)
![Universal Remotes](docs/ui_remote.png)
![Meldungen](docs/ui_dialogs.png)

*(Die Bilder entstehen am PC aus dem echten Zeichencode gegen einen Mock-Bildschirm: `tools/uipreview/run.sh`. Die Schriftart darin ist nur ein Platzhalter (eine PC-Monospace-Schrift) – Layout und Text sind real, Orbitron/DejaVu gibt es nur auf dem Stick, weil die Vorschau M5GFX nicht einbindet.)*

## Menü-Aufbau

Rift ordnet die Funktionen nach dem, was man tut, nicht nach Chips. Hardware, die der Stick nicht hat, steckt in **Modules**.

| Hauptmenü | Inhalt |
|---|---|
| **Play** | Snake, Dice, Flashlight |
| **Remote** | **Universal Remotes** (alle Geräte einer Datenbank durchprobieren), TV-B-Gone, eigene IR-Dateien, IR lernen, IR-Jammer |
| **Net** | WLAN: verbinden, Access-Point, Scans, Angriffe, Evil Portal, Sniffer, … |
| **Link** | Bluetooth: Scan, Spam, Media-Befehle, Presenter, Sniffer, … |
| **Keys** | Alle Tastatur-/HID-Funktionen an einem Ort: BadUSB, USB-Tastatur, Bad BLE, BLE-Tastatur, USB-Clicker, U2F |
| **Files** | Dateimanager (Flash), WebUI zum Hochladen per Handy, Mass Storage |
| **Scripts** | JavaScript-Interpreter |
| **Clock** | Uhr und Timer |
| **Tools** | QR-Codes, Mikrofon, iButton, … |
| **Modules** | Zubehör: RF, NRF24, LoRa, FM, Ethernet, GPS, RFID, Wire Tools |
| **Setup** | Display, Töne, **Colors** (Primär-/Sekundärfarbe), **List Layout** (vertikal/horizontal), **Font** (Rift/Minimal), Menü-Stil, Zeit, WLAN-AP, **Info** (Version, Bedienung, Speicher) |

Die Funktionen stammen aus den beiden Quellfirmwares: Universal Remotes, Snake, Dice, Flashlight und Bad KB kommen von Momentum S3, alles andere von Bruce (siehe Credits).

## Unterstützte Geräte

| Gerät | Datei | Hinweise |
|---|---|---|
| **M5Stack M5StickS3** | `Rift-M5StickS3.bin` | 2 Tasten, keine SD-Karte, RF/NRF24/… nur als Zubehör unter **Modules** |
| **LilyGO T-Embed CC1101** und **CC1101 Plus** | `Rift-TEmbed-CC1101.bin` | Drehrad + Taste, 320×170-Display, SD-Karte. Der **CC1101 (Sub-GHz)** ist eingebaut und steht deshalb als eigener Punkt **RF** im Hauptmenü (direkt nach **Remote**). Der NRF24 des Plus liegt unter **Modules → NRF24**. Basis ist Bruces Board-Profil `lilygo-t-embed-cc1101`, das beide Versionen abdeckt. |

Die Bildschirmtexte (Bedienhinweise, Info-Seite) passen sich dem Gerät an. Auf dem T-Embed nutzt Rift Bruces Standardschrift (vergrößert), weil die Orbitron-/DejaVu-Schriften aus M5GFX stammen und das T-Embed TFT_eSPI verwendet.

## Bedienung M5StickS3 (2 Tasten)

Die Tastenbelegung ist die bekannte vom Stick:

| Taste | Aktion |
|---|---|
| M5 (vorne) kurz | nächster Eintrag |
| M5 (vorne) lang | auswählen |
| Seitentaste kurz | vorheriger Eintrag |
| Seitentaste lang | zurück |

In den Rift-Apps: **Snake** – M5 = rechts abbiegen, Seite = links abbiegen, M5 lang = Pause. **Dice** – M5 = würfeln, Seite = Anzahl der Würfel. **Flashlight** – M5 = heller, Seite = dunkler, M5 lang = Farbe. Seite lang beendet jede App.

## Bedienung T-Embed CC1101 (Drehrad)

| Eingabe | Aktion |
|---|---|
| Drehrad rechts / links | nächster / vorheriger Eintrag |
| Drehrad drücken | auswählen |
| Zurück-Taste | zurück |

In den Rift-Apps gilt entsprechend: Drücken = Haupt-Aktion (würfeln, drehen, nochmal), Drehen = Auswahl (Würfelanzahl, Einsatz), Zurück-Taste = beenden.

## Dateien und Speicher (keine SD-Karte nötig)

Der M5StickS3 hat keinen SD-Slot. Rift legt deshalb die neun Momentum-IR-Datenbanken (1,3 MB) direkt **in den Flash-Speicher** (LittleFS-Partition, 3 MB) und schreibt sie beim Flashen mit der `.bin` mit. Man muss nichts kopieren.

- Eigene IR-Dateien lädst du über **Files → WebUI** hoch (WLAN-Zugang zum Stick, im Browser) nach `/RiftIR/`. Gesendet werden sie im Menü **Remote**.
- Der Ordner `sd_card/` im Repo ist nur die Quelle der Datenbanken (und für Geräte mit SD-Karte: dort funktionieren die Universal Remotes ebenfalls).

### Universal Remotes

**Remote → Universal Remotes** → Kategorie (TVs, Audio, Air Con, …) → Befehl, z. B. `Power (324)`. Rift sendet dann **nacheinander diesen Befehl für alle 324 Geräte** der Datenbank, bis dein Gerät reagiert. Ein eigener Bildschirm zeigt dabei Fortschritt (Ring, Prozent, Zähler) und Hinweise. Die Befehle haben lesbare Namen (z. B. „Volume +“ statt `Vol_up`) (Seitentaste lang = Stopp). Das ist Momentums Universal-Remote-Prinzip. Die normale „Choose cmd“-Auswahl für IR-Dateien liest dagegen nur die ersten 100 Signale einer Datei.

## Bauen

Rift ist **kein Fork** von Bruce, sondern ein Overlay: neue Dateien (`overlay/`) plus ein Patch (`patches/`) auf eine fest gepinnte Bruce-Version (`BRUCE_COMMIT`).

```sh
pip install platformio esptool intelhex requests
./build.sh          # -> dist/Rift-M5StickS3.bin
./build.sh tembed   # -> dist/Rift-TEmbed-CC1101.bin
```

Ohne lokale Toolchain: auf GitHub **Actions → Build Rift → Run workflow**. Der Workflow baut bei jedem Push auf `main` beide Geräte und legt die fertigen `.bin`-Dateien als GitHub-Release ab (rechts auf der Repo-Seite unter **Releases**).

## Flashen

Der Stick muss im Download-Modus sein (Reset-Taste ~2 s halten, bis die grüne LED blinkt). Die Datei enthält Firmware **und** Dateisystem, deshalb werden beim Flashen auch gespeicherte Einstellungen und Dateien auf dem Stick zurückgesetzt:

```sh
esptool.py --chip esp32s3 write_flash 0x0 Rift-M5StickS3.bin
```

**T-Embed CC1101 / Plus:** Gerät per USB anschließen. Meist erkennt esptool es direkt. Falls nicht: BOOT gedrückt halten, kurz RST drücken, BOOT loslassen (Download-Modus). Danach:

```sh
esptool.py --chip esp32s3 write_flash 0x0 Rift-TEmbed-CC1101.bin
```

Zurück zu Bruce oder Momentum S3 geht jederzeit genauso.

## Status – bitte lesen

Gebaut und getestet ist bisher nur, was ohne Gerät geht:

- ✅ Portal-Renderer läuft auf dem PC und erzeugt die Vorschau (`tools/portal_preview.cpp`)
- ✅ Menü, Icons, Untermenüs und Meldungen werden am PC gerendert und auf Layout geprüft (`tools/uipreview/run.sh`)
- ✅ Rift-Module bestehen einen Typ-Check gegen Arduino-Stubs (`tools/hostcheck/run.sh`)
- ✅ Die Universal-Remote-Logik liest alle neun Momentum-Datenbanken korrekt (z. B. TVs: 815 Signale, `Power` ×324)
- ✅ Overlay + Patch lassen sich sauber auf Bruce `2b6ba4d` anwenden
- ✅ Die Firmware baut in GitHub Actions durch (Build Rift).
- ✅ Auf dem Stick getestet: läuft (Rückmeldung vom Gerät). Gefunden und behoben: Beim Start war das Portal bei geänderter Drehrichtung zuerst verkehrt herum und etwa eine Sekunde lang in den Standardfarben. Es startet jetzt erst nach dem Laden der Einstellungen. Auf dem Gerät noch zu bestätigen.
- ❌ **T-Embed CC1101 / Plus:** noch nicht auf dem Gerät getestet. Layout am PC in 320×170 geprüft (`tools/uipreview`). Besonders zu prüfen: Drehrad und Zurück-Taste in den Rift-Menüs und -Spielen, CC1101 unter **RF**.
- ❌ **Weitere Punkte zum Stick:** Besonders zu prüfen: Das Portal läuft jetzt als Hintergrund-Task parallel zum Start (Flüssigkeit, keine Bildstörungen beim Umschalten des Displays), das Aussehen auf dem echten Display, die Spiele und das tatsächliche Senden der IR-Signale.
- ✅ Die Boot-Farben (Portal folgt Primär-/Sekundärfarbe) sind am PC mit mehreren Farbpaaren gerendert und geprüft (`tools/colortest.cpp`-Technik, siehe `docs/boot_colors_*.png`)
- ❌ **Orbitron/DejaVu/Roboto (echte Schriftarten)** sind nur über Code-Prüfung gegen die M5GFX-Bibliothek abgesichert (alle drei Fonts sind dort fest einkompiliert, die verwendeten Funktionen existieren mit passender Signatur) – die PC-Vorschau kann sie nicht zeigen, da sie M5GFX nicht einbindet. Erster echter Blick also erst auf dem Gerät.
- ❌ **BLE Spam** über das normale Rift-Menü statt der alten eigenen Liste ist nur gegen die Bruce-Aufrufkonvention geprüft (eigener Kompiliertest, dass `loopOptions()` wirklich den gewählten Index zurückgibt), nicht auf dem Gerät – das betrifft nur die Auswahl-Bildschirme (Angriffstyp, Gerät/Name), nicht die Lauf- oder Konfigurationsbildschirme.

## Credits & Lizenz

Rift steht wie Bruce unter **AGPL-3.0** (siehe `LICENSE`). Enthalten bzw. verwendet werden:

- **Bruce** – © Bruce-Entwickler, AGPL-3.0
- **Momentum S3** (s3-hacks) und **Momentum Firmware** (Next-Flip) – GPL-3.0, IR-Datenbanken in `sd_card/RiftIR/Universal/`
- IR-Datenbank-Ursprung: Flipper-IRDB

Nur auf eigenen Geräten bzw. mit Erlaubnis verwenden.
