# RealTimeAudioLab Erreger — SD CARD BUILDER V1.0.0 FINAL

**Offline sound-library installer for Erreger V1.0.0 FINAL**  
User-confirmed V0.1A baseline; release-label update only · Windows GUI and Python CLI · InfeKt-FM1 1.19.8 only

[Deutsch](#deutsch) · [English](#english) · [Validation](VALIDATION.txt) · [Original download guide](../../sd_card_content/ORIGINAL_DOWNLOAD.md)

The builder contains **no original factory presets, original wave data, FM-1 firmware or prebuilt sound library**. It reads two ZIPs selected by the user and creates a local SD card directory plus a ZIP. No FM-1, USB-MIDI or Internet access is needed for conversion. Firmware is not changed.

## Deutsch

### 1. Dateien herunterladen

| Datei | Bezugsquelle |
|---|---|
| `infekt-fm1_installer_1.19.8.zip` | [Offizielle InfeKt-FM1-Webseite](https://j0kerpack.github.io/InfeKt-FM1/) → Download 1.19.8 → **Installer package (ZIP)**; [direkter Originaldownload](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip) |
| `RTAL_USER_128.ZIP` | [Erreger GitHub – sd_card_content](https://github.com/RealTimeAudioLab/RTAL-EAI-019-ERREGER-Synthesizer/tree/main/sd_card_content) |
| Dieses Werkzeug | SD CARD BUILDER V1.0.0 FINAL |

Die ZIPs nicht entpacken. Die einzelne FM-1-Firmwaredatei enthält nicht die benötigten optionalen Klangdaten und kann nicht auf Erreger installiert werden. V1.0.0 FINAL unterstützt ausschließlich die bekannte Installer-Struktur von 1.19.8. Neuere Versionen werden nicht als kompatibel angenommen. Auch wenn der ZIP-Dateiname geändert wurde, muss der Inhalt passen. Falls der direkte Originaldownload nicht erreichbar ist, nutze die offizielle Webseite; das Werkzeug lädt nichts automatisch herunter.

### 2. Start unter Windows

Python 3.12 oder neuer (64 Bit, inkl. Tcl/Tk) von [python.org](https://www.python.org/downloads/windows/) installieren; der Python Launcher `py` muss verfügbar sein. Werkzeug-ZIP entpacken. `Start_SD_Builder.cmd` doppelklicken. Die Konvertierung nutzt ausschließlich die Python-Standardbibliothek; kein NumPy, kein MIDI-Treiber, keine weiteren Pakete nötig.

Für eine eigenständige Windows-EXE `Build_Windows_EXE.cmd` doppelklicken. Das Skript richtet eine lokale virtuelle Umgebung ein, installiert PyInstaller aus PyPI (Internet nötig) und erzeugt `dist/RTAL_Erreger_SD_Card_Builder_V1_0_0_FINAL.exe`. Die EXE kann anschließend ohne separat installiertes Python gestartet werden. **In V1.0.0 FINAL wird keine vorgefertigte Windows-EXE mitgeliefert; die Funktionsfähigkeit der Vorgängerversion V0.1A wurde vom Anwender insgesamt bestätigt. Einzeltestergebnisse und ein erneuter Windows-Build der umbenannten FINAL-Version sind nicht dokumentiert.** Der Python-Code ist direkt nutzbar.

### 3. SD-Karte erstellen

1. Im Builder die beiden heruntergeladenen ZIPs auswählen.
2. Einen vorhandenen Ausgabeordner auf dem PC wählen, nicht auf der SD-Karte.
3. Optional das Stammverzeichnis der SD-Karte wählen, z. B. `E:\` (nicht `E:\RTAL_ERREGER`). Ohne dieses Feld wird nur das lokale Paket erzeugt. Eine korrekt eingerichtete, von Erreger lesbare SD-Karte wird vorausgesetzt; das Programm formatiert keine Datenträger.
4. Berechtigung zur lokalen Nutzung bestätigen. Nur falls bewusst gewünscht, das Ersetzen vorhandener, abweichender Dateien aktivieren. Vorhandene eigene Klänge können sonst nicht überschrieben werden.
5. **BUILD SD CARD** drücken. Bei gewählter SD-Karte die Zielbestätigung prüfen. Den Vorgang nicht unterbrechen; Karte nicht abziehen.
6. Das Log muss Factory A und B jeweils 128/128, USER 128/128 und W02–W10 OK anzeigen. Bei SD-Installation wird die Lesekontrolle aller 393 Zieldateien gemeldet. Ohne SD-Ziel den erzeugten Ordner `RTAL_ERREGER` ins Stammverzeichnis der Karte kopieren. Vor manuellem Kopieren bestehende Daten sichern; keine eigenen Presets unbemerkt überschreiben.

Der neu angelegte PC-Ordner `ERREGER_SD_<ID>` enthält:

```text
RTAL_ERREGER/
  A/P000.rtd ... P127.rtd
  B/P000.rtd ... P127.rtd
  U/P000.rtd ... P127.rtd
  WAVES/W02.bin ... W10.bin
RTAL_ERREGER_LOCAL.zip
BUILD_REPORT.json
ORIGINAL_CREDITS.txt
LOCAL_USE.txt
USER_*.txt / USER_*.csv (falls im USER-ZIP vorhanden)
```

Das ZIP enthält dieselbe Soundbibliothek und die Begleitdokumente, nicht noch einmal das ZIP selbst. `BUILD_REPORT.json` enthält die SHA-256-Prüfsummen aller 393 Zieldateien. **Das lokal erzeugte ZIP nicht als GitHub-Release veröffentlichen.** Bei direkter SD-Installation werden nur die 393 Sounddateien geschrieben; der Bericht und Credits verbleiben im PC-Ausgabeordner.

### 4. Schutz bestehender Inhalte

Der Builder erstellt bei jedem Lauf einen neuen PC-Ausgabeordner. Bereits identische SD-Dateien werden nicht neu geschrieben. Abweichende Dateien blockieren die Installation standardmäßig. Bei freigegebenem Ersetzen wird der bestehende Ordner `RTAL_ERREGER` vollständig im PC-Ausgabeordner unter `ERREGER_BACKUP_<ID>` gesichert und byteweise überprüft, bevor Sounddateien geschrieben werden. Auch bei einer konfliktfreien Ergänzung eines vorhandenen Ordners wird ein Backup erzeugt. `MIDI.bin` und alle anderen nicht betroffenen Dateien bleiben erhalten. Bei einem Schreibfehler wird eine Rücksetzung der bereits geänderten Dateien versucht; bei einem Verbindungsverlust oder Stromausfall kann die Wiederherstellung unvollständig bleiben. Backup nicht löschen, SD-Karte vor weiterer Nutzung prüfen. Keine parallelen Schreibzugriffe während des Vorgangs. Anschließend SD-Karte sicher auswerfen.

### 5. Erreger-Kurztest

Nach Einsetzen der Karte Erreger neu starten. Serielles Log: `SD WAVES=9/9`. Jeweils P000 und P127 aus A, B und USER laden und spielen; bei mehreren Klängen die Wave-Auswahl prüfen. Persönliche MIDI-Zuordnungen und USER-Presets nicht unbeabsichtigt ersetzen. Es handelt sich um den bereits bekannten Soundstand, nicht um neu entwickelte RTAL-Factory-Klänge.

## English

### Setup

1. Download the **installer ZIP for InfeKt-FM1 1.19.8** from [J0KERPACK's official site](https://j0kerpack.github.io/InfeKt-FM1/) ([direct upstream installer](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip)). The standalone firmware file is not suitable. Do not flash any FM-1 firmware on Erreger. Later installer layouts are not supported or validated by V1.0.0 FINAL.
2. Download `RTAL_USER_128.ZIP` from the [Erreger repository's sd_card_content folder](https://github.com/RealTimeAudioLab/RTAL-EAI-019-ERREGER-Synthesizer/tree/main/sd_card_content). Leave both ZIPs intact.
3. Extract the builder, install 64-bit Python 3.12+ with Tk and the Windows `py` launcher, then run `Start_SD_Builder.cmd`. No extra Python dependencies are required for conversion. To create a standalone executable run `Build_Windows_EXE.cmd` (Internet needed for PyInstaller). A compiled Windows EXE is **not** included, and the renamed FINAL Windows build has not been independently tested. The user confirmed V0.1A working overall.
4. Select both ZIPs and an existing PC output/backup directory. Optionally select the mounted SD card root (e.g. `E:\`, not `E:\RTAL_ERREGER`). Confirm that local use is authorized. Click **BUILD SD CARD** and verify the selected destination if prompted. If no SD target is selected, the builder generates a folder and local ZIP only; copy the generated `RTAL_ERREGER` folder to the card root after backing up existing content.
5. Verify the log: 128 A, 128 B, 128 USER and nine wave files. Reboot Erreger and verify `SD WAVES=9/9`, first/last preset of each bank, and sound output. Use a card already formatted for Erreger; this tool does not format storage.

### Data protection

Each build creates a new PC directory. Identical SD files are left untouched. Conflicting SD files are never replaced unless explicitly enabled. The existing RTAL_ERREGER tree is fully copied and verified in a separate PC backup directory before writes (also for conflict-free additions). Unrelated files, including `MIDI.bin`, remain intact. Each file is written using a temporary file and replace operation; on an error, completed changes are rolled back where possible. Power loss or card removal can prevent complete rollback. Keep the backup, check the card and avoid concurrent writes. Safely eject the card after use. The generated `RTAL_ERREGER_LOCAL.zip` and original assets are for authorized local use only, not for redistribution without permission.

## Technical details / Technische Details

| Component | Conversion |
|---|---|
| Factory A and B | Strict 267-byte SysEx single-patch frame parsing; bank, slot, 7-bit payload, checksum and 128 unique slots verified. Output: 256-byte raw patches. |
| Extension frames | The inspected 1.19.8 Bank A contains a valid extra extension for program 0. Its extension parameters are deliberately not imported; the previous RTAL factory library also used raw 256-byte patches. This is reference compatibility, not complete upstream patch semantics. |
| Waves W02–W10 | Parse only embedded `wavedata` JSON, never execute HTML/JavaScript. Decode WAV sources (2048 mono float32 samples at 44.1 kHz), remove DC, calculate 64 Fourier harmonics and sine phases, normalize reconstructed peak over 2048 points. Pack 10-byte name, trim/reserved bytes, 64 little-endian binary16 amplitude/uint16 phase pairs (268 bytes) and append little-endian CRC32 (272 bytes). |
| USER | 128 ERR2 records, each 275 bytes; CRC32 and parameter limits checked, copied unchanged. |
| Output | 393 data files, original credits copied from local installer; SHA-256 manifest and validated local ZIP. |

Linux/Python 3.13 integration testing with the supplied 1.19.8 installer and FIX2 USER library: 393/393 files match the earlier functioning complete RTAL SD archive byte for byte. Simulated SD writes, backup, conflict rejection, rollback and corrupted input rejection tested. GUI tested under Linux/Xvfb. No physical SD card, Windows executable or ESP32 test performed by RTAL in that host test. V0.1A was subsequently confirmed working by the user; individual acceptance results were not supplied. Platform-specific numerical results are to be checked using the supplied regression script if the environment changes.

### CLI / Kommandozeile

```bat
py -3 sd_builder.py --installer "infekt-fm1_installer_1.19.8.zip" --user "RTAL_USER_128.ZIP" --output "C:\RTAL\Builds" --accept-local-use
```

For direct installation add `--sd-root E:\` (replace with actual SD drive). Add `--replace-existing` **only** to explicitly replace conflicts after backup. Exit code 0 indicates success. A local build may remain if optional SD installation fails; examine the message before using it. Paths must already exist for output and SD target.

To reproduce validation using privately obtained inputs and optional original RTAL reference:

```bat
py -3 test_builder.py --installer "infekt-fm1_installer_1.19.8.zip" --user "RTAL_USER_128.ZIP" --reference "RTAL_ERREGER_V1_0_0_SD_CARD_COMPLETE.zip"
```

Omit `--reference` if unavailable. The test only uses temporary directories; no private reference or original assets are distributed with it.

## Credits, scope and rights / Herkunft und Rechte

Thanks to **J0KERPACK** for InfeKt-FM1 and its documented formats; factory patches by Manuel Schleis (Vengeance Sound), Alan Marcero and Sete, external wave sources by Sete. [Upstream repository](https://github.com/j0kerpack/InfeKt-FM1) · [Original credits](https://j0kerpack.github.io/InfeKt-FM1/downloads/CREDITS.txt) · [Support J0KERPACK](https://ko-fi.com/j0kerpack). The builder implements the single-patch format and harmonic representation documented in the 1.19.8 installer (`infekt-fm1.html`, `waves/README.md`); it does not ship or execute the upstream web application. Erreger's `rtal_preset.h` and SD wave loader define the target records. The tool source follows the Erreger repository's GPL-3.0-only convention ([LICENSE](LICENSE)); confirm the license for new RTAL contributions before publication. This does not grant any rights to the assets being converted. Local acquisition, conversion and use must be permitted by the relevant terms/rights. Do not redistribute original assets, converted assets, or generated local packages without permission. The USER library and other RTAL media retain their existing rights considerations. No new asset license is asserted here.
