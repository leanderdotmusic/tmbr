# Architektur

## Überblick

```mermaid
flowchart TB
  subgraph plugin["plugin/ (JUCE, nur Desktop)"]
    PROC[TmbrAudioProcessor<br/>Stereo-Logik, Zustand, PDC]
    ED[TmbrAudioProcessorEditor<br/>+ TmbrLookAndFeel]
    PROC --- ED
  end
  subgraph core["core/ (C++17, ohne JUCE, ohne Exceptions/RTTI)"]
    ENG[tmbr::core::Engine<br/>mono]
    SAFE[Safety.h<br/>NaN/Inf-Guard, Grenzen]
    ENG --> SAFE
  end
  subgraph daisy["daisy/ (Phase 4)"]
    DMAIN[main.cpp<br/>libDaisy Audio-Callback]
  end
  PROC -->|Kanal L| ENG
  PROC -->|Kanal R| ENG2[Engine #2]
  DMAIN -.->|eine Instanz| ENG
  TESTS[tests/<br/>doctest + Testsignale] --> ENG
```

## Signalfluss (Phase 1)

```mermaid
flowchart LR
  IN[Stereo-Eingang aus Ableton] --> SPLIT{Kanäle}
  SPLIT -->|L| E1[Engine L<br/>Durchlauf + NaN-Guard]
  SPLIT -->|R| E2[Engine R<br/>Durchlauf + NaN-Guard]
  E1 --> OUT[Stereo-Ausgang]
  E2 --> OUT
```

Latenz: 0 Samples (an Ableton gemeldet über `setLatencySamples`).

## Verzeichnisse

| Pfad | Inhalt | Abhängigkeiten |
|---|---|---|
| `core/` | reine DSP-Bibliothek | nur C++17-Standardbibliothek |
| `plugin/` | JUCE-Wrapper, UI | JUCE 9.0.7, `core` |
| `tests/` | Unit-Tests, Testsignal-Generatoren | doctest 2.5.3, `core` |
| `scripts/` | Build, Signieren, Validieren, Paketieren, Installieren | macOS-Bordmittel |
| `.github/workflows/` | CI: Linux-Core-Tests, macOS-Build + Validierung + Release | |
| `docs/` | Dokumentation | |

## Regeln (gelten ab jetzt für jeden neuen Code)

- `core/` kennt JUCE nicht. Es wird mit `-fno-exceptions -fno-rtti` und
  strengen Warnungen gebaut.
- Im Audio-Pfad gibt es keine Heap-Allokation, keine Locks und kein I/O.
  Speicher wird nur in `prepare()` angelegt.
- Im Audio-Pfad wird nur mit `float` gerechnet.
- Jede `Engine` ist mono. Stereo-Entscheidungen fallen nur in `plugin/`.
- Beliebige Blockgrößen sind erlaubt (getestet mit 1, 2, 3, 17, 64, 128, 255
  und 512 Samples in wechselnder Folge).
- Ein Samplerate-Wechsel führt zu `prepare()` und damit zum identischen
  Zustand wie bei einer frischen Instanz (getestet).
- `reset()` macht das Verhalten deterministisch. Hosts rufen es bei
  Transport-Sprüngen und Offline-Renders auf.
