# CLAUDE.md – Regeln für die Arbeit an tmbr

tmbr ist ein experimenteller Timbre Shifter (VST3/AU/Standalone für Ableton auf
macOS; später ein Mono-Port auf den Daisy Seed). Der Nutzer kennt Musik und
Sounddesign, aber keine tiefe DSP-Mathematik. Erkläre deshalb anschaulich. Die
Dokumentation ist auf Deutsch, Code und Kommentare auf Englisch.

## Arbeitsweise
- Arbeite in Phasen (siehe README / docs). Jede Phase endet mit einem
  installierbaren Release (Version erhöhen + Release-Notizen, CI erstellt
  Tag `vX.Y.Z` und ZIP in GitHub Releases). Danach auf
  Feedback warten.
- Der Nutzer gibt **keinen Zugriff auf seinen Mac**. Gebaut wird über GitHub
  Actions (`.github/workflows/build-macos.yml`). Der Nutzer lädt die ZIP und
  testet selbst.
- Erfinde keine Messwerte oder Quellen. Kennzeichne, was gemessen und was nur
  vermutet ist. Klangqualität, die du nicht hören kannst, behauptest du nicht.
  Stattdessen gibt es eine Hör-Anleitung.
- Bei Entscheidungen, die Klang oder Architektur wesentlich beeinflussen,
  nachfragen. Kleinigkeiten selbst entscheiden und in `docs/DECISIONS.md`
  festhalten.
- Kleine, beschreibende Commits.

## Architekturregeln
- `core/`: reine DSP-Bibliothek, C++17 und Standardbibliothek, **keine
  JUCE-Abhängigkeit, keine Exceptions, kein RTTI**.
- `plugin/`: JUCE. Hier liegen Stereo-Logik (zwei Mono-Engines,
  Linked/Dual-Mono/Mid-Side), Parameter-Mapping, UI und Zustand.
- **Der Core ist mono.**
- Im Audio-Pfad: keine Heap-Allokation, keine Locks, kein I/O. Alles in
  `prepare()` vorallokieren. Nur `float`.
- FFT nur hinter einem eigenen Interface `IFft` (Desktop: pffft/JUCE, Daisy:
  CMSIS `arm_rfft_fast_f32`).
- Variable Blockgrößen, interner Ringpuffer. Fenstergrößen skalieren mit der
  Samplerate (44,1 bis 96 kHz).
- Parameter im Core als einfache Struct mit Bereich und Einheit, das Plugin
  mappt nur.
- Latenz korrekt melden (PDC). Parameterglättung, Denormal-Schutz,
  NaN/Inf-Guard. Sicherheitslimiter am Ausgang, im UI abschaltbar.
- Deterministisch bei Samplerate-Wechsel, Transport-Stopp, Freeze und
  Offline-Export.
- Daisy-Budget: max. 50 % CPU bei 48 kHz mono. Echte Zahlen messen und
  dokumentieren.
- Die Plugin-Codes `Lndr`/`Tmbr` und die Bundle-ID nie ändern (gespeicherte
  Ableton-Sets).

## Doku-Pflicht
- **Neue DSP-Module nur mit Doku und Test.** Doku heißt ein Eintrag in
  `docs/DSP_NOTES.md` (Zweck, Formeln in einfachen Worten, Parameter, Klang,
  Artefakte, Quellen). Test heißt ein Unit-Test in `tests/`.
- Neue oder geänderte Parameter kommen in `docs/PARAMETERS.md` (Bereich,
  Einheit, Skalierung, Wirkung, Daisy-Poti).
- Entscheidungen kommen in `docs/DECISIONS.md`, Begriffe in
  `docs/GLOSSARY.md`, der Signalfluss in `docs/ARCHITECTURE.md` (Mermaid).
- `docs/LISTENING_GUIDE.md` pro Phase neu schreiben.
- Release-Notizen pro Tag in `docs/release-notes/vX.Y.Z.md`. Die CI braucht
  die Datei.
- Kommentare erklären das WARUM. Jede Magic Number wird eine benannte
  Konstante mit Begründung.

## Designregeln (UI, Braun / Dieter Rams)
- So wenig Design wie möglich: keine Gradients, Schatten, Glanz, Texturen oder
  Skeuomorphismus.
- Farben (`plugin/src/TmbrLookAndFeel.h`): Off-White `#F2F0EB`, Anthrazit
  `#2B2B2B`, Mittelgrau, und genau ein Akzent, Braun-Orange `#E8590C`.
- 8-px-Raster, großzügiger Weißraum. Wenige große runde Regler mit feiner
  Skala. Beschriftung in kleinen Versalien, serifenlose Grotesk (Inter, SIL OFL,
  ab Phase 3 eingebettet).
- Max. 6 Hauptregler plus Dry/Wet und Bypass, jeweils auf ein Daisy-Poti oder
  einen Taster abbildbar.
- Eine einzige funktionale Visualisierung. Der Explain-Bereich ist
  zurückgenommen und klappbar.
- Doppelklick = Reset, Zahlenwert anzeigbar, Tooltips, Tastaturbedienung,
  HiDPI.

## Befehle
| Zweck | Befehl |
|---|---|
| Core-Tests (beliebiges OS, ohne JUCE) | `cmake --preset core-only && cmake --build --preset core-only && ctest --preset core-only` |
| Offline-Render (Testsignal → WAV) | `build/core-only/tools/tmbr_render <signal> <prefix> key=value…` (ohne Argumente: Hilfe) |
| CPU-Benchmark | `build/core-only/tools/tmbr_bench` |
| Release bauen + installieren (macOS) | `scripts/build_and_install.sh` |
| Signieren | `scripts/sign.sh build/release/plugin/tmbr_artefacts/Release` |
| Validieren | `scripts/validate.sh <artefacts> <logdir> <pluginval>` |
| Paketieren | `scripts/package.sh build/release <logdir> dist` |
| Release veröffentlichen | Version in `CMakeLists.txt` erhöhen, `docs/release-notes/vX.Y.Z.md` anlegen, nach `main` pushen. Die CI erstellt Tag und Release, wenn alle Prüfungen grün sind. (Tag-Pushes blockiert der Proxy der Cloud-Session.) |
| CI-Status | `gh run list -R leanderdotmusic/tmbr` |

Linux-Container: Der Plugin-Code kompiliert mit den JUCE-Linux-Abhängigkeiten
auch unter Linux (VST3/Standalone). Das ist nützlich als Compile-Check vor der
CI. Ein Screenshot ist über Xvfb möglich.
