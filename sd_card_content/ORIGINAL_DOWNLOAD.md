# Original InfeKt-FM1 sound assets / Originalklänge

**Erreger V1.0.0 FINAL · Repository FIX3 · 2026-12-04**

[Deutsch](#deutsch) · [English](#english) · [SD README](README_PRESETS.md) · [Asset rights](ASSET_RIGHTS.md)

## Deutsch

### Offizielle Bezugsquelle

1. Öffne die [Original-Webseite von J0KERPACK](https://j0kerpack.github.io/InfeKt-FM1/).
2. Wähle unter Download 1.19.8 das **Installer package (ZIP)**. Alternativ: [Installationsseite](https://j0kerpack.github.io/InfeKt-FM1/install.html). Der dort verlinkte [Installer 1.19.8](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip) ist ein Upstream-Download, kein RTAL-Download. Die Downloadseite ist die primäre Quelle, falls sich direkte Dateipfade ändern.
3. Lasse die ZIP unverändert und wähle sie im [SD Card Builder](../tools/SD_CARD_BUILDER/README.md) aus. Die FM-1-Firmware und den Bootloader **nicht** auf Erreger installieren. Der Download dient hier nur als Bezugsquelle für optionale Klangdaten.

Die lokal geprüfte Upstream-Version 1.19.8 enthält `banks/factory_InfeKt_A_001-128.syx` und `banks/factory_InfeKt_B_001-128.syx` sowie `infekt-fm1.html` mit den neun eingebetteten Wave-Quelldaten. `waves/vfwaves.py` ist ein Upstream-Werkzeug. Die einzelnen Firmwaredateien enthalten diese optionalen Assets nicht. Neuere Installer können eine abweichende Struktur haben.

### Erreger-Installation und Formatgrenzen

| Inhalt | Upstream-Quelle | Erreger-Ziel (lokal) |
|---|---|---|
| Factory A | SysEx-Bank A | `RTAL_ERREGER/A/P000.rtd` bis `P127.rtd` |
| Factory B | SysEx-Bank B | `RTAL_ERREGER/B/P000.rtd` bis `P127.rtd` |
| Wellen 2–10 | HTML-eingebettete WAV-Quelldaten | `RTAL_ERREGER/WAVES/W02.bin` bis `W10.bin` |
| USER | [RTAL USER 128](RTAL_USER_128.ZIP) | `RTAL_ERREGER/U/P000.rtd` bis `P127.rtd` |

Die Original-Bankdateien sind keine Erreger-Presetdateien. Erreger liest für A/B die bereits konvertierten 256-Byte-Patchdaten bzw. unterstützte RTAL-Presetformate; die externen Wellen benötigen das passende 272-Byte-Harmonikformat. Bloßes Umbenennen von `.syx` oder WAV-Dateien genügt nicht. V1.0.0 enthält keinen geräteinternen SysEx-Bankimport. FIX3 enthält dafür den [SD Card Builder V1.0.0 FINAL](../tools/SD_CARD_BUILDER/README.md). Wähle das Original-Installer-ZIP und das USER-ZIP sowie den PC-Ausgabeordner und optional die SD-Kartenwurzel. BUILD SD CARD erzeugt 384 Presets und neun Wavetables lokal. Prüfe das Log und sichere vorhandene Daten.

Für sofortigen Betrieb: USER 128 gemäß [SD-Anleitung](README_PRESETS.md) auf eine gesicherte SD-Karte kopieren, vorhandene rechtmäßig bezogene und bereits konvertierte A/B- und WAVES-Dateien behalten. Fehlende A/B-Plätze bleiben leer; ohne externe WAVES nutzt Erreger interne generierte Wellen, weshalb die Klangfarbe abweichen kann. Vor dem Kopieren persönliche Presets und MIDI.bin sichern. INIT ermöglicht eigenes Sounddesign auch ohne Factory-Daten.

### Rechte und Credits

Die [Original-Credits](https://j0kerpack.github.io/InfeKt-FM1/downloads/CREDITS.txt) nennen Manuel Schleis (Vengeance Sound), Alan Marcero und Sete für die Factory-Bänke und Sete für die neun Wavetables. Sie dokumentieren die Erlaubnis zur Verteilung mit InfeKt-FM1, nicht eine allgemeine Erreger-Weitergabelizenz. RTAL verlinkt nur die offizielle Quelle; Erwerb, lokale Konvertierung und Nutzung müssen von den geltenden Bedingungen bzw. Rechten gedeckt sein. Keine Originaldateien oder konvertierten Kopien in GitHub, Releases oder Forks einstellen, sofern keine entsprechende Erlaubnis vorliegt. Die GPL-Lizenz der Syntheseengine ist keine pauschale Asset-Freigabe. Eigene RTAL-Assets sind separat zu lizenzieren. [Weitere Hinweise](ASSET_RIGHTS.md).

## English

### Official source

1. Open [J0KERPACK's official website](https://j0kerpack.github.io/InfeKt-FM1/).
2. Under Download 1.19.8 select **Installer package (ZIP)**. Alternatively use the [installation page](https://j0kerpack.github.io/InfeKt-FM1/install.html) or its upstream [installer 1.19.8 link](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip). Prefer the landing page if the file URL changes.
3. Leave the ZIP intact and select it in the [SD Card Builder](../tools/SD_CARD_BUILDER/README.md). Do not install the FM-1 firmware or bootloader on Erreger. The upstream download is only a source for optional sound data here.

The locally inspected 1.19.8 package contains `banks/factory_InfeKt_A_001-128.syx`, `banks/factory_InfeKt_B_001-128.syx`, and nine embedded wave source assets in `infekt-fm1.html`. `waves/vfwaves.py` is an upstream tool. The standalone firmware lacks these optional assets. Later packages may differ.

### Erreger formats and local setup

See the table above for the target folders. The A/B SysEx banks must be converted to the 256-byte raw patch format or a supported RTAL preset format; external waves require the matching 272-byte harmonic record format. Renaming a SysEx or WAV file does not convert it. V1.0.0 has no onboard SysEx bank importer. FIX3 supplies the [offline SD Card Builder V1.0.0 FINAL](../tools/SD_CARD_BUILDER/README.md). Select the original installer ZIP, USER ZIP, PC output folder and optional SD root, then click BUILD SD CARD. Verify the resulting 384 presets and nine waves; protect existing data.

For immediate operation install [RTAL USER 128](RTAL_USER_128.ZIP) as described in the [SD instructions](README_PRESETS.md). Retain any lawfully obtained, already converted local A/B and WAVES data; back up personal presets and MIDI.bin. Empty factory slots stay empty. Without external records the engine uses its internal generated waves and the sound may differ. INIT remains available for sound design.

### Rights and acknowledgements

The [original credits](https://j0kerpack.github.io/InfeKt-FM1/downloads/CREDITS.txt) identify Manuel Schleis (Vengeance Sound), Alan Marcero and Sete as factory sound designers and Sete as author of the nine external waves. The permission described there concerns distribution with InfeKt-FM1; it is not a general Erreger redistribution license. RTAL links to the official source only. Local acquisition, conversion and use must be permitted by the applicable terms and rights. Do not republish original or converted third-party files in GitHub, release attachments or forks without appropriate permission. The synthesis source license is not a blanket asset license. See [asset rights](ASSET_RIGHTS.md).

[Original repository](https://github.com/j0kerpack/InfeKt-FM1) · [Support J0KERPACK](https://ko-fi.com/j0kerpack)
