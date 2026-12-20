# Entscheidungen

Format: Was wurde entschieden, was wurde verworfen, warum. Neueste oben.

## Phase 1

### D-007 Build in der Cloud statt auf deinem Mac
- **Gewählt:** GitHub Actions (macOS-15-Runner, Apple Silicon) baut, testet,
  signiert ad-hoc, validiert und paketiert. Eine neue Version in
  `CMakeLists.txt` plus `docs/release-notes/vX.Y.Z.md` auf `main` erzeugt
  automatisch Tag und GitHub Release mit ZIP, wenn alle Prüfungen grün sind.
  Tags pushe ich nicht selbst, weil der Proxy der Cloud-Session Tag-Pushes
  blockiert.
- **Verworfen:** Entwicklung direkt auf deinem Mac (Remote Control), weil du
  keinen Zugriff auf deinen Mac geben willst.
- **Folge:** Ich sehe nie, was in deinem Ableton passiert. Alles, was über
  `auval` und `pluginval` hinausgeht, hängt an deiner Rückmeldung.
- `scripts/build_and_install.sh` bleibt für lokale Builds erhalten, ist aber
  optional.

### D-006 Ad-hoc-Signatur, keine Notarisierung
- Ad-hoc (`codesign --sign -`) braucht kein Apple-Developer-Konto (99 €/Jahr).
  Apple Silicon lädt unsignierten Code gar nicht, ad-hoc dagegen schon.
- Preis: Heruntergeladene Dateien bekommen eine Quarantäne-Markierung, die
  `install.sh` entfernt. Für die Weitergabe an Dritte bräuchte es später
  Developer ID und Notarisierung.

### D-005 Universal Binary (arm64 + x86_64), macOS 11 als Minimum
- Dein Mac (M1 Max) braucht arm64. x86_64 kostet nur Buildzeit und erlaubt,
  Live unter Rosetta zu starten.
- macOS 11.0 ist die erste Version mit Apple-Silicon-Unterstützung, darunter
  gibt es keinen Nutzen.

### D-004 JUCE 9.0.7, fest gepinnt, Lizenz AGPLv3
- Neueste Version zum Zeitpunkt der Phase 1 (Dezember 2026), per
  FetchContent auf den Tag gepinnt.
- JUCE ist dual lizenziert: AGPLv3 oder kommerziell. Mit einem öffentlichen
  Repo und ohne kommerzielle JUCE-Lizenz gilt AGPLv3. Das heißt: Wer Binaries
  weitergibt, muss den Quellcode unter AGPLv3 zugänglich machen. Das Repo ist
  öffentlich, damit ist das praktisch erfüllt. **Offen:** Eine LICENSE-Datei
  fürs Repo wählst du, ich habe keine angelegt.

### D-003 Plugin-Codes und Identität
| Feld | Wert | Grund |
|---|---|---|
| Hersteller-Code | `Lndr` | AU verlangt mindestens einen Großbuchstaben, rein kleingeschriebene Codes sind für Apple reserviert |
| Plugin-Code | `Tmbr` | genau ein Großbuchstabe am Anfang (JUCE-Empfehlung, GarageBand-kompatibel) |
| AU-Typ | `aufx` (Effekt) | |
| Bundle-ID | `com.leanderdotmusic.tmbr` | nach deinem GitHub-Namen |
| Herstellername | `leanderdotmusic` | Ordnername im Ableton-Browser |

**Achtung:** Diese Codes nach einer Veröffentlichung nie mehr ändern. Ableton
erkennt Plugins in gespeicherten Sets an diesen Codes.

### D-002 Mono-Core, Stereo im Plugin
- Pro Kanal eine `tmbr::core::Engine`. Phase 1 ist Dual-Mono-Durchlauf.
  Linked und Mid-Side kommen in Phase 3.
- Unterstützte Layouts: Mono→Mono und Stereo→Stereo, kein Up- oder Downmix.

### D-001 UI-Sprache Englisch, Doku Deutsch
- Beschriftungen im Plugin sind kurze englische Versalien (PASSTHROUGH, MASS …).
  Das ist international üblich, passt besser auf kleine Flächen und später auf
  die Daisy-Frontplatte.
- Die Dokumentation ist auf Deutsch, weil du Deutsch schreibst.

### Kleinigkeiten
- Phase-1-Schrift: Systemschrift (San Francisco). Inter (SIL OFL) wird in
  Phase 3 eingebettet.
- UI-Größe fest 560 × 336 px (Raster 8 px). Mehrere Größenstufen folgen in
  Phase 3.
- Tests mit doctest (Header-only, schnell, ohne Exceptions nutzbar).

## Phase 0

### D-000 Konzeptwahl
Offen, siehe [CONCEPTS.md](CONCEPTS.md). Meine Empfehlung ist C
(Formant-Medium) mit TILT.
