# tmbr

Ein experimenteller Timbre Shifter: Er verändert die Klangfarbe auf
ungewöhnliche Weise, ohne die Tonhöhe zu verschieben. Er ist für Stimme
gedacht und wird absichtlich auch auf alles andere losgelassen.

Plattformen: macOS (VST3, AU, Standalone, Universal Binary) für Ableton Live.
Später folgt eine abgespeckte Mono-Version für den Daisy Seed.

**Stand: Phase 1 (Skeleton).** Das Plugin lädt und reicht das Signal neutral
durch. Der Klang-Algorithmus kommt in Phase 2. Die Konzepte stehen in
[docs/CONCEPTS.md](docs/CONCEPTS.md).

---

## Installieren (der normale Weg, ohne selbst zu bauen)

1. Neueste ZIP von der **[Release-Seite](https://github.com/leanderdotmusic/tmbr/releases)** laden.
2. Entpacken, **Ableton beenden**.
3. Im Terminal: `bash ` eintippen (mit Leerzeichen), `install.sh` aus dem
   entpackten Ordner ins Fenster ziehen, Enter drücken.
4. Ableton starten. tmbr liegt im Browser unter
   *Plug-Ins → VST3 (oder Audio Units) → leanderdotmusic*.

Details, Rescan und Cache-Probleme: [docs/ABLETON_SETUP.md](docs/ABLETON_SETUP.md).
Was du testen und anhören sollst: [docs/LISTENING_GUIDE.md](docs/LISTENING_GUIDE.md).

## Woher die Downloads kommen

Jeder Push nach `main` wird auf einem macOS-Rechner von GitHub gebaut
(`.github/workflows/build-macos.yml`):

```mermaid
flowchart LR
  P[Push] --> B[Build Universal] --> T[Unit-Tests] --> S[Ad-hoc-Signatur]
  S --> V[auval + pluginval] --> Z[ZIP]
  Z --> A[Workflow-Artefakt]
  Z -->|neue Version + Release-Notizen, alle Prüfungen grün| R[GitHub Release]
```

Die Prüfprotokolle liegen in jeder ZIP im Ordner `validation/`.

---

## Selbst bauen (optional)

Das brauchst du nur, wenn du nicht auf die CI warten willst.

### Voraussetzungen
- Xcode oder die Command Line Tools: `xcode-select --install`
- CMake ≥ 3.22 und Ninja: `brew install cmake ninja`
- Prüfen: `bash scripts/check_env.sh`

### Schritt für Schritt
```bash
git clone https://github.com/leanderdotmusic/tmbr.git
```
```bash
cd tmbr
```
```bash
scripts/build_and_install.sh
```

Das Skript konfiguriert (lädt beim ersten Mal JUCE herunter, das dauert ein
paar Minuten), baut Release als Universal Binary, lässt die Unit-Tests
laufen, signiert ad-hoc und installiert in deine Plugin-Ordner.

### Weitere Befehle
| Zweck | Befehl |
|---|---|
| Nur Core-Tests (ohne JUCE, schnell) | `cmake --preset core-only && cmake --build --preset core-only && ctest --preset core-only` |
| Debug-Build | `cmake --preset debug && cmake --build --preset debug` |
| Validieren | `scripts/validate.sh build/release/plugin/tmbr_artefacts/Release build/validation /pfad/zu/pluginval` |

In VS Code: Ordner öffnen, empfohlene Erweiterungen installieren
(clangd, CMake Tools, CodeLLDB), `⌘⇧B` für Build + Install.

---

## Projektstruktur

```
core/      reine DSP-Bibliothek (C++17, ohne JUCE) – läuft später auch auf der Daisy
plugin/    JUCE-Plugin: Stereo, UI, Zustand
tests/     Unit-Tests und Testsignal-Generatoren
scripts/   Build, Signieren, Validieren, Paketieren, Installieren
docs/      Dokumentation (siehe unten)
```

| Dokument | Inhalt |
|---|---|
| [CONCEPTS.md](docs/CONCEPTS.md) | die drei Klangkonzepte aus Phase 0 |
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | Aufbau und Signalfluss |
| [DECISIONS.md](docs/DECISIONS.md) | was gewählt, was verworfen, warum |
| [VALIDATION.md](docs/VALIDATION.md) | Ergebnisse von auval, pluginval und den Tests |
| [ABLETON_SETUP.md](docs/ABLETON_SETUP.md) | Installation, Rescan, Cache |
| [LISTENING_GUIDE.md](docs/LISTENING_GUIDE.md) | was du pro Phase anhörst |
| [PARAMETERS.md](docs/PARAMETERS.md) | Parameter (ab Phase 2) |
| [DSP_NOTES.md](docs/DSP_NOTES.md) | Mathematik pro Modul (ab Phase 2) |
| [GLOSSARY.md](docs/GLOSSARY.md) | Fachbegriffe |

## Lizenz

JUCE wird unter AGPLv3 genutzt (siehe [DECISIONS.md](docs/DECISIONS.md),
D-004). Eine Lizenzdatei für den eigenen Code ist noch nicht festgelegt.
