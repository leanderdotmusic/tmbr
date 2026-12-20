# Validierung

Alle Ergebnisse stammen aus der CI (GitHub Actions). Die vollständigen Logs
liegen in jeder Release-ZIP im Ordner `validation/` und als Artefakt
`validation-logs` am jeweiligen Workflow-Lauf.

## v0.3.0

**Gemessen** im Lauf
[50605545912](https://github.com/leanderdotmusic/tmbr/actions/runs/50605545912)
(Commit `3dddb83`, 2026-12-20, gleicher Code wie das Release, nur ohne
Versionsnummer und Doku). Der Release-Lauf
[50606921309](https://github.com/leanderdotmusic/tmbr/actions/runs/50606921309)
(Commit `2ec64c6`) hat alle Prüfungen wiederholt, ebenfalls grün, und die ZIP
`tmbr-0.3.0-2ec64c6-macOS.zip` erzeugt
(SHA-256 `7c1f3a95af5b304a079aded3ceded690ad029d75172bd6154d4c4a4d906409db`).
Ich habe sie von der Release-Seite geladen und geprüft: Sie enthält beide
Plugins (je VST3, AU, App) und alle sechs Prüf-Logs, alle bestanden.

| Prüfung | Umgebung | Ergebnis |
|---|---|---|
| Core-Unit-Tests (40 Testfälle) | Ubuntu, GCC, und Linux-Container | PASS |
| Universal Binary + Ad-hoc-Signatur | alle sechs Bundles (tmbr, tmbrC je VST3/AU/App) | `x86_64 arm64`, signiert |
| `auval -strict -v aufx Tmbr Lndr` | macOS 15 Runner | PASS |
| `auval -strict -v aufx Tmbc Lndr` | macOS 15 Runner | PASS |
| `pluginval` v1.0.4, Strenge 10, VST3 | tmbr und tmbr C | beide PASS |
| `pluginval` v1.0.4, Strenge 10, AU | tmbr und tmbr C | beide PASS, je 1 Warnung |
| `pluginval` Linux v1.0.4, Strenge 10, VST3 | Linux-Container | tmbr und tmbr C PASS |

**Die Warnung** ist dieselbe wie bisher: `Current program is -1... Is this
correct?` (AU). Meine Erklärung in v0.2.0 (nur ein Programm) war falsch,
denn tmbr hat seit v0.2.0 Presets als Programme. Die Ursache ist noch
ungeklärt. pluginval wertet sie nicht als Fehler.

**Neue Tests in v0.3.0:**
- Ein Callback trägt höchstens zwei Arbeitsscheiben (44,1 bis 96 kHz,
  32-Sample-Puffer). Die gemeldete Latenz ist N + Hop.
- Zu große Blöcke werden verarbeitet statt stumm geschaltet.
- Membran: Ruhe bleibt Ruhe, Überschwingen hängt von der Dämpfung ab, die
  Masse verlangsamt, die Spannung koppelt Nachbarbänder, keine Explosion.
- tmbr C: DEPTH 0 neutral, Stille, kaputte Eingänge, Pegelgrenzen,
  Tonhöhe, TILT, Gedächtnis, Bitgleichheit bei Puffer 1/37/4096.

## Phase 2 – v0.2.0

**Gemessen** im Release-Lauf
[50566449761](https://github.com/leanderdotmusic/tmbr/actions/runs/50566449761)
(Commit `2ef1314`, 2026-12-20). Er hat die ZIP
`tmbr-0.2.0-2ef1314-macOS.zip` erzeugt
(SHA-256 `fd0d8152b12d6d32f697a1e1e0fde49029c57c1463b804074d8e63f8f8d7503f`).
Ich habe die ZIP von der Release-Seite heruntergeladen, die Prüfsumme
verglichen und den Inhalt geprüft.

| Prüfung | Umgebung | Ergebnis |
|---|---|---|
| Core-Unit-Tests (24 Testfälle, 20 450 Prüfungen) | Ubuntu, GCC | PASS |
| Core-Unit-Tests | macOS 15 arm64, Apple Clang (Xcode 16.4) | PASS |
| Universal Binary | `file`, VST3-Bundle aus der ZIP | `x86_64 arm64` |
| `auval -strict -v aufx Tmbr Lndr` | macOS 15 Runner | PASS |
| `pluginval` v1.0.4, Strenge 10, VST3 | macOS 15 Runner | PASS, 25 Testgruppen, 0 Warnungen |
| `pluginval` v1.0.4, Strenge 10, AU | macOS 15 Runner | PASS, 25 Testgruppen, 1 Warnung |
| `pluginval` v1.0.4, Strenge 10, VST3 (inkl. GUI-Tests) | Linux-Container, Xvfb | PASS (nur Vorab-Check, kein Release-Ziel) |

**Die Warnung** ist dieselbe wie in v0.1.0: `Current program is -1... Is this
correct?` (nur AU). Meine Erklärung aus Phase 1 („nur ein Programm“) stimmt
nicht mehr, denn jetzt gibt es 10 Programme (Presets). Die Ursache ist **noch
nicht geklärt**. pluginval wertet es nicht als Fehler. Ich untersuche das in
Phase 3 zusammen mit dem Preset-System.

**Was die Tests abdecken:** siehe [DSP_NOTES.md](DSP_NOTES.md) (Abschnitte
„Gemessen“), Tests in `tests/test_engine.cpp`, `tests/test_modules.cpp`,
`tests/test_fft.cpp`.

**Nicht geprüft (kann ich nicht):** der Klang, das Laden in Ableton Live
11.3.43, die Grafik auf einem HiDPI-Bildschirm und die CPU-Last auf deinem
M1 Max.

## Phase 1 – v0.1.0

**Gemessen** im Release-Lauf
[50561683080](https://github.com/leanderdotmusic/tmbr/actions/runs/50561683080)
(Commit `86b1183`, 2026-12-20). Er hat die ZIP
`tmbr-0.1.0-86b1183-macOS.zip` erzeugt
(SHA-256 `2895ab02752e6a8bcee66369e45796268bd6dd0ae33069aeeb8870dc5040678d`).
Ich habe die ZIP von der Release-Seite heruntergeladen und den Inhalt geprüft.
Ein früherer Lauf mit identischem Code
([50561043294](https://github.com/leanderdotmusic/tmbr/actions/runs/50561043294))
war ebenfalls grün.

| Prüfung | Umgebung | Ergebnis |
|---|---|---|
| Core-Unit-Tests (7 Testfälle) | Ubuntu, GCC | PASS |
| Core-Unit-Tests (7 Testfälle) | macOS 15 arm64, Apple Clang (Xcode 16.4) | PASS |
| Compile ohne Warnungen im eigenen Code | Core: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion` | PASS (0 Warnungen) |
| Universal Binary | `lipo -archs`, alle drei Bundles | `x86_64 arm64` |
| Ad-hoc-Signatur | `codesign --verify --deep --strict` | PASS |
| `auval -strict -v aufx Tmbr Lndr` | macOS 15 Runner | PASS |
| `pluginval` v1.0.4, Strenge 10, VST3 | macOS 15 Runner | PASS, 25 Testgruppen, 0 Warnungen |
| `pluginval` v1.0.4, Strenge 10, AU | macOS 15 Runner | PASS, 25 Testgruppen, 1 Warnung (siehe unten) |

**Die eine Warnung:** `Current program is -1... Is this correct?` (AU). Der
JUCE-AU-Wrapper meldet bei Plugins mit nur einem Programm (Preset-Slot) den
Index −1. pluginval weist darauf hin, wertet es aber nicht als Fehler. Mit dem
Preset-System in Phase 3 schaue ich mir das noch einmal an.

**Inhalt der Unit-Tests** (`tests/test_engine.cpp`):
- `prepare` akzeptiert gültige und lehnt kaputte Werte ab (0 Hz, negativ,
  NaN, Blockgröße 0)
- Bitgenauer Durchlauf für Sinus, Rauschen, Impuls und Sweep bei wechselnden
  Blockgrößen (1 … 512)
- Stille rein → Stille raus
- In-place-Verarbeitung
- NaN/±Inf am Eingang erscheinen nie am Ausgang
- Nicht vorbereitete Engine, zu große Blöcke und fehlender Eingang ergeben
  Stille
- Samplerate-Wechsel ist deterministisch (gleiches Ergebnis wie eine frische
  Instanz)

**Nicht geprüft (kann ich nicht):**
- Laden in Ableton Live 11.3.43 auf deinem Mac: Das zeigt erst dein Test, siehe
  [LISTENING_GUIDE.md](LISTENING_GUIDE.md).
- Der CI-Runner nutzt Xcode 16.4 und macOS 15, du hast Xcode 26.3. Für fertige
  Binaries spielt das keine Rolle, nur für lokale Builds.
