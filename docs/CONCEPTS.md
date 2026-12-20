# tmbr – Phase 0: Konzepte

Stand: Phase 0. Hier steht noch kein Code. Alle CPU- und Speicherzahlen in
diesem Dokument sind **Schätzungen**, nicht gemessen. Gemessen wird ab Phase 2
(Desktop-Benchmark) und in Phase 4 (auf der Daisy).

---

## Gemeinsames Fundament aller drei Konzepte

Alle drei Konzepte arbeiten im **STFT-Bereich** (Kurzzeit-Fourier-Transformation):
Das Signal wird in überlappende, gefensterte Stücke zerlegt. Jedes Stück wird
in ein Spektrum umgerechnet, dort bearbeitet und wieder zusammengesetzt
(Overlap-Add).

```mermaid
flowchart LR
  IN[Eingang mono] --> RB[Ringpuffer] --> WIN[Fenster + FFT]
  WIN --> SPLIT{Spektrum X k}
  SPLIT --> ENV[Hüllkurve E k<br/>Cepstrum]
  SPLIT --> FINE[Feinstruktur<br/>X k / E k]
  ENV --> FX[Konzept-spezifische<br/>Bearbeitung]
  FX --> GAIN[Gain G k = E' k / E k<br/>begrenzt]
  FINE -.Phase bleibt unberührt.-> APPLY
  SPLIT --> APPLY[Y k = X k · G k]
  GAIN --> APPLY --> IFFT[IFFT + Overlap-Add] --> LIM[Safety-Limiter] --> OUT[Ausgang]
```

**Hüllkurve und Feinstruktur.** Ein Stimmspektrum lässt sich grob in zwei Teile
zerlegen:
- die **Hüllkurve** E(k): der weiche „Gebirgszug“ über dem Spektrum, also die
  Formanten, die den Vokal und die Klangfarbe ausmachen;
- die **Feinstruktur**: die einzelnen Obertonspitzen, die die Tonhöhe ausmachen.

**Hüllkurve schätzen (Cepstrum-Glättung).** Formel:

```
c   = IFFT( log|X(k)| )            "Cepstrum"
c_L = c · Lifter (nur die ersten L Werte behalten, weich ausblenden)
E   = exp( FFT(c_L) )
```

Anschaulich: Man nimmt das logarithmierte Spektrum und behandelt es selbst wie
ein Signal. Die schnellen Zacken darin sind die Obertöne, die langsamen Wellen
die Formanten. Ein Tiefpass auf dieser Kurve (der „Lifter“) lässt nur die
langsamen Wellen übrig, und das ist die Hüllkurve. L legt fest, wie fein die
Hüllkurve wird: L ≈ 1,0–1,5 ms × Samplerate, also etwa 50–70 bei 48 kHz. Das
skaliert mit der Samplerate, sodass das Verhalten bei 44,1 und 96 kHz gleich
bleibt.

**Warum nur Gain und keine neue Phase.** Alle drei Konzepte ändern im Kern nur
die **Beträge** des Spektrums, und zwar mit einem Gain G(k) = E'(k)/E(k). Die
Phasen des Originals bleiben unangetastet. Das ist die wichtigste
Schutzmaßnahme gegen ungewolltes Phasing, Hohlklang und Metallik. Diese
Probleme entstehen bei Phase-Vocodern vor allem dann, wenn man Phasen neu
erfindet. Die Tonhöhe bleibt dabei automatisch erhalten, weil die Obertöne an
ihrem Platz bleiben. Konzept B weicht davon teilweise ab, siehe dort.

**Gain-Begrenzung.** Der Gain wird auf etwa −36 … +24 dB begrenzt. Sonst würde
ein tiefes Tal in E(k) (fast Stille) durch eine Division riesig verstärkt.
Das ist der Haupt-Schutz gegen Pegelexplosionen bei Rauschen und Stille.

**Rahmengröße (Vorschlag).** FFT N = 2048 bei 48 kHz (≈ 43 ms), Hop = N/4 =
512. Daraus folgt eine Latenz von etwa N Samples, also ≈ 43 ms, die per PDC an
Ableton gemeldet wird. Alternative: N = 1024 halbiert die Latenz, die Hüllkurve
wird bei tiefen Stimmen aber ungenauer. Das entscheide ich in Phase 2 nach
Messung und dokumentiere es.

**Grundlast dieses Fundaments (Schätzung, Daisy, mono, 48 kHz):**
- pro Hop 4 reelle FFTs der Größe 2048: Analyse, Cepstrum hin und zurück,
  Synthese. Das Cepstrum lässt sich auch mit kleinerem N rechnen.
- 48000 / 512 ≈ 94 Hops/s, also ≈ 375 FFTs/s.
- CMSIS `arm_rfft_fast_f32` für 2048 Punkte: Ich schätze grob 50–120 k Zyklen
  pro FFT. Das ist **nicht verifiziert** und hängt von Cache und
  Speicherort ab. Ergibt ≈ 20–45 M Zyklen/s, also ≈ **4–10 % von 480 MHz**.
- Dazu log/exp pro Bin (1025 Bins), mit schnellen Näherungen, ≈ 1–3 %.
- Speicher: etwa 10 Puffer à 2048 floats ≈ 80 KB. Das passt in das schnelle
  SRAM, SDRAM ist nicht nötig.

---

## Konzept A – Formant-Rotation („Shepard-Hüllkurve“)

### Grundidee
Die Hüllkurve wird auf einer logarithmischen Frequenzachse verschoben, deren
Enden zu einem Kreis verbunden sind. Was oben über die Kreisgrenze hinausläuft,
taucht unten wieder auf. Aus Formant-Verschiebung wird so eine endlose
Rotation, und mit einer zusätzlichen Faltung kann die Achse auch gespiegelt
oder verdoppelt werden.

### Signalfluss
```mermaid
flowchart LR
  X[Spektrum X] --> E[Hüllkurve E f]
  E --> LOG[auf log-Achse u = log2 f/fmin<br/>abbilden]
  LOG --> WARP[Warp: u' = W u, mod Spanne<br/>Rotation + Faltung]
  DRIFT[Drift: langsamer Lorenz-<br/>oder Zufallsverlauf] --> WARP
  WARP --> SEAM[Naht-Überblendung]
  SEAM --> G[G = E' / E, begrenzt]
  X --> M[X · G] --> Y[Ausgang]
  G --> M
```

### Zentrale Formeln, anschaulich
```
u   = log2(f / f_min) / S          Position auf dem Kreis (0..1), S = Spanne in Oktaven
u'  = frac( u − R + F·sin(2πu) )   R = Rotation, F = Faltung
E'(f) = E( f_min · 2^(S·u') )      Hüllkurve an der verschobenen Stelle ablesen
```
Anschaulich: Stell dir die Hüllkurve auf einen Papierstreifen gemalt vor, von
z. B. 150 Hz bis 9,6 kHz (6 Oktaven). Der Streifen wird zu einem Ring geklebt.
**Rotation** dreht den Ring: Die Formanten wandern nach oben, und der oberste
Bereich (Zischlaute, „Luft“) erscheint ganz unten. **Faltung** knittert den
Streifen wellenförmig, sodass manche Bereiche doppelt und andere gar nicht
vorkommen. An der Klebestelle (der „Naht“) wird weich überblendet, damit keine
harte Kante im Spektrum entsteht. Das ist dasselbe Prinzip wie beim
Shepard-Ton, nur angewendet auf die Klangfarbe statt auf die Tonhöhe.

### Erwarteter Klang und Artefakte
- **Stimme, kleine Rotation:** klingt wie ein normaler Formantshifter (größer
  oder kleiner wirkender Sprecher). Das ist ehrlich gesagt die Schwäche dieses
  Konzepts im Bereich kleiner Werte.
- **Stimme, große Rotation:** Die Stimme wird „von innen nach außen gestülpt“.
  Die S-Laute wandern als dunkles Rumpeln in den Bass, und die Vokalformanten
  sitzen dort, wo sonst die Brillanz ist. Bei einer Rotation um eine volle
  Spanne ist die Klangfarbe wieder normal, das System ist also periodisch.
- **Faltung:** Formanten verdoppeln sich, und es klingt nach zwei Mündern, die
  gleichzeitig denselben Ton formen.
- **Drums:** Becken werden zu tiefen, dumpfen Schlägen, und die Kick bekommt
  ein Zisch-Attack. Das ist sehr deutlich und vermutlich reizvoll.
- **Rauschen/Fieldrecordings:** Das Ergebnis ist im Wesentlichen ein
  bewegtes Filter, also eher harmlos.
- **Mögliche ungewollte Artefakte:** Die Naht kann als schmales „Loch“ oder als
  Buckel hörbar sein. Bei schneller Drift entstehen Flanger-ähnliche Bewegungen.
- **Tonhöhe:** bleibt erhalten, weil nur der Gain geändert wird.

### Last (Schätzung)
Fundament plus pro Hop 1025 Interpolationen. Insgesamt etwa **5–12 % CPU auf
der Daisy** und ≈ 90 KB Speicher. Das ist das günstigste der drei Konzepte.

### Risiken / was ist neu
- Risiko: Bei kleinen Werten unterscheidet es sich zu wenig vom Standard, und
  du hast ausdrücklich gesagt, dass es nicht danach klingen soll.
- Vorbilder: Formant-Warping (Frequenzachsen-Verzerrung) ist Standard in
  Sprachsynthese und Vocodern. Shepard/Risset sind das Vorbild für die
  Zirkularität. Ein Plugin, das die Hüllkurve zyklisch auf log-Achse rotiert,
  kenne ich nicht. Ausschließen kann ich es nicht, weil ich den Markt nicht
  vollständig prüfen kann.

### Parameter (6)
ROTATE (−1…+1 Umdrehung) · SPAN (Oktaven des Rings, 2–8) · FOLD (0…1) ·
DRIFT (Geschwindigkeit der Eigenbewegung) · DETAIL (Lifter, wie fein die
Hüllkurve ist) · LOW (unterste Frequenz des Rings)

---

## Konzept B – Spektrale Gravitation

### Grundidee
In jedem Frame werden die Obertonspitzen (Partiale) erkannt. Die Energie
dazwischen, also Rauschen, Atem und Rauigkeit, wird wie durch Schwerkraft zu
diesen Spitzen hingezogen oder von ihnen weggedrückt. Hinziehen macht den Klang
kristallin und tonal, Wegdrücken legt einen Nebel- oder Halo um die Töne und
höhlt sie aus.

### Signalfluss
```mermaid
flowchart LR
  X[Spektrum X] --> PK[Peak-Erkennung<br/>lokale Maxima über Schwelle]
  PK --> TR[Peaks über Zeit glätten]
  TR --> FIELD[Kraftfeld d k<br/>Verschiebung je Bin]
  X --> MOVE[Energie von k nach k+d k<br/>verschieben, Masse erhalten]
  FIELD --> MOVE
  MOVE --> PH[Phase: Zielbin oder<br/>Phase-Vocoder-Fortschreibung]
  PH --> NORM[Energie-Normierung]
  NORM --> Y[IFFT / Ausgang]
```

### Zentrale Formeln, anschaulich
```
d(k) = P · Σ_p  w(|k − k_p|) · sign(k_p − k) · |k − k_p|
w(r) = exp(−r² / (2·R²))                 Reichweite R
|Y(k + d(k))| += |X(k)|                  verschieben (auf zwei Nachbarbins verteilt)
```
Anschaulich: Jeder erkannte Oberton ist ein kleiner Magnet. Jedes Bin in seiner
Nähe wird um eine Strecke d(k) zu ihm hin (P > 0) oder von ihm weg (P < 0)
gerückt. Die Wirkung fällt mit der Entfernung ab, und die Reichweite R legt
fest, wie groß das Magnetfeld ist. Die Energie wird dabei verschoben, nicht neu
erzeugt („Massenerhaltung“), damit der Pegel stabil bleibt.

### Erwarteter Klang und Artefakte
- **Stimme, Anziehung:** Der Atem verschwindet, die Stimme wird glasig und
  „zu sauber“. Bei Vollausschlag klingt sie roboterartig wie eine
  Sinus-Resynthese. Das ist **genau die Metallik, die du nicht willst**, und sie
  lässt sich bei dieser Richtung nur begrenzt vermeiden.
- **Stimme, Abstoßung:** Die Obertöne werden ausgedünnt, die Energie liegt
  zwischen ihnen. Das klingt verhaucht und unscharf, und es kann hohl oder
  phasig wirken, weil die verschobene Energie keine passende Phase hat.
- **Drums:** Die Peak-Erkennung findet im Rauschen zufällige Spitzen. Die Folge
  ist Zwitschern und „musical noise“, also Glitzer-Artefakte. Das kann als
  Effekt spannend sein, ist aber schwer kontrollierbar.
- **Synths/Gitarre:** Hier funktioniert es am besten, weil die Partiale klar
  sind.
- **Tonhöhe:** bleibt weitgehend erhalten, weil die Partiale an ihrem Platz
  bleiben. Bei Abstoßung entstehen aber unharmonische Nebentöne.

### Last (Schätzung)
Fundament (das Cepstrum ist optional) plus Peak-Erkennung, Verschiebung und
Phasenbehandlung. Etwa **12–25 % CPU auf der Daisy** und ≈ 120 KB Speicher.

### Risiken / was ist neu
- Höchstes Risiko für ungewollte Metallik und Phasigkeit, weil hier im
  Gegensatz zu A und C neue Phasen entstehen.
- Vorbilder: spektrales Schärfen/„Peak Sharpening“, Spectral Reassignment
  (Auger & Flandrin 1995), Sinus-plus-Rauschen-Modelle (Serra 1989). Die
  bipolare, kontinuierliche „Gravitation“ mit Reichweite ist als Bedienkonzept
  ungewöhnlich, technisch aber eng mit diesen Vorbildern verwandt.

### Parameter (6)
PULL (−1 Abstoßung … +1 Anziehung) · REACH (Reichweite in Halbtönen) ·
THRESH (was zählt als Partial) · GLIDE (Trägheit der Peaks) · NOISE
(Rauschanteil schützen/freigeben) · FOCUS (Frequenzbereich)

---

## Konzept C – Formant-Medium („die Hüllkurve als schwingende Membran“)

### Grundidee
Die Hüllkurve wird nicht direkt übernommen, sondern treibt ein kleines
physikalisches Modell an. Jedes Frequenzband ist eine Masse an einer Feder, die
zur echten Hüllkurve hinzieht, und benachbarte Bänder sind mit Gummibändern
verbunden. Die ausgegebene Klangfarbe ist der Zustand dieser „Membran“: Sie
folgt der Stimme mit Trägheit, schießt über, schwingt nach und schickt Wellen
die Frequenzachse entlang. Das Spektrum „erinnert“ sich also, aber auf eine
körperliche, nicht nur verwischte Art.

### Signalfluss
```mermaid
flowchart LR
  X[Spektrum X] --> E[Hüllkurve in dB<br/>auf B Bänder, z. B. 64, log-verteilt]
  E -->|Zielposition x_i| LAT[Feder-Masse-Gitter<br/>e_i, v_i je Band]
  LAT -->|Zustand e_i| DIFF[Abweichung e_i − x_i<br/>× DEPTH]
  CH[optional: Lorenz-Attraktor<br/>moduliert Federhärte] -.-> LAT
  DIFF --> UP[auf 1025 Bins interpolieren]
  UP --> G[G = 10^Abweichung/20, begrenzt]
  X --> M[X · G] --> Y[IFFT / Ausgang]
  G --> M
```

### Zentrale Formeln, anschaulich
Pro Hop (≈ 94-mal pro Sekunde), für jedes Band i, mit x_i als aktueller
Hüllkurve in dB:
```
a_i  = K·(x_i − e_i)                      Feder zur echten Hüllkurve
     + T·(e_{i−1} − 2·e_i + e_{i+1})      Gummibänder zu den Nachbarn
     − D·v_i                              Dämpfung (Reibung)
     + N·(x_i − e_i)³                     nichtlineare Feder (DRIVE)
v_i ← v_i + Δt·a_i / M                    Geschwindigkeit
e_i ← e_i + Δt·v_i                        Position
Gain_i (dB) = DEPTH · (e_i − x_i)
```
Anschaulich:
- **M (Masse/Trägheit):** Eine schwere Membran folgt den Vokalwechseln langsam.
  Aus „a-i“ wird ein gleitendes, verspätetes „a…ä…e…i“.
- **K (Feder):** wie fest die Membran an die echte Stimme gebunden ist.
- **T (Spannung):** Bei hoher Spannung läuft eine Formantbewegung als Welle zu
  den Nachbarbändern weiter. Ein Formantsprung bei 800 Hz „klingt“ dann
  sichtbar und hörbar nach oben und unten aus.
- **D (Dämpfung):** wenig Dämpfung heißt Nachschwingen und Überschießen, also
  formantisches „Wabern“ nach jedem Laut. Viel Dämpfung heißt reines
  Verschleppen.
- **N (Drive):** Die Feder wird bei großen Sprüngen überproportional hart.
  Laute, abrupte Wechsel lösen heftigere, chaotische Reaktionen aus als leise.
  Das Verhalten hängt also vom Material ab.
- **DEPTH:** 1 heißt, die Membran ersetzt die Hüllkurve. Werte über 1
  übertreiben die Abweichung. Negative Werte heißen „Anti-Gedächtnis“: Die
  Klangfarbe eilt scheinbar voraus und betont Änderungen. Das ist ein
  Extrembereich.

Stabilität: Das Gitter wird mit semi-implizitem Euler gerechnet. Die Parameter
werden intern so begrenzt, dass das Gitter numerisch nie explodiert
(Bedingung grob Δt²·(K+4T)/M < 4). Zusätzlich wird der Zustand geklemmt und auf
NaN geprüft.

### Erwarteter Klang und Artefakte
- **Stimme:** Die Tonhöhe und die Konsonanten-Transienten bleiben erhalten,
  weil die Phase unangetastet bleibt. Die Vokalfarbe „hängt nach“, schwingt und
  wabert, und Vokale werden wie in zähem Material geformt. Bei hoher Spannung
  wandern Formanten nach einem Lautwechsel wellenartig. Diesen Effekt kenne ich
  von keinem Standardgerät.
- **Drums:** Ein Schlag stößt die Membran an, und sie schwingt nach. Der Snare
  folgt so eine Art klangfarblicher Nachhall, also ein Filterecho der
  Klangfarbe des Schlags, das ins nächste Ereignis hineinragt. Die Kick färbt
  die nächste Hi-Hat. Das ist vermutlich der interessanteste ungeplante
  Nebeneffekt.
- **Synths/Pads:** Bei statischen Klängen passiert wenig, die Membran ruht.
  Bei Filterfahrten oder Akkordwechseln reagiert sie deutlich. Ehrlich gesagt
  reagiert dieses Konzept nur auf Veränderung.
- **Fieldrecordings:** Eine unruhige Hüllkurve regt die Membran ständig an, und
  es entsteht ein organisches, atmendes Filtern.
- **Mögliche ungewollte Artefakte:** Bei extremem Gain können Bins mit wenig
  Energie verstärkt werden, was zu Rauschanhebung führt. Das fängt die
  Gain-Begrenzung ab. Bei sehr schneller Membran (wenig Masse, hohe Spannung)
  wird ein „Flattern“ mit Hop-Rate (≈ 94 Hz) als Rauigkeit hörbar. Ob das
  stört oder reizt, kann man nur durch Hören entscheiden.
- **Tonhöhe:** bleibt erhalten, weil nur der Gain geändert wird. Das lässt
  sich per Test prüfen.

### Last (Schätzung)
Fundament plus Gitter mit 64 Bändern × ~20 Operationen pro Hop. Das ist
vernachlässigbar, < 0,1 %. Interpolation auf 1025 Bins ≈ 0,5 %. Insgesamt etwa
**5–12 % CPU auf der Daisy** und ≈ 90 KB Speicher.

### Risiken / was ist neu
- Risiko: Bei statischem Material passiert wenig. Die Antwort darauf ist ein
  optionaler Selbstantrieb über DRIVE oder einen Lorenz-Attraktor. Ein zweites
  Risiko: Die Parameter sind physikalisch und anfangs weniger intuitiv als
  „Formant ± Halbtöne“. Darum gibt es die Visualisierung, die die Membran live
  zeigt.
- Vorbilder: Spectral Freeze/Blur und Hüllkurven-Glättung (das ist Verschleppen
  erster Ordnung, also nur Tiefpass) sowie Massen-Feder-Modelle aus der
  Physical-Modeling-Synthese (Cordis-Anima, Cadoz et al.). Neu ist nach meinem
  Wissen die Kombination: ein Gitter zweiter Ordnung, das auf der
  **Frequenzachse der Hüllkurve** liegt und Überschwingen und Wellenausbreitung
  erzeugt. Einen konkreten Vorgänger kenne ich nicht, ausschließen kann ich ihn
  nicht.

### Parameter (6)
| Regler | Wirkung | mögliches Daisy-Poti |
|---|---|---|
| MASS | Trägheit, wie langsam die Klangfarbe folgt | Poti 1 |
| TENSION | Kopplung der Nachbarbänder, Wellen auf der Frequenzachse | Poti 2 |
| DAMP | Nachschwingen ↔ reines Verschleppen | Poti 3 |
| DRIVE | Nichtlinearität und optionaler chaotischer Selbstantrieb | Poti 4 |
| DEPTH | −1…+2: Anti-Gedächtnis … Übertreibung | Poti 5 |
| TILT | verschiebt die Ruhelage der Membran auf log-Achse (kleine Anleihe aus A) | Poti 6 |
| + MIX, BYPASS | | Poti/Taster |

---

## Vergleich

| | A Rotation | B Gravitation | C Formant-Medium |
|---|---|---|---|
| Abstand zum Standard-Formantshifter | mittel (bei kleinen Werten gering) | groß | groß |
| Risiko ungewollter Metallik/Phasing | gering | **hoch** | gering |
| Tonhöhe bleibt erhalten | ja (prinzipbedingt) | weitgehend | ja (prinzipbedingt) |
| Reaktion auf statische Klänge | stark | stark | schwach (ohne DRIVE) |
| Reiz bei Drums/Fremdmaterial | hoch | hoch, schwer kontrollierbar | hoch (Klangfarben-Nachhall) |
| Daisy-CPU (Schätzung) | 5–12 % | 12–25 % | 5–12 % |
| Implementierungsrisiko | gering | hoch | mittel |

## Empfehlung: Konzept C, mit TILT aus A

1. **Es erfüllt deine Ausschlusskriterien am sichersten.** Weil nur Beträge
   geändert werden und die Phase erhalten bleibt, ist das Risiko von
   ungewollter Metallik und Phasing gering, und die Tonhöhe bleibt
   prinzipbedingt stehen.
2. **Es klingt nicht wie ein bekanntes Gerät.** Ein Formantshifter verschiebt
   statisch, C dagegen ist ein Zeitverhalten der Klangfarbe. Das ist eine
   andere Kategorie und kein Shifter-Klon.
3. **Fremdmaterial ist ein Gewinn.** Drums erzeugen einen
   Klangfarben-Nachhall, und Fieldrecordings atmen. Die Artefakte sind
   musikalisch, weil sie aus einem physikalischen Verhalten kommen und nicht
   aus numerischem Versagen.
4. **Es ist günstig für die Daisy.** Die Last liegt geschätzt klar unter dem
   50-%-Budget, und der Speicher passt ins schnelle SRAM.
5. **Seine Schwäche lässt sich ausgleichen:** Statische Klänge bewegt DRIVE,
   und TILT liefert mit einer einfachen Hüllkurvenverschiebung den
   „Formant“-Hebel, den man von einem Timbre Shifter erwartet. Die Infrastruktur
   aus Hüllkurve und Warp ist dieselbe wie bei A. Eine Formant-Rotation ließe
   sich deshalb später als Modus nachrüsten, ohne den Kern umzubauen.

Konzept B würde ich nur als späteres Experiment angehen. Sein Reiz liegt genau
dort, wo deine Ausschlusskriterien liegen.
