# TagTinker für LilyGo T-Embed CC1101

[English](../README.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | **Deutsch**

Portierung von [TagTinker](https://github.com/i12bp8/TagTinker) (Flipper Zero, GPL-3.0) auf den
**LilyGo T-Embed CC1101** (ESP32-S3). Das Gerät sendet BMP-Bilder per Infrarot an elektronische
Regaletiketten (ESL), **die Ihnen gehören**. Protokoll: Forschung von
[furrtek](https://www.furrtek.org/?a=esl).

> **Verwendung**: nur an Ihren eigenen Tags. Verändern Sie keine Tags eines Geschäfts und stören Sie
> nicht die Infrastruktur Dritter. Bei vielen Tags löscht das Entfernen der Batterie die
> Programmierung: Das Tag wird unbrauchbar.

Der CC1101 (Sub-GHz-Funk) wird **nicht** verwendet: TagTinker arbeitet per Infrarot über die
IR-LED der Platine (GPIO 2).

## Die .bin erhalten (ohne Installation)

1. Legen Sie ein (kostenloses) GitHub-Repository an und laden Sie **den gesamten Inhalt** dieses
   Ordners hoch, einschließlich des versteckten Ordners `.github`.
2. Reiter **Actions** → Workflow *Build firmware* → warten, bis er fertig ist (beim ersten Mal 3 bis
   6 Minuten).
3. Öffnen Sie den Lauf → **Artifacts** → `tagtinker-tembed` → zwei Dateien:
   - `TagTinker-T-Embed-V<Version>.bin`: **die Datei, die auf die SD-Karte kopiert wird**, für Ihren
     Launcher.
   - `TagTinker-T-Embed-V<Version>-Full.bin`: vollständiges Image zum Flashen an Adresse `0x0`
     (esptool / Web-Tool), nur wenn Sie die Firmware ersetzen möchten.

Lokale Alternative: PlatformIO installieren und `pio run -e t-embed-cc1101` ausführen; die Binärdatei
liegt unter `.pio/build/t-embed-cc1101/TagTinker-T-Embed-V<Version>.bin`. Siehe „Entwicklung“ unten.

## Bedienung

1. Bereiten Sie ein Bild mit dem Web-Tool von TagTinker vor: <https://i12bp8.github.io/TagTinker/>
   (Profil Ihres Tags wählen, BMP herunterladen).
2. Kopieren Sie das BMP nach `/tagtinker/dropped/` auf der SD-Karte (FAT32, von LilyGo wird SanDisk
   ≤ 32 GB empfohlen; der Ordner wird beim ersten Zugriff angelegt).
3. Am T-Embed:
   - **Tags verwalten**: bis zu 5 Profile speichern, aktives Profil wählen, einen Barcode
     hinzufügen (1 Buchstabe + 16 Ziffern), ein Profil umbenennen oder löschen. Die Profile bleiben
     im NVS-Speicher erhalten.
   - **BMP-Bild senden** → Datei wählen → Tag wählen (entfällt bei nur einem) → Seite (0-7) → Klick zum Senden.
   - **Inhalt erstellen → QR-Code**: eine Liste mit *Neuer QR-Code*, einem Demo-Code (er führt zu
     diesem Projekt) und bis zu 8 gespeicherten Codes. Text oder Link mit der Tastatur eingeben
     (bis zu 100 Zeichen; die Taste unten rechts wechselt zwischen Groß- und Kleinbuchstaben),
     Vorschau prüfen, dann per Klick die Aktionen: senden, speichern, Text ändern, löschen. Beim
     Senden wählen Sie Tag und Seite; der Code wird schwarz auf weiß gezeichnet, so groß wie
     dieser Tag es erlaubt, mit mindestens 2 Pixeln pro Modul. Ein zu langer Text für den Tag
     wird abgelehnt.
   - **Einstellungen → LED-Optionen**:
     - *Farbe*: 9 Farben + „Eigene“ (Rot/Grün/Blau in 5er-Schritten). **Live-Vorschau**: Die LEDs
       wechseln beim Blättern durch die Liste; langer Druck = abbrechen und wiederherstellen.
     - *Helligkeit*: 0–100 % (0 % = LEDs aus, auch während des Sendens).
     - *Effektoptionen*: Profil (statisch, animierter Regenbogen, Puls, Komet, Scanner, Atmen, mit
       Live-Vorschau) und Tempo 1–10.
     - *LED-Ladeanzeige*: Animation während des Sendens eines Bildes: LEDs aus, **Blinken**, während
       das Tag aufwacht, **Balken**, der sich LED für LED füllt, solange Daten gesendet werden, und
       am Ende **3 Pulse**. Farbe einstellbar (standardmäßig grün), abschaltbar, mit
       *Animationsvorschau*, um sie ohne Senden zu sehen.
     Die Einstellungen bleiben im NVS-Speicher erhalten. GPIO15 bleibt aktiv, da es auch den CC1101
     und den Audioverstärker versorgt.
   - Halten Sie die IR-LED **ganz nah** an das IR-Fenster des Tags. Die Taste bricht das Senden ab.

Bedienung: **Drehen** = wählen / Wert ändern, **Klick** = bestätigen, **langer Druck** = zurück.

## Was portiert ist / was nicht

| Portiert | Nicht portiert |
|---|---|
| 5 benannte Profile, Tag-Erkennung (Originaltabelle) | Segment-Tags (kein Bild) |
| Senden von Mono-BMP und BMP mit roter/gelber Akzentfarbe (1-Bit-BMP oder 2 Ebenen) | SmartTag Color 2.6 (Typ 1626) |
| Kompression auto / roh / RLE, Wiederholung der Frames | Broadcast (wirkt auf alle Tags in Reichweite) |
| Automatische Skalierung des Bildes auf die Tag-Größe | Textdarstellung, NFC-Scan, WLAN-Plugins |

## Durchgeführte Prüfungen (am PC) und Grenzen

Erledigt: Die erzeugten Frames (Ping, Parameter, Daten, Aktualisierung, CRC) wurden Byte für Byte
mit dem Originalcode des Flipper verglichen, in 6 048 Kombinationen (Mono- / 2-Ebenen-Bilder,
mehrere Größen, BMP-Ausrichtungen, 3 Kompressionsmodi, 6 Modelle, 2 Seiten), mit Dekodierung
simulierter RMT-Impulse. Der C++-Code lässt sich ohne Warnungen gegen Attrappen der
Arduino-/RMT-/SD-/TFT-APIs kompilieren.

**Nicht auf echter Hardware geprüft**: vollständiger PlatformIO-Build, Display, Encoder, SD und vor
allem die tatsächliche IR-Aussendung.

## Wenn es nicht funktioniert

- **Verschobenes Display / invertierte Farben**: Entfernen Sie in `platformio.ini`
  `-DTFT_INVERSION_ON=1` oder `-DCGRAM_OFFSET=1`. Die Ausrichtung stellen Sie unter *Einstellungen*
  ein.
- **Encoder verkehrt herum**: *Einstellungen → Erweitert → Drehrichtung*. Springt er mehrere Stufen,
  ändern Sie `LatchMode::TWO03` in `input.cpp` auf `FOUR3`.
- **Das Tag reagiert nicht**:
  1. *Einstellungen → Sendeeinstellungen → IR-LED-Test (Handykamera)*: Filmen Sie die LED mit einem
     Handy, sie muss leuchtend zu sehen sein. (Der Test beweist, dass die LED leuchtet, nicht, dass
     die Modulation korrekt ist.)
  2. Manche T-Embed CC1101 Plus haben eine defekte IR-Aussendung (siehe Issue Nr. 64 im
     LilyGo-Repository). Probieren Sie das Beispiel `infrared_send_test` von LilyGo.
  3. **Bekannte Schwachstelle**: ESL-Tags erwarten einen Träger von etwa **1,25 MHz**. Die LED des
     T-Embed ist für 38-kHz-Fernbedienungen ausgelegt; ihre Treiberstufe kann bei dieser Frequenz
     zu langsam oder zu schwach sein, und die Reichweite ist kurz. Setzen Sie die LED direkt auf das
     Tag oder erwägen Sie eine schnelle externe IR-LED (freier GPIO, in `board_pins.h` ändern).
- **Fehler „Bild zu groß“**: Im Rohmodus überschreitet ein 2-Ebenen-Bild von 800x480 die 65 535
  Byte des Feldes „Größe“ im Protokoll. Verwenden Sie die Kompression auto oder RLE. (Der
  Originalcode kürzt diesen Wert stillschweigend; diese Portierung lehnt ab, statt einen
  beschädigten Frame zu senden.)

## Sprachen und Schrift

Sechs Sprachen: **Englisch** (Standard), **Französisch, Spanisch, Italienisch, Portugiesisch,
Deutsch** (Einstellungen → Sprache). Die Oberfläche nutzt die Pixelschriften **Spleen** (8x16 für
den Text, 6x12 für die Fußzeilen): vollständige Latin-1-Akzente (é è ê ë à â ç î ï ô ù û ü ñ ã õ ä ö
ß ¿ ¡…). Zeichen außerhalb von Latin-1 (`œ`, `’`, `€`, `…`) lassen sich nicht darstellen: Die Texte
vermeiden sie, und ein Test weist jedes Zeichen zurück, das in der Schrift fehlt. Das Wort **„Tag“**
bezeichnet die elektronischen Etiketten in allen Sprachen.

Übersetzungen prüfen oder korrigieren: `docs/translations.csv` in einer Tabellenkalkulation öffnen
(eine Zeile pro Text, eine Spalte pro Sprache, mit Breitenlimit) und die Korrekturen in
`src/strings.def` übernehmen (siehe `docs/ARCHITECTURE.md`). `tools/export_translations.py`
erzeugt die CSV neu.

## PNG-Mockup-Vorschau (Dev-Modus)

> **Dev-Modus**: Dieses Werkzeug und der Schrifttest erscheinen unter **Einstellungen → Erweitert**
> erst, wenn der Dev-Modus aktiv ist. Der Zugang ist versteckt (ein Spezialcode, der im
> Barcode-Editor eingegeben wird, statt ein Profil anzulegen) und lässt sich im selben Menü
> „Erweitert“ wieder ausschalten.

Um Oberflächen-Mockups in der echten Displaygröße zu testen:

1. Erstellen Sie PNG-Dateien mit **320 × 170 Pixeln** (höchstens 8 Bit pro Kanal, nicht
   interlaced; Transparenz wird auf schwarzem Hintergrund zusammengesetzt; Farben werden mit 65 536
   Farben dargestellt).
2. Kopieren Sie sie nach **`/tagtinker/mockups/`** auf der SD-Karte (Ordner wird automatisch
   angelegt).
3. **Einstellungen → Erweitert → PNG-Vorschau** und ein Bild wählen.

Im Betrachter: **Rad** = nächstes / vorheriges Bild (alphabetisch), **Klick** = Datei neu laden
(nützlich, wenn Sie sie gerade ersetzt haben), **langer Druck** = beenden. Über dem Bild wird nichts
hinzugefügt: kein Text, Batterieanzeige ausgeblendet. Ein kleineres Bild wird zentriert.

`docs/mockups/` enthält eine **Vorlage** (Bereiche der Oberfläche, 10-px-Raster) und zwei
**Beispiele**, gezeichnet mit den echten Schriften und Farben. `python3
tools/make_mockup_samples.py` erzeugt sie neu.

**Einstellungen → Erweitert → Schrifttest** zeigt alle Zeichen beider Schriften und Beispieltexte in
der aktuellen Sprache, um die Darstellung auf dem Gerät zu prüfen.

## Konfigurationsdatei

`/tagtinkerconfig.conf` im **Stammverzeichnis der SD-Karte** wird automatisch verwaltet:

- **Angelegt** beim ersten Start mit SD-Karte (Einstellungen, Sprache, Profile).
- **Bei jedem Start gelesen**: Haben Sie sie geändert (z. B. am PC), werden Ihre Werte übernommen.
  In den Menüs ist nichts zu tun.
- **Immer aktuell**: Jede in den Menüs vorgenommene Änderung wird in die Datei zurückgeschrieben.
- **Von neuen Versionen aktualisiert**: Fügt eine Version Einstellungen hinzu, wird die Datei mit
  den neuen Schlüsseln neu geschrieben, **Ihre Werte bleiben erhalten**. Eine von einer neueren
  Version geschriebene Datei wird nie von einer älteren überschrieben (nützlich mit dem Launcher).
- Ohne SD-Karte ändert sich nichts: Die Einstellungen bleiben im internen Speicher (NVS).

Lesbarer Text, eine Zeile `schluessel=wert`, `#` für einen Kommentar. Die Schlüssel sind **Namen**
(`led_color=green`), keine Nummern: Die Datei bleibt von Version zu Version gültig. Ein unbekannter
Schlüssel oder ein ungültiger Wert wird ignoriert. Die Profilliste wird nur ersetzt, wenn die Datei
mindestens ein gültiges Profil enthält. Vollständiges Beispiel:
[tagtinkerconfig.example.conf](tagtinkerconfig.example.conf).

Werte: Zahlen 0-255 / 0-100 / 1-10 je nach Schlüssel; Farben `red green blue cyan magenta yellow
white orange purple custom`; Effekte `static rainbow pulse comet scanner breathing`;
`keyboard=azerty|qwerty`; `compression=auto|raw|rle`; `language=en|fr|es|it|pt|de`.

## Hardware-Hinweise

Die 8 eingebauten WS2812-LEDs werden an GPIO14 angesteuert. Ihre gemeinsame Versorgung GPIO15 bleibt
eingeschaltet, um den CC1101 und den Audioverstärker zu schützen; eine Helligkeit von 0 % schaltet
die Pixel aus, ohne diese Versorgung zu trennen. FastLED nutzt den RMT-Kanal 0; der IR-Sender nutzt
den RMT-Kanal 1. Timing und Daten des IR-Protokolls werden nicht verändert.

Die Batterieanzeige in der Kopfzeile liest den Fuel-Gauge BQ27220 und den Lader BQ25896 über I2C
(nur lesend). Antworten die Bausteine nicht, wird nichts angezeigt.

## Versionierung

Die Firmware folgt einer fortlaufenden Versionierung: `V1.0`, `V1.1`, `V1.2` usw. Eine gezielte
Korrektur oder Änderung ohne neue Funktion erhöht die Patch-Nummer, z. B. `V1.2.1`.

**Die Version wird an einer einzigen Stelle geändert**: `custom_version` in `platformio.ini`. Code
(Hauptmenü), Name der Binärdatei und GitHub-Workflow übernehmen sie automatisch. Verlauf: siehe
[CHANGELOG.md](../CHANGELOG.md) (auf Englisch).

## Entwicklung (VS Code + PlatformIO)

1. Installieren Sie [VS Code](https://code.visualstudio.com/) und die Erweiterung **PlatformIO IDE**
   (wird beim Öffnen des Ordners automatisch vorgeschlagen). Öffnen Sie diesen Ordner.
2. Kompilieren: Schaltfläche ✔ der PlatformIO-Leiste oder `pio run -e t-embed-cc1101`.
   Hochladen: `pio run -e t-embed-cc1101 -t upload`.
3. **Vor jedem Commit** die PC-Prüfungen ausführen (keine Hardware, wenige Sekunden):

   ```
   tools/host_tests/run.sh        # Tests: Protokoll, Übersetzungen, Profile, BMP, Tastatur, LEDs, Batterie
   tools/stubs/check_syntax.sh    # Trockenkompilierung aller Firmware-Dateien
   ```

   Sie laufen auch im GitHub-Workflow, vor dem Kompilieren der Firmware.
4. Code-Aufbau und Regeln zum Hinzufügen eines Bildschirms, einer Sprache oder einer Einstellung:
   siehe [ARCHITECTURE.md](ARCHITECTURE.md) (auf Englisch). Commits folgen Conventional Commits.

## Lizenz und Danksagung

GPL-3.0 (siehe `LICENSE`). Protokollcode (`src/tagtinker_proto.*`) aus TagTinker (i12bp8)
übernommen. Protokollforschung: furrtek. Pinbelegung: offizielles LilyGo-Repository
T-Embed-CC1101. Schriften: Spleen (BSD-2-Clause), PNG-Decoder: PNGdec (Apache-2.0). Einzelheiten in
`THIRD_PARTY.md`.
