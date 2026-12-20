# Entscheidungen

Format: Was wurde entschieden, was wurde verworfen, warum. Neueste oben.

## Phase 2

### D-016 Konzept A „Formant-Rotation“
- **Gewählt** von dir nach Phase 1. Die Hüllkurve wird auf einem
  logarithmischen Frequenzring gedreht, die Tonhöhe bleibt.
- **Verworfen** (vorerst): B und C aus [CONCEPTS.md](CONCEPTS.md).
- D-000 ist damit erledigt.

### D-015 Eigene Radix-2-FFT statt pffft/JUCE
- Klein, ohne Abhängigkeit, im CMSIS-Packformat. Damit ist der Tausch gegen
  `arm_rfft_fast_f32` auf der Daisy ein reiner Austausch hinter `IFft`.
- Preis: langsamer als pffft oder vDSP. Bei etwa 1,5 % CPU pro Kanal
  [gemessen, Container] lohnt sich die Optimierung jetzt nicht. Wird bei
  Bedarf nachgeholt.

### D-014 Fenster 43 ms, Latenz N Samples
- N = 2048 bei 48 kHz, mit der Samplerate skaliert. Kleiner (z. B. 1024)
  würde Vor-Echo und Latenz halbieren, aber die Hüllkurve im Bass zu grob
  machen (Bins 47 Hz statt 23 Hz). Größer würde Transienten stärker
  verschmieren.
- **Nachfrage:** Wenn die Latenz live stört, ist ein „Low Latency“-Modus mit
  N/2 möglich (Phase 3).

### D-013 True Envelope (4 Iterationen) und Gain-Lifter (0,8 × DETAIL)
- Gegen Vibrato-Flattern und Vor-Echo. Messwerte stehen in
  [DSP_NOTES.md](DSP_NOTES.md). Der Preis ist etwa dreifache CPU gegenüber
  einfachem Cepstrum (0,5 % → 1,5 % pro Kanal) [gemessen].
- Weitere Werte (2/8 Iterationen, zeitliche Hüllkurvenglättung) wurden
  ausprobiert. Die Optionen bleiben in der Engine (`setAnalysisOptions`) und
  im Render-Tool (`te=`, `envms=`, `glift=`), sind aber nicht im UI.

### D-012 Automatischer Pegelangleich (±12 dB, 100 ms)
- Damit der A/B-Vergleich ehrlich ist und Rotation nicht einfach „lauter“
  bedeutet. Fest eingebaut, kein Regler (Reglerlimit 6 + Mix).

### D-011 Gain-Grenzen +24 / −36 dB pro Band
- Verhindert, dass leere Bänder (Rauschen) extrem verstärkt werden, lässt
  aber deutliche Umfärbungen zu. Asymmetrisch, weil Absenken harmloser ist als
  Anheben.

### D-010 Limiter: zustandsloses tanh-Soft-Clipping
- Keine Latenz, kein Pumpen, deterministisch. Verzerrt hörbar, *wenn* er
  greift. Darum ist er sichtbar (Punkt) und abschaltbar. Er ist ein
  Sicherheitsnetz, kein Mastering-Limiter.

### D-009 Abhörpunkte als Auswahl statt einzelner Schalter
- Ein Wahlparameter `tap` (nicht automatisierbar), im Explain-Bereich. Die
  Hüllkurven-Taps klingen als gefärbtes Rauschen, weil man eine Hüllkurve
  sonst nicht hören kann. Mit `TMBR_ENABLE_EXPLAIN=0` fällt alles weg (Daisy).

### D-008 Stereo in Phase 2 = Dual-Mono
- Zwei unabhängige Engines mit gleichen Parametern. Linked und Mid-Side
  kommen in Phase 3 (Nachfrage, welcher Standard).

### Kleinigkeiten (Phase 2)
- UI-Größe 720 × 456 px, mit offenem Explain-Bereich 720 × 544 px (8-px-Raster).
- Tooltips auf Deutsch, Beschriftungen englisch (D-001).
- Presets = Host-Programme (in Ableton auch über das Preset-Menü des Geräts).
- Zustand als XML mit `formatVersion 2`. Phase-1-Zustände (ohne Parameter)
  werden ignoriert.
- Ein Mausklick hinterlässt keinen Fokusrahmen. Den gibt es nur bei
  Tastaturbedienung (Tab).
- Testsignale: Peterson-Barney-Vokale über Klatt-Resonatoren, dazu ein exakt
  geformtes Rausch-Testsignal (`shapedNoise`), um Verschiebungen messen zu
  können.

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
Entschieden in Phase 2: Konzept A (siehe D-016). Meine ursprüngliche
Empfehlung war C (Formant-Medium) mit TILT.
