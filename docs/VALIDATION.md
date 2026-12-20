# Validierung

Alle Ergebnisse stammen aus der CI (GitHub Actions). Die vollständigen Logs
liegen in jeder Release-ZIP im Ordner `validation/` und als Artefakt
`validation-logs` am jeweiligen Workflow-Lauf.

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
