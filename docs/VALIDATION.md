# Validierung

Alle Ergebnisse stammen aus der CI (GitHub Actions). Die vollständigen Logs
liegen in jeder Release-ZIP im Ordner `validation/` und als Artefakt
`validation-logs` am jeweiligen Workflow-Lauf.

## Phase 1 – v0.1.0

**Gemessen** im Lauf
[50561043294](https://github.com/leanderdotmusic/tmbr/actions/runs/50561043294)
(Commit `3517811`, 2026-12-20). Das ist der Code-Stand von v0.1.0, danach
kamen nur noch Doku- und CI-Änderungen.

| Prüfung | Umgebung | Ergebnis |
|---|---|---|
| Core-Unit-Tests (7 Testfälle) | Ubuntu, GCC | PASS |
| Core-Unit-Tests (7 Testfälle) | macOS 15 arm64, Apple Clang (Xcode 16.4) | PASS |
| Compile ohne Warnungen im eigenen Code | Core: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion` | PASS (0 Warnungen) |
| Universal Binary | `lipo -archs`, alle drei Bundles | `x86_64 arm64` |
| Ad-hoc-Signatur | `codesign --verify --deep --strict` | PASS |
| `auval -strict -v aufx Tmbr Lndr` | macOS 15 Runner | PASS |
| `pluginval` v1.0.4, Strenge 10, VST3 | macOS 15 Runner | PASS (Laufzeit ≈ 40 s) |
| `pluginval` v1.0.4, Strenge 10, AU | macOS 15 Runner | PASS (Laufzeit ≈ 51 s) |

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
