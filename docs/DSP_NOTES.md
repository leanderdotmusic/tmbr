# DSP-Notizen

Pro Modul: Zweck, Mathematik in einfachen Worten, Parameter, klangliche
Wirkung, bekannte Artefakte, Quellen. Zahlen mit **[gemessen]** stammen aus
den Tests oder Tools in diesem Repo (Linux-Container, synthetische Signale).
**[vermutet]** heißt: plausibel, aber nicht gemessen oder gehört.

Stand: v0.3.0. Zwei Konzepte teilen sich denselben STFT-Rahmen
(`SpectralEngine`): **Konzept A „Formant-Rotation“** (Plugin *tmbr*) und
**Konzept C „Formant-Membran“** (Plugin *tmbr C*, ab Abschnitt
[Konzept C](#konzept-c-formant-membran)).

## Konzept A: die Idee in einem Absatz

Jeder Klang hat einen groben Umriss über seinem Spektrum, die **Hüllkurve**.
Bei Stimme sind das die Formanten, also das, was ein „a“ von einem „i“
unterscheidet. tmbr legt diesen Umriss auf einen **Ring**: Ein Frequenzbereich
(z. B. 100 Hz bis 6,4 kHz) wird an den Enden zusammengeklebt. ROTATE dreht den
Umriss auf diesem Ring. Was oben hinausläuft, kommt unten wieder herein. Die
Obertöne (die Tonhöhe) bleiben, wo sie sind. Nur ihre Lautstärken werden nach
dem gedrehten Umriss neu verteilt. Ein normaler Formant-Shifter schiebt den
Umriss und verliert, was über den Rand fällt. tmbr wickelt es herum. Bei
kleiner Drehung klingt es also ähnlich, bei großer völlig anders (Zischlaute
landen im Bass, Bassresonanzen in der Luft).

## Signalfluss pro Kanal

```
Eingang → NaN-Guard → Ringpuffer → [alle N/4 Samples ein Frame, dessen Arbeit
   in Scheiben über den nächsten halben Hop verteilt wird:]
   Hann-Fenster → FFT → Hüllkurve (True Envelope)
   → A: Ring-Warp + Gain-Lifter   |   C: Bänder → Membran → Gain
   → Pegelangleich → Gain × Spektrum (Phase bleibt)
   → IFFT → Hann-Fenster → Overlap-Add
→ Mix mit trockenem, latenzgleichem Signal → Bypass-Überblendung
→ Sicherheitslimiter → Ausgangs-NaN-Prüfung → Ausgang
```

## STFT-Rahmen (`SpectralEngine`, für A und C gleich)

**Zweck:** Das Signal in kurze, überlappende Stücke zerlegen, im
Frequenzbereich bearbeiten und lückenlos wieder zusammensetzen.

**Mathematik:**
- Fenstergröße N = 2048 bei 44,1/48 kHz, 4096 bei 88,2/96 kHz, 8192 ab
  176,4 kHz. Ziel ist überall etwa 43 ms (`kTargetWindowSeconds =
  2048/48000`). So klingt es bei jeder Samplerate gleich.
- Hop = N/4 (75 % Überlappung). Hann-Fenster vor der FFT und nach der IFFT.
  Bei dieser Überlappung summieren sich die quadrierten Hann-Fenster genau zu
  1,5. Darum wird mit 1/1,5 skaliert (`kOlaScale`). Ohne Bearbeitung kommt
  das Eingangssignal zurück.
- **Latenz = N + Hop Samples** (2560 bei 48 kHz = 53,3 ms; bis v0.2.0
  waren es N = 42,7 ms). Sie wird per PDC an Ableton gemeldet. Der trockene
  Pfad wird um genau diese Zeit verzögert, damit Dry/Wet ohne Kammfilter
  mischt. Den zusätzlichen Hop braucht die Verteilung der Arbeit (nächster
  Abschnitt).

**Gemessen:** Neutrale Einstellung gegen das verzögerte Original:
Differenz < −80 dB (Test). Die Latenz ist bei 44,1, 48 und 96 kHz
sample-genau (Test). Mix 0 % und Bypass sind bitgenau (< −200 dB, Test).

## Echtzeit-Planung: Arbeit in Scheiben (seit v0.3.0)

**Problem (Fehler in v0.2.0):** Ein Frame kostet etwa 14 FFTs: Analyse,
5 Glättungen à 2 FFTs für die True Envelope, 2 für den Gain-Lifter und die
Synthese. In v0.2.0 lief all das in *einem* Audio-Callback, einmal pro Hop.
Ableton gibt jedem Callback nur so viel Zeit, wie der Puffer lang ist
(32 Samples bei 96 kHz = 333 µs). Bei hohen Sampleraten und kleinen Puffern
reichte das nicht. Der Callback kam zu spät, und Ableton spielte einmal pro
Hop eine Lücke. Das waren die „furzigen“ Geräusche bei 88,2/96 kHz.

**Lösung:** Die Arbeit eines Frames wird in Scheiben von etwa **einer FFT**
geschnitten. Die Scheiben werden gleichmäßig über die erste Hälfte des
*nächsten* Hops verteilt (`kSliceSpreadFraction = 0.5`). Die zweite Hälfte
ist Reserve. Der Zeitplan hängt nur von der Sample-Position ab, nie von der
Puffergröße. Darum ist das Ergebnis bei jeder Puffergröße bitgleich
(Test). Preis: ein Hop mehr Latenz (+10,7 ms).

Außerdem werden jetzt auch Blöcke verarbeitet, die größer sind als beim
Vorbereiten angekündigt. In v0.2.0 wurden solche Blöcke stummgeschaltet,
falls ein Host sie geschickt hätte.

**Gemessen** (`tmbr_bench`, Linux-Container, Stereo = 2 Engines pro Callback,
Konzept A, 99,9-%-Perzentil der Callback-Dauer als Anteil der verfügbaren Zeit):

| 96 kHz, Puffer | v0.2.0 | v0.3.0 |
|---|---|---|
| 16 Samples | 403 % | 47 % |
| 32 Samples | 208 % | 35 % |
| 64 Samples | 122 % | 23 % |
| 128 Samples | 61 % | 28 % |

Über 100 % heißt, der Callback ist zu spät, also Aussetzer. Bei 48 kHz lag
v0.2.0 bei 16 Samples ebenfalls über 100 % (116 %), jetzt bei 15 %. Die
Messung schwankt von Lauf zu Lauf um einige Prozentpunkte. Auf deinem
M1 Max ist sie nicht gemessen. Dort ist die CPU pro Kern vermutlich ähnlich
schnell oder schneller [vermutet].

## FFT (`IFft`, `RealFft`)

**Zweck:** Reelle FFT hinter einer eigenen Schnittstelle. Auf der Daisy wird
sie später durch CMSIS `arm_rfft_fast_f32` ersetzt.

**Mathematik:** Klassische Radix-2-FFT auf N/2 komplexen Punkten plus ein
Entpackschritt. Das Ausgabeformat ist genau das von CMSIS: `[Re(DC),
Re(Nyquist), Re1, Im1, Re2, Im2, …]`. Die inverse FFT skaliert mit 1/N. Die
Drehfaktoren (Twiddles) werden in `prepare()` in `double` berechnet und als
`float` gespeichert.

**Gemessen:** Hin und zurück (FFT, dann IFFT) Fehler < 1e-5 bei N = 16,
2048 und 8192. Vorwärts stimmt sie mit einer naiven DFT im Rahmen der
float-Genauigkeit überein (Test).

**Quelle:** Standard-Lehrbuchverfahren. Das Packformat ist in der CMSIS-DSP-
Dokumentation zu `arm_rfft_fast_f32` beschrieben.

## Hüllkurve (`CepstralEnvelope`)

**Zweck:** Die Klangfarbe (den Umriss) von den einzelnen Obertönen trennen.

**Mathematik in einfachen Worten:**
1. Logarithmus des Betragsspektrums nehmen. Jetzt ist „Umriss + Zacken“ eine
   Summe statt ein Produkt.
2. Darauf noch einmal eine FFT. Das ist das **Cepstrum**. Langsame Formen
   (der Umriss) landen vorne, schnelle Zacken (die Obertöne im Abstand der
   Grundfrequenz) weiter hinten.
3. Nur den vorderen Teil behalten (**Lifter**) und zurücktransformieren.
   Das ergibt die geglättete Hüllkurve.
- Die Lifter-Länge in Samples ist DETAIL (ms) × Samplerate. Die letzten 25 %
  werden mit einem halben Kosinus ausgeblendet (`kLifterTaperFraction`), damit
  der harte Schnitt keine Wellen in die Hüllkurve zeichnet.
- **True Envelope** (Röbel & Rodet): Eine einfache Cepstrum-Glättung läuft
  *durch die Mitte* zwischen den Obertönen und liegt damit unter den Spitzen.
  Darum wird wiederholt: Wo das Spektrum über der Hüllkurve liegt, wird es
  übernommen, dann neu geglättet. Nach 4 Durchgängen liegt die Kurve auf den
  Spitzen der Obertöne. Das macht sie unabhängiger davon, wo die Obertöne
  gerade liegen, und damit ruhiger bei Vibrato.
- Untergrenze der Leistung `kPowerFloor = 1e-10` (−100 dB), damit log(0)
  nie auftritt.

**Parameter:** DETAIL (0,5–8 ms).

**Klang:** Die Auflösung der Hüllkurve ist grob 1/DETAIL. Bei 2,5 ms
(Standard) folgt sie Strukturen ab etwa 400 Hz Breite. Kleines DETAIL heißt
nur grobe Helligkeit, großes DETAIL einzelne Formanten.
**Wichtig:** Ist DETAIL länger als die Periodendauer der Stimme (bei 140 Hz
etwa 7 ms), sieht die Hüllkurve die einzelnen Obertöne. Dann werden *Obertöne*
mitrotiert, und es klingt metallisch und tonal. Das ist der Zweck des Presets
„EXTREME Harmonic Spin“, im Normalbetrieb aber ein Fehlerbild.

**Gemessen (Vibrato-Flattern, Stimme mit Vibrato, ROTATE 0,25):**
Standardabweichung der Bandpegel um ihren 150-ms-Trend, 5-ms-Raster.

| Variante | 80–300 Hz | 300–2000 Hz | 2–8 kHz |
|---|---|---|---|
| Eingang | 0,49 dB | 1,22 dB | 1,43 dB |
| einfaches Cepstrum | 1,34 dB | 1,30 dB | 1,96 dB |
| True Envelope (4 It.) | 1,24 dB | 0,63 dB | 1,43 dB |
| True Envelope + Gain-Lifter (Standard) | 0,75 dB | 0,69 dB | 1,46 dB |

Das Flattern im Bass ist also noch etwas höher als im Eingang (0,75 statt
0,49 dB). Ob man das hört, kann ich nicht beurteilen, siehe Hör-Anleitung.

**Quellen:**
- A. Röbel, X. Rodet: „Efficient Spectral Envelope Estimation and its
  application to pitch shifting and envelope preservation“, DAFx 2005.
- Cepstrum allgemein: B. Bogert, M. Healy, J. Tukey (1963). Lehrbuchwissen,
  z. B. in Oppenheim & Schafer, „Discrete-Time Signal Processing“.

## Formant-Ring (`FormantRing`)

**Zweck:** Aus der Hüllkurve und den Reglern einen Gain pro Frequenzband
berechnen.

**Mathematik:**
- Der Ring reicht von LOW bis LOW·2^SPAN, gemessen in Oktaven (log2), weil
  wir Tonhöhen und Formanten logarithmisch hören.
- Position eines Bands auf dem Ring: u = (log2 f − log2 LOW) / SPAN,
  0 = unten, 1 = oben.
- Woher dieses Band seinen Umriss holt:
  `quelle = Bruchteil( u − ROTATE + F/(2π) · sin(2π·u) )`.
  - ROTATE in Umdrehungen: 0,25 = eine Vierteldrehung, also SPAN/4 Oktaven.
  - „Bruchteil“ ist das Herumwickeln: 1,1 wird 0,1.
  - Der Sinusterm ist FOLD. F = FOLD% × 3. Bei F < 1 wird die Achse nur
    gestaucht und gedehnt. Ab F = 1 faltet sie sich zurück, dann liest
    dieselbe Quelle an mehreren Stellen, und Formanten erscheinen doppelt.
- Gain = Hüllkurve(quelle) / Hüllkurve(hier), auf +24 dB / −36 dB begrenzt
  (`kMaxGainDb`, `kMinGainDb`). Die Grenze verhindert, dass Rauschen in
  stillen Bändern um 60 dB hochgezogen wird.
- **Naht:** Wo Ringende und Ringanfang zusammenstoßen, wird über 0,5 Oktaven
  weich überblendet (`kSeamWidthOct`). Die Überblendung wächst mit der
  Verschiebung. Bei winziger Drehung bleibt sie aus, damit kleine Drehungen
  sauber bleiben.
- **Randblende:** An beiden Enden des Rings blendet der Gain über 0,5 Oktaven
  auf 0 dB aus (`kEdgeFadeOct`). Außerhalb des Rings bleibt alles unverändert.
- **Nur Beträge ändern sich, Phasen nie.** Darum bleibt die Tonhöhe erhalten.

**Parameter:** ROTATE, SPAN, FOLD, LOW (siehe [PARAMETERS.md](PARAMETERS.md)).

**Gemessen:**
- Tonhöhe bleibt erhalten bei ROTATE 0,15 / 0,5 / −0,3, Abweichung < 2 %
  (Autokorrelations-Tracker, Test).
- Hüllkurve verschiebt sich wie behauptet: Ein Resonanzbuckel bei 500 Hz
  wandert bei SPAN 6 und ROTATE 1/6 um +1 Oktave (Faktor 2,0, ±8 %), bei
  −1/6 um −1 Oktave (±10 %) und bei 1/12 um eine halbe Oktave (Faktor 1,414)
  (Test, DETAIL 4).
- Herumwickeln: Energie vom oberen Ringende erscheint unten um > 10 dB
  verstärkt (Test).

**Bekannte Artefakte:**
- **Steile Kante an der Naht und am oberen Ringende** [im Spektrogramm
  gesehen]. Wenn dort viel Energie ankommt, kann es als heller Rand hörbar
  sein [vermutet].
- **Geisterformant:** Bei grobem DETAIL bleibt ein Rest des Originalumrisses
  stehen, weil die Hüllkurve nicht alles erfasst [im Spektrogramm gesehen].
- **Kein Rauschen wird erzeugt:** Wo die Quelle keine Energie hat (zwischen
  Obertönen, in Pausen), kann auch die Verstärkung nichts herzaubern. Ein
  gedrehtes „s“ in den Bass klingt darum nach gefiltertem Rauschen, nicht nach
  einer tiefen Stimme. Das ist so gewollt.

**Quellen / Verwandtes:**
- Der Ringgedanke ist mit der Shepard-Skala verwandt (R. Shepard, „Circularity
  in Judgments of Relative Pitch“, JASA 1964). Dort ist es die Tonhöhe, hier
  die Klangfarbe.
- Formantdaten für die Testsignale: G. Peterson, H. Barney, „Control Methods
  Used in a Study of the Vowels“, JASA 1952.

## Gain-Lifter

**Zweck:** Vor-Echos und Flattern verringern.

**Mathematik:** Der berechnete Gain (in dB) wird mit demselben
Cepstrum-Verfahren noch einmal geglättet, mit 0,8 × DETAIL als Lifter.
Ein weicherer Gain bedeutet eine kürzere Filterantwort im Zeitbereich, also
weniger „Verschmieren“ vor einen Anschlag.

**Gemessen (Drums, ROTATE 0,25, Pegel 2–35 ms vor dem Anschlag relativ zum
Anschlag):**

| Variante | Schlag 1 | Schlag 2 | Schlag 3 |
|---|---|---|---|
| Eingang | −119 dB | −123 dB | −119 dB |
| ohne Gain-Lifter | −33 dB | −21 dB | −36 dB |
| mit Gain-Lifter (Standard) | −52 dB | −31 dB | −56 dB |

**Bekanntes Artefakt:** Vor-Echo ist reduziert, aber nicht weg (−31 dB im
schlechtesten Fall). Das ist der Preis jeder FFT-Bearbeitung mit 43-ms-Fenster.
Kleinere Fenster würden es verringern, aber die Hüllkurve im Bass ungenauer
machen.

## Pegelangleich

**Zweck:** Rotation verschiebt Energie. Ohne Ausgleich würde tmbr je nach
Einstellung deutlich lauter oder leiser. Das verfälscht den A/B-Vergleich.

**Mathematik:** Pro Frame wird die Energie vorher und nachher verglichen. Die
Korrektur ist die Wurzel aus dem Verhältnis (Energie ist Amplitude²), geglättet mit τ = 100 ms
(`kLevelMatchTau`) und auf ±12 dB begrenzt (`kLevelMatchMaxDb`). Unter einer
Energieschwelle von 1e-6 wird nicht nachgeregelt (`kLevelMatchGate`), damit
Rauschen in Pausen nicht hochgezogen wird.

**Gemessen:** Ohne Limiter bleibt der Ausgangspegel bei allen getesteten
Signalen und extremen Einstellungen im Bereich −24 bis +12 dB relativ zum
Eingang (Test).

## Drift (Lorenz-Attraktor)

**Zweck:** ROTATE langsam und organisch wandern lassen, ohne die
Gleichförmigkeit eines LFOs.

**Mathematik:** Das Lorenz-System (σ = 10, ρ = 28, β = 8/3) ist ein
klassisches chaotisches System. Sein x-Wert schwankt unregelmäßig zwischen
etwa −20 und +20, wechselt aber nie abrupt. Normiert auf ±1 wird er zu ROTATE
addiert:
- Tiefe bis 0,35 Umdrehungen (`kMaxDepthTurns`),
- Tempo 0,05 bis 0,65 Zeiteinheiten pro Sekunde (`kMinSpeed`, `kMaxSpeed`),
  beides steigt mit DRIFT.
- Nach `reset()` startet es immer gleich (2000 Vorlaufschritte). Damit ist
  ein Offline-Export reproduzierbar.

**Gemessen:** Zwei Durchläufe mit gleichem Signal sind bitgleich (Test).

**Quelle:** E. Lorenz, „Deterministic Nonperiodic Flow“, J. Atmos. Sci. 1963.

## Glättung (`OnePole`)

Alle Regler laufen durch einen Tiefpass erster Ordnung, damit Drehen nicht
knackt. Ringparameter werden pro Frame geglättet (τ = 50 ms), Mix und Bypass
pro Sample (τ = 20 ms). **Gemessen:** Springen MIX (0/100 %) und ROTATE (0/0,5) in jedem
256er-Block hin und her, bleibt der größte Sprung von Sample zu Sample bei
einem Sinus mit Pegel 0,3 unter 0,05 (Test). Es entsteht also kein Klick.

## Sicherheitslimiter

**Zweck:** Schutz für Ohren und Lautsprecher bei extremen Einstellungen oder
kaputtem Eingang.

**Mathematik:** Bis 0,8 (−1,9 dBFS) bleibt das Signal unverändert. Darüber
wird es per tanh weich gebogen und erreicht nie 1,0 (0 dBFS). Er hat kein
Gedächtnis (kein Attack/Release) und darum keine Latenz und kein Pumpen. Er
verzerrt aber, wenn er arbeitet. Darum leuchtet im UI ein Punkt, wenn er
eingreift.

**Gemessen:** Feindliche Eingänge (NaN, Inf, 1e30) ergeben endliche Werte
≤ 1,0 (Test).

## Abhörpunkte (Explain-Taps)

Nur auf dem Desktop. Mit `TMBR_ENABLE_EXPLAIN=0` fallen sie weg (Daisy).

| Tap | Was man hört |
|---|---|
| OUT | normaler Ausgang |
| WET | nur das bearbeitete Signal (Mix ignoriert) |
| DELTA | WET minus trocken: nur das, was tmbr verändert |
| ENV IN | die Eingangs-Hüllkurve als gefärbtes Rauschen (Zufallsphasen) |
| ENV OUT | die gedrehte Hüllkurve als gefärbtes Rauschen |
| FINE | Feinstruktur: Spektrum geteilt durch die Hüllkurve („gebleicht“) |

**Bekanntes Artefakt:** Umschalten zwischen Taps erfolgt ohne Überblendung
und kann knacken. Das ist ein Analysewerkzeug, kein Effekt.

## NaN-Guard und Denormals

Eingang: Nicht-endliche Samples werden zu 0 (Bitmusterprüfung, robust gegen
`-ffast-math`). Ausgang: Taucht trotzdem ein NaN auf, wird die Engine im
nächsten Block zurückgesetzt. Denormals: `ScopedNoDenormals` im Plugin,
auf der Daisy ein FPU-Flag.

## CPU

**Gemessen** (`tmbr_bench`, Linux-Container, x86-64, eine Engine = ein Kanal,
Durchschnitt):

| Samplerate | N | A: µs pro Hop | A: Last | C: µs pro Hop | C: Last |
|---|---|---|---|---|---|
| 44,1 kHz | 2048 | 162 | 1,4 % | 137 | 1,2 % |
| 48 kHz | 2048 | 161 | 1,5 % | 138 | 1,3 % |
| 88,2 kHz | 4096 | 327 | 2,8 % | 283 | 2,4 % |
| 96 kHz | 4096 | 325 | 3,0 % | 283 | 2,7 % |

Auf einem M1 Max nicht gemessen, vermutlich ähnlich oder niedriger
[vermutet]. Daisy-Zahlen folgen in Phase 4.

---

# Konzept C: Formant-Membran

## Die Idee in einem Absatz

Die Hüllkurve formt den Ausgang nicht direkt. Sie **zieht an einer Membran**,
die entlang der Frequenzachse liegt. Jedes Frequenzband ist eine Masse an
einer Feder, die zur echten Hüllkurve hinzieht. Nachbarbänder sind mit
Gummibändern verbunden, und Reibung bremst. Ausgegeben wird die Klangfarbe
der Membran: Sie folgt der Stimme mit Trägheit, schießt über, schwingt nach
und schickt Wellen die Frequenzachse entlang. Wo A eine *Verschiebung* der
Klangfarbe ist, ist C ein *Zeitverhalten* der Klangfarbe. Bei gleichbleibenden
Klängen passiert deshalb wenig (außer mit TENSION, TILT oder DRIVE). Die
Tonhöhe bleibt wie bei A erhalten, weil nur Beträge geändert werden.

## Formant-Membran (`FormantMembrane`)

**Zweck:** Das physikalische Modell. 64 Bänder, jedes mit Position e (in dB)
und Geschwindigkeit v.

**Formeln in einfachen Worten** (pro Hop, für jedes Band i, x = Ziel):
```
Beschleunigung = Federhärte · (x_i − e_i)                Feder zum Ziel
               + Kopplung · (e_links − 2·e_i + e_rechts)  Gummibänder zu den Nachbarn
               − Reibung · v_i                            Dämpfung
Federhärte     = ω₀² · (1 + DRIVE · ((x_i − e_i) / 12 dB)²)  nichtlineare Feder
v_i ← v_i + Δt · Beschleunigung      (Reibung implizit gerechnet)
e_i ← e_i + Δt · v_i
```
- ω₀ (Eigenfrequenz) kommt von MASS, die Kopplung von TENSION, die Reibung
  (Dämpfungsgrad ζ) von DAMP.
- **Stabilität:** Das Verfahren (semi-implizites Euler) explodiert, wenn
  Δt·√(Federhärte + 4·Kopplung) ≥ 2 wird. Die Werte werden so begrenzt, dass
  es höchstens 1,8 wird (`kStabilityLimit`). Die Reibung wird implizit
  gerechnet und ist damit bei jeder Stärke stabil. Zusätzlich darf kein Band
  mehr als 48 dB von seinem Ziel abweichen (`kMaxDeviationDb`), und es gibt
  eine NaN-Prüfung.
- Freie Enden: Am untersten und obersten Band fehlt ein Nachbar. Er zählt
  dann als gleich hoch wie das Band selbst.

**Gemessen (Tests):**
- Auf einem konstanten Ziel bleibt die Membran exakt in Ruhe.
- Ein Sprung von 12 dB bei ζ = 0,05 schießt um mehr als 6 dB über. Bei ζ = 2
  gibt es kein Überschwingen, nur Verzögerung.
- 16-fache Eigenfrequenz ergibt bei kritischer Dämpfung mehr als 8-fach
  schnelleres Folgen.
- Ohne Kopplung bewegen sich Nachbarbänder nicht. Mit Kopplung (40 rad/s)
  bewegt sich ein Band 8 Bänder (~1,1 Oktaven) entfernt um mehr als 0,5 dB.
- Bei allen Kombinationen aus Eigenfrequenz 0–1000 Hz, Kopplung 0–10⁶,
  ζ 0–50 und DRIVE 1, mit wilden Zielsprüngen (±60 dB), bleibt alles endlich
  und innerhalb von 48 dB.

**Quellen / Verwandtes:**
- Masse-Feder-Modelle aus der Physical-Modeling-Synthese: C. Cadoz,
  A. Luciani, J.-L. Florens, „CORDIS-ANIMA: A Modeling and Simulation System
  for Sound and Image Synthesis“, Computer Music Journal 17(1), 1993.
- Semi-implizites (symplektisches) Euler-Verfahren: Standard-Lehrbuchwissen
  der numerischen Mechanik, z. B. E. Hairer, C. Lubich, G. Wanner, „Geometric
  Numerical Integration“, Springer.
- Einen direkten Vorgänger (Membran auf der Frequenzachse der Hüllkurve)
  kenne ich nicht. Ausschließen kann ich ihn nicht.

## Membran-Engine (`MembraneEngine`)

**Zweck:** Verbindet Hüllkurve, Membran und Ausgang.

**Ablauf pro Frame:**
1. **Hüllkurve** wie bei A (True Envelope, 4 Iterationen), aber mit festem
   DETAIL von 2,5 ms (`kDetailSeconds`). Ein siebter Regler war nicht frei.
2. **64 Bänder**, logarithmisch von 40 Hz bis 16 kHz, also etwa 7,3 Bänder
   pro Oktave (`kLowestBandHz`, `kHighestBandHz`). Breite Bänder mitteln über
   ihre FFT-Bins, schmale (im Bass) lesen den Wert in der Bandmitte.
3. **Nur die Form, nicht die Lautstärke:** Vom Bandverlauf (in dB) wird der
   Mittelwert abgezogen. Die Membran sieht also nur die *Form* der
   Klangfarbe. Ohne diesen Schritt würde die träge Membran jeden Einsatz nach
   einer Pause erst „hochfahren“, und jeder Anschlag wäre um bis zu 36 dB
   leiser. So bleiben Lautstärke und Transienten unmittelbar.
4. **Ziel der Membran** = Form, um TILT Oktaven verschoben, plus bei DRIVE
   eine langsame Welligkeit: 1,5 Perioden über den ganzen Bandbereich, bis
   ±6 dB, deren Stärke ein Lorenz-Attraktor unregelmäßig an- und
   abschwellen lässt (`kSelfDriveDb`, `kRippleCycles`).
5. **Ein Membran-Schritt** (Δt = Hop ≈ 10,7 ms).
6. **Gain pro Band** = DEPTH × (Membran − Form). Bei DEPTH 100 % hat der
   Ausgang die Form der Membran, bei 0 ist er neutral.
7. Auf die FFT-Bins interpoliert (linear auf der Bandachse), auf +24/−36 dB
   begrenzt, dann Pegelangleich und Anwendung wie bei A.

**Parameter-Abbildung** (Einzelheiten in [PARAMETERS.md](PARAMETERS.md)):
- MASS 0–100 % → Eigenfrequenz 12 Hz bis 0,3 Hz (logarithmisch).
- TENSION 0–100 % → Kopplung 0–60 rad/s (quadratisch). 60 rad/s entspricht
  etwa 8 Oktaven pro Sekunde Wellengeschwindigkeit.
- DAMP 0–100 % → Dämpfungsgrad ζ 0,03 bis 2 (logarithmisch). 1 heißt kritisch
  gedämpft (kein Überschwingen).
- DRIVE 0–100 % → nichtlineare Feder plus Eigenantrieb.

**Gemessen (Tests):**
- DEPTH 0 ist neutral (< −80 dB), auch bei DRIVE 100 %.
- Stille bleibt Stille, auch bei Extremwerten. Feindliche Eingänge (NaN, Inf,
  1e30) ergeben nur endliche Werte ≤ 1,0.
- Pegel ohne Limiter bei Extremwerten: zwischen −24 und +12 dB (Stimme,
  Drums, Rauschen).
- Tonhöhe bleibt erhalten (±2 %, bei Standard- und Extremwerten).
- TILT +1 Oktave verschiebt einen Formanten bei 500 Hz auf das Doppelte
  (±10 %).
- **Gedächtnis:** Nach einem Wechsel von einem 500-Hz- zu einem
  2,5-kHz-Formanten hält eine schwere Membran (MASS 85, DAMP 60) den alten
  Formanten im Zeitraum 50–250 ms nach dem Wechsel **30 dB** stärker als das
  Eingangssignal. Eine leichte, stark gedämpfte Membran (MASS 0, DAMP 100)
  hält ihn nur **2,4 dB** stärker.
- Bitgleich bei Puffergrößen 1, 37 und 4096.

**Im Spektrogramm gesehen** (Renderings mit `tmbr_render ... engine=c`):
- Vokalwechsel: Der neue Formant kommt verzögert. Bei wenig Dämpfung pendeln
  alter und neuer Formant mehrmals hin und her.
- Hohe TENSION: Die Bewegung breitet sich über die Frequenzachse aus.
- Drums: Die Kick hinterlässt einen tonalen „Klangfarben-Nachhall“. Das
  Vor-Echo liegt bei −60 bis −73 dB unter dem Schlag (mit A: −31 bis −56 dB).
- DRIVE 100 %: deutliche, unruhige Eigenbewegung auch bei gehaltenen Vokalen,
  mit schnellem „Pumpen“ in einzelnen Bändern.

**Bekannte und vermutete Artefakte:**
- **Anschläge mit neuer Klangfarbe werden gedämpft:** Wo die Membran noch
  nicht angekommen ist, senkt der Gain bis zu 36 dB ab. Ein „s“ nach einem
  Vokal kommt dadurch erst verzögert durch. Das ist der Effekt, kann aber
  Konsonanten verschlucken [im Spektrogramm gesehen, Hörwirkung vermutet].
- **Rauschanhebung im Nachklang:** Nach einem Schlag hebt die Membran das
  Rauschen und den Hall in den Bändern des Schlags an (bis +24 dB). Bei
  echtem Material kann das zischen [vermutet].
- **Pegelangleich gegen Nachhall:** Der Pegelangleich (100 ms) gleicht einen
  Teil des Klangfarben-Nachhalls wieder aus. Ob das stört, ist eine offene
  Frage an deine Ohren.
- **Rauigkeit bei leichter, schwingender Membran:** Die Membran wird nur alle
  10,7 ms aktualisiert. Schnelle Schwingungen der Membran können als
  Rauigkeit hörbar werden [vermutet].
- **Wenig Wirkung auf statische Klänge:** ohne TENSION, TILT oder DRIVE ist
  das prinzipbedingt.
