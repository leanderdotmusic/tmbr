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
    BASE[SpectralEngine<br/>mono, STFT, Scheiben-Planung,<br/>Mix, Bypass, Limiter, Taps]
    ENG[Engine<br/>Konzept A]
    MEMENG[MembraneEngine<br/>Konzept C]
    FFT[IFft / RealFft]
    CEP[CepstralEnvelope<br/>True Envelope]
    RING[FormantRing<br/>Rotation, Fold, Naht]
    MEM[FormantMembrane<br/>64 Bänder, Masse-Feder]
    MOD[Modulation.h<br/>OnePole, LorenzDrift, SafetyLimiter]
    SAFE[Safety.h<br/>NaN/Inf-Guard, Grenzen]
    PARAMS[Parameters.h / MembraneParameters.h<br/>Bereiche + Einheiten]
    ENG -->|erbt| BASE
    MEMENG -->|erbt| BASE
    BASE --> FFT
    BASE --> CEP
    BASE --> MOD
    BASE --> SAFE
    ENG --> RING
    MEMENG --> MEM
    CEP --> FFT
  end
  subgraph daisy["daisy/ (Phase 4)"]
    DMAIN[main.cpp<br/>libDaisy Audio-Callback]
  end
  PROC -->|Kanal L + R,<br/>je eine Instanz| BASE
  PAR -.-> PARAMS
  DMAIN -.->|eine Instanz| BASE
  TESTS[tests/<br/>doctest + Testsignale] --> BASE
  TOOLS[tools/<br/>render, bench] --> BASE
```

## Zwei Plugins aus denselben Quellen (seit v0.3.0)

```mermaid
flowchart LR
  SRC[plugin/src<br/>Processor, Editor, Display, Parameter] --> FA[FlavorA.h<br/>Engine, 6 Regler, 10 Presets]
  SRC --> FC[FlavorC.h<br/>MembraneEngine, 6 Regler, 12 Presets]
  FA --> PA["tmbr<br/>Lndr/Tmbr<br/>com.leanderdotmusic.tmbr"]
  FC --> PC["tmbr C<br/>Lndr/Tmbc<br/>com.leanderdotmusic.tmbrc"]
```

Die Wahl fällt beim Kompilieren (`TMBR_FLAVOR_MEMBRANE`), nicht zur Laufzeit.
Jedes Plugin enthält nur seine eigene Engine im Audio-Pfad.

## Signalfluss pro Kanal (Konzept A)

```mermaid
flowchart LR
  IN[Eingang] --> G1[NaN-Guard]
  G1 --> RB[Ringpuffer<br/>N Samples]
  G1 --> DD[Dry-Delay<br/>N + Hop Samples]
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

## Signalfluss pro Kanal (Konzept C)

```mermaid
flowchart LR
  F[FFT] --> ENV[True Envelope<br/>DETAIL fest 2,5 ms]
  ENV --> BANDS[64 log. Bänder<br/>40 Hz bis 16 kHz,<br/>Mittelwert abgezogen]
  BANDS --> TILT[TILT<br/>Ziel verschoben]
  DRV[DRIVE<br/>Lorenz-Welle] --> TILT
  TILT --> MEM[Membran<br/>MASS, TENSION, DAMP, DRIVE]
  MEM --> GAIN[Gain = DEPTH x<br/>Membran − Form]
  BANDS --> GAIN
  GAIN --> LM[Pegelangleich<br/>±12 dB]
  LM --> AP[Gain x Betrag<br/>Phase unverändert]
  F --> AP
  AP --> REST[IFFT, Overlap-Add, Mix,<br/>Bypass, Limiter<br/>wie bei A]
```

## Arbeitsplanung in Scheiben (seit v0.3.0)

```mermaid
sequenceDiagram
  participant H as Host-Callbacks (z. B. 32 Samples)
  participant E as SpectralEngine
  Note over E: Frame-Beginn: Fenster voll
  H->>E: Callback 1
  E->>E: Scheibe 0 (Vorwärts-FFT)
  H->>E: Callback 2
  E->>E: Scheibe 1 (Hüllkurve, Teil 1)
  H->>E: …
  E->>E: letzte Scheibe (IFFT + Overlap-Add)
  Note over E: nach der halben Hop-Zeit fertig
  Note over E: nächster Frame-Beginn: fertiger Hop wird ausgegeben
```

Jede Scheibe kostet etwa eine FFT. Wann welche Scheibe läuft, hängt nur von
der Samplezahl seit Frame-Beginn ab, nicht von der Puffergröße. Deshalb ist
der Ausgang bei jeder Puffergröße bitgleich.

**Latenz:** N + Hop Samples (2560 bei 44,1/48 kHz, 5120 bei 88,2/96 kHz,
also etwa 53 ms). Der zusätzliche Hop entsteht durch die Scheiben-Planung
(D-019). Sie wird per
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
- Jede Engine (`Engine`, `MembraneEngine`) ist mono. Stereo-Entscheidungen fallen nur in `plugin/`.
- Beliebige Blockgrößen sind erlaubt (getestet mit 1, 2, 3, 17, 64, 128, 255
  und 512 Samples in wechselnder Folge).
- Ein Samplerate-Wechsel führt zu `prepare()` und damit zum identischen
  Zustand wie bei einer frischen Instanz (getestet).
- `reset()` macht das Verhalten deterministisch. Hosts rufen es bei
  Transport-Sprüngen und Offline-Renders auf.
