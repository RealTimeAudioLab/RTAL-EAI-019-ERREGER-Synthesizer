# Release checklist / Freigabecheckliste — Audit FIX3

- [x] GPLv3 and upstream notices restored.
- [x] All 50 sketch files unchanged; firmware stays V1.0.0 FINAL.
- [x] USER 128 separated; original 256 presets and nine waves excluded; official download and format guide linked.
- [x] Local Markdown links repaired; ARP+ photo renamed.
- [x] Documentation index and validation infrastructure restored.
- [x] Schematic V1.0.1 included as development reference; electrical review outstanding.
- [ ] Owner confirms rights and documents license for RTAL recipes and media; see [asset rights](sd_card_content/ASSET_RIGHTS.md).
- [ ] Remove previously published original third-party files and release attachments; assess Git history separately.
- [ ] Actual Arduino target compile and hardware smoke test: display, touch, I2S, six held voices with UI edits, SD USER load/save/recall, DIN/USB MIDI, MIDI clock/HOLD and Shimmer. Check startup without factory assets.
- [ ] Component-specific electrical review before publishing revised schematic.
- [ ] Confirm external sound demo/links and actual GitHub rendering.
- [ ] Create/update release after checks. If existing tag `v1.0.0` points to the old commit, preserve it and use a separate packaging tag such as `v1.0.0-repo-fix3`.

## Übernahme / Upload

Repository sichern. Den korrigierten Arbeitsbaum übernehmen. Eine reine Überlagerung löscht keine alten Dateien: `sd_card_content/RTAL_ERREGER.ZIP` und `images/gui/31_arp.jpg` (ersetzt durch `31_arp_plus.jpg`) explizit löschen. Danach Änderungen prüfen und committen. Historie, Releases, Forks und Caches sind damit nicht automatisch bereinigt. Private vollständige SD-Karte außerhalb des öffentlichen Arbeitsbaums behalten. Keine Remote-Änderung durchgeführt.

Back up the repository, replace the working tree and explicitly delete the two obsolete paths above; review and commit. Existing history and releases are separate. No remote changes were performed.

Für den bloßen Verweis auf die offizielle, rechtmäßig angebotene Quelle ist grundsätzlich keine gesonderte Weitergabegenehmigung für die dort angebotenen Klangdaten erforderlich. Das ist keine Freigabe für lokale Konvertierung, Weitergabe oder andere Assets. Ältere Kopien und Hardware-Prüfungen bleiben offen. / Linking to the official lawful source is distinct from redistributing its assets; no conversion or redistribution authorization is asserted. Other asset rights, earlier copies and hardware checks remain separate.

- [x] SD Card Builder V0.1A user confirmation (overall); integrate FINAL label-only update.
- [ ] Build renamed Windows EXE and smoke-test before attaching a binary to GitHub.
- [ ] Keep local builder outputs/backups out of Git; see [builder instructions](tools/SD_CARD_BUILDER/README.md).
