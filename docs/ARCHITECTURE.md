# Architektur

## Überblick

```mermaid
flowchart TB
  subgraph plugin["plugin/ (JUCE, nur Desktop)"]
    PROC[TmbrAudioProcessor<br/>Stereo-Logik, Zustand, PDC, Presets]
    PAR[Parameters.cpp<br/>APVTS-Layout, ParameterReader]
    ED[TmbrAudioProcessorEditor<br/>Knobs, Explain-Bereich]
    DISP[EnvelopeDisplay<br/>Hüllkurve IN/OUT + Ring]
    LAF[TmbrLookAndFeel]
    PAR --> PROC
    PROC -->|DisplayData, atomar| DISP
    ED --- DISP
    ED --- LAF
  end
  subgraph core["core/ (C++17, ohne JUCE, ohne Exceptions/RTTI)"]
    ENG[Engine<br/>mono, STFT-Rahmen]
    FFT[IFft / RealFft]
    CEP[CepstralEnvelope<br/>True Envelope]
    RING[FormantRing<br/>Rotation, Fold, Naht]
    MOD[Modulation.h<br/>OnePole, LorenzDrift, SafetyLimiter]
    SAFE[Safety.h<br/>NaN/Inf-Guard, Grenzen]
    PARAMS[Parameters.h<br/>Bereiche + Einheiten]
    ENG --> FFT
    ENG --> CEP
    ENG --> RING
    ENG --> MOD
    ENG --> SAFE
    CEP --> FFT
  end
  subgraph daisy["daisy/ (Phase 4)"]
    DMAIN[main.cpp<br/>libDaisy Audio-Callback]
  end
  PROC -->|Kanal L| ENG
  PROC -->|Kanal R| ENG2[Engine #2]
  PAR -.-> PARAMS
  DMAIN -.->|eine Instanz| ENG
  TESTS[tests/<br/>doctest + Testsignale] --> ENG
  TOOLS[tools/<br/>render, bench] --> ENG
```

## Signalfluss pro Kanal (Phase 2)

```mermaid
flowchart LR
  IN[Eingang] --> G1[NaN-Guard]
  G1 --> RB[Ringpuffer<br/>N Samples]
  G1 --> DD[Dry-Delay<br/>N Samples]
  RB -->|alle N/4 Samples| W1[Hann-Fenster]
  W1 --> F[FFT]
  F --> ENV[True Envelope<br/>Lifter = DETAIL]
  ENV --> RG[Formant-Ring<br/>ROTATE + Drift, SPAN, FOLD, LOW]
  RG --> GL[Gain-Lifter<br/>0,8 x DETAIL]
  GL --> LM[Pegelangleich<br/>±12 dB]
  LM --> AP[Gain x Betrag<br/>Phase unverändert]
  F --> AP
  AP --> TAP{LISTEN-Tap}
  TAP --> IF[IFFT + Hann]
  IF --> OLA[Overlap-Add]
  OLA --> MIX[MIX]
  DD --> MIX
  MIX --> BY[Bypass-Überblendung]
  DD --> BY
  BY --> LIM[Sicherheitslimiter<br/>abschaltbar]
  LIM --> G2[NaN-Prüfung] --> OUT[Ausgang]
```

**Latenz:** N Samples (2048 bei 44,1/48 kHz, 4096 bei 88,2/96 kHz), per
`setLatencySamples` an Ableton gemeldet. Auch im Bypass bleibt sie gleich
(der Bypass mischt das verzögerte Original), damit Ableton nicht neu
ausgleichen muss.

**Thread-Grenze:** Der Audio-Thread schreibt Hüllkurven-Punkte und Ringdaten
als `std::atomic<float>` in `DisplayData`. Die Grafik liest sie mit 30 Hz.
Es gibt keine Locks. Ein Riss zwischen zwei Frames wäre nur ein kurzer
optischer Fehler.

## Verzeichnisse

| Pfad | Inhalt | Abhängigkeiten |
|---|---|---|
| `core/` | reine DSP-Bibliothek | nur C++17-Standardbibliothek |
| `plugin/` | JUCE-Wrapper, UI | JUCE 9.0.7, `core` |
| `tests/` | Unit-Tests, Testsignal-Generatoren | doctest 2.5.3, `core` |
| `tools/` | `tmbr_render` (Offline-Render als WAV), `tmbr_bench` (CPU) | `core` |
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
