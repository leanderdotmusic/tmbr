# Parameter

Stand: v0.3.0. Es gibt zwei Plugins: **tmbr** (Konzept A, Formant-Rotation)
und **tmbr C** (Konzept C, Formant-Membran, [eigener Abschnitt unten](#tmbr-c-konzept-c-formant-membran)).
Schalter, Abhörpunkte und Bedienung sind bei beiden gleich.

# tmbr (Konzept A)

Die Bereiche stehen im Core in
`core/include/tmbr/Parameters.h`. Das Plugin mappt sie nur auf
Host-Parameter (IDs in Klammern). Diese IDs nie umbenennen, sonst passen
gespeicherte Ableton-Sets und Automationen nicht mehr.

Alle Regler werden intern geglättet (Ringparameter 50 ms, MIX 20 ms) und sind
in Ableton automatisierbar. Doppelklick setzt auf den Standardwert. Pfeiltasten
ändern um 1 %, mit Shift um 0,1 %.

## Hauptregler

| Regler (ID) | Bereich | Standard | Einheit | Skalierung | Daisy |
|---|---|---|---|---|---|
| ROTATE (`rotate`) | −1 … +1 | 0 | Umdrehungen | linear | Poti 1 |
| SPAN (`span`) | 1 … 8 | 6 | Oktaven | linear | Poti 2 |
| FOLD (`fold`) | 0 … 100 | 0 | % | linear | Poti 3 |
| DRIFT (`drift`) | 0 … 100 | 0 | % | linear | Poti 4 |
| DETAIL (`detail`) | 0,5 … 8 | 2,5 | ms | linear | Poti 5 |
| LOW (`low`) | 40 … 1000 | 100 | Hz | logarithmisch | Poti 6 |
| MIX (`mix`) | 0 … 100 | 100 | % | linear | Poti 7 |

### ROTATE
Dreht die Hüllkurve (die Formanten) auf dem Ring. 0 heißt neutral. ±1 ist
eine ganze Umdrehung und damit wieder neutral. 0,5 ist „von innen nach außen“.
Wie viele Oktaven eine Drehung bedeutet, hängt von SPAN ab: ROTATE × SPAN.
Bei SPAN 6 verschiebt ROTATE 0,1 also um 0,6 Oktaven. Positive Werte schieben
die Formanten nach oben (heller, kleiner), negative nach unten.
**Klang:** Kleine Werte ähneln einem Formant-Shift. Große Werte wickeln
Zischlaute in den Bass und Bassresonanzen in die Höhen.

### SPAN
Umfang des Rings in Oktaven, nach oben ab LOW. Bei LOW 100 Hz und SPAN 6
reicht er bis 6,4 kHz. Alles außerhalb bleibt unverändert.
**Klang:** Großer Ring heißt weite, „große“ Bewegungen. Kleiner Ring heißt,
eng begrenzte Region, die sich schnell und chaotisch umwickelt.

### FOLD
Verbiegt die Ringachse. Bis etwa 33 % wird sie nur gestaucht und gedehnt.
Darüber faltet sie sich zurück, dann erscheinen manche Formanten doppelt und
andere verschwinden.
**Klang:** „Zwei Münder“, verwaschene oder verdoppelte Vokale.

### DRIFT
Lässt ROTATE chaotisch und langsam wandern (Lorenz-Attraktor). Mehr DRIFT
heißt weiter (bis ±0,35 Umdrehungen) und schneller. Nach einem Reset und beim
Offline-Export ist der Verlauf immer derselbe.
**Klang:** Eine lebendige, nie ganz wiederholte Bewegung der Klangfarbe.

### DETAIL
Wie fein die Hüllkurve ist (Lifter-Länge). Sie erfasst Strukturen ab etwa
1/DETAIL Breite: 2,5 ms ergibt etwa 400 Hz.
- klein (0,5–1,5 ms): Nur die grobe Helligkeit wird gedreht. Sanft, aber ein
  „Geist“ der Originalformanten bleibt.
- mittel (2–4 ms): Einzelne Formanten drehen sauber.
- groß (über der Periodendauer der Stimme, z. B. > 7 ms bei 140 Hz):
  Obertöne werden mitgedreht. Das klingt metallisch und tonal. Als Extrem ist
  das erlaubt, im Normalbetrieb ist es ein Fehlerbild.

### LOW
Unterkante des Rings. Logarithmischer Regler (gleicher Drehweg pro Oktave).
**Klang:** LOW hoch (z. B. 300 Hz) lässt den Grundton und den Körper
unangetastet, nur die Präsenz- und Zischregion rotiert.

### MIX
Trocken/nass. Der trockene Weg ist um die Latenz verzögert, darum gibt es
keinen Kammfilter. 0 % ist bitgenau das (verzögerte) Original.

## Schalter

| Schalter (ID) | Werte | Standard | Daisy |
|---|---|---|---|
| ON/BYPASS (`bypass`) | an/aus | an (nicht umgangen) | Taster 1 |
| LIMITER (`limiter`) | an/aus | an | Taster 2 (lang drücken) [Vorschlag] |
| LISTEN (`tap`) | OUT, WET, DELTA, ENV IN, ENV OUT, FINE | OUT | entfällt |

- **Bypass** ist der Host-Bypass. Die Latenz (seit v0.3.0 etwa 53 ms) bleibt gleich, und das
  Umschalten blendet über 20 ms über, damit es nicht klickt.
- **LIMITER**: weicher Sicherheitsbegrenzer ab etwa −2 dBFS, nie über 0 dBFS.
  Der Punkt daneben leuchtet orange, wenn er eingreift.
- **LISTEN** (im Explain-Bereich): Abhörpunkte zur Analyse, siehe
  [DSP_NOTES.md](DSP_NOTES.md#abhörpunkte-explain-taps). Nicht automatisierbar,
  wird aber im Projekt gespeichert. Auf der Daisy fällt er weg.

## Presets

| Preset | ROTATE | SPAN | FOLD | DRIFT | DETAIL | LOW |
|---|---|---|---|---|---|---|
| Init (neutral) | 0 | 6 | 0 | 0 | 2,5 | 100 |
| Small Turn | 0,08 | 6 | 0 | 0 | 2,5 | 100 |
| Inside Out | 0,5 | 6 | 0 | 0 | 2,5 | 100 |
| Sibilant Bass | 0,12 | 7 | 0 | 0 | 2,5 | 60 |
| Two Mouths | 0,05 | 6 | 55 | 0 | 3 | 100 |
| Slow Drift | 0,1 | 6 | 0 | 35 | 2,5 | 100 |
| Tight Ring | 0,3 | 2 | 0 | 0 | 3 | 300 |
| Cymbal Thump | 0,4 | 7 | 0 | 0 | 2 | 50 |
| EXTREME Shattered Ring | 0,37 | 1,5 | 100 | 100 | 6 | 400 |
| EXTREME Harmonic Spin | 0,25 | 5 | 0 | 20 | 8 | 150 |

MIX ist überall 100 %. Was man pro Preset hören soll, steht in
[LISTENING_GUIDE.md](LISTENING_GUIDE.md).

# tmbr C (Konzept C, Formant-Membran)

Die Bereiche stehen in `core/include/tmbr/MembraneParameters.h`. tmbr C ist
ein eigenes Plugin (Codes `Lndr`/`Tmbc`). Die IDs gelten nur für tmbr C und
werden nie umbenannt.

| Regler (ID) | Bereich | Standard | Einheit | Skalierung | Daisy |
|---|---|---|---|---|---|
| MASS (`mass`) | 0 … 100 | 45 | % | linear (intern logarithmisch auf 12 → 0,3 Hz) | Poti 1 |
| TENSION (`tension`) | 0 … 100 | 30 | % | linear (intern quadratisch auf 0 … 60 rad/s) | Poti 2 |
| DAMP (`damp`) | 0 … 100 | 30 | % | linear (intern logarithmisch auf ζ 0,03 … 2) | Poti 3 |
| DRIVE (`drive`) | 0 … 100 | 0 | % | linear | Poti 4 |
| DEPTH (`depth`) | −100 … +200 | +100 | % | linear | Poti 5 |
| TILT (`tilt`) | −1 … +1 | 0 | Oktaven | linear | Poti 6 |
| MIX (`mix`) | 0 … 100 | 100 | % | linear | Poti 7 |

Schalter (ON/BYPASS, LIMITER, LISTEN) wie bei tmbr.

### MASS
Trägheit. Jedes Band der Membran hat eine Eigenfrequenz: bei 0 % 12 Hz (folgt
innerhalb von etwa 80 ms), bei 100 % 0,3 Hz (Sekunden Verzögerung), bei 45 %
etwa 2 Hz. **Klang:** Vokale gleiten verspätet ineinander, aus „a-i“ wird ein
gleitendes „a…e…i“.

### TENSION
Kopplung der Nachbarbänder. Eine Formantbewegung läuft dann als Welle die
Frequenzachse hinauf und hinunter. Hohe Spannung glättet außerdem die Kontur
dauerhaft, also auch bei gleichbleibenden Klängen. **Klang:** wandernde
Formanten, bei hohen Werten eine verwaschene, weichere Klangfarbe.

### DAMP
Reibung. Wenig Dämpfung heißt, die Klangfarbe schießt nach jedem Lautwechsel
über und schwingt nach (Wabern). Viel Dämpfung heißt reines Verschleppen ohne
Überschwingen. **Klang:** von „gummiartig“ bis „zäh“.

### DRIVE
Zwei Dinge zugleich. Erstens wird die Feder bei großen Sprüngen härter, sodass
abrupte Wechsel heftiger reagieren. Zweitens bewegt ein Lorenz-Attraktor die
Ruhelage langsam wellenförmig (bis ±6 dB), damit auch gehaltene Klänge sich
bewegen. **Klang:** ab etwa 50 % deutlich unruhig und lebendig, bei 100 %
pumpend.

### DEPTH
Wie stark die Membran die echte Klangfarbe ersetzt.
- 0 %: neutral, nützlich als Vergleich.
- 100 %: Der Ausgang hat genau die Klangfarbe der Membran.
- über 100 %: Die Abweichung wird übertrieben.
- negativ: „Anti-Gedächtnis“. Die Klangfarbe wird in Gegenrichtung der
  Trägheit verschoben, Änderungen klingen vorweggenommen und betont.
  Extrembereich.

### TILT
Verschiebt die Ruhelage der Membran entlang der Frequenzachse um ±1 Oktave.
Das ist ein Formant-Versatz wie bei einem Formant-Shifter, aber er wird mit
der Trägheit der Membran erreicht. Bei gleichbleibenden Klängen wirkt er
dauerhaft.

### MIX
Wie bei tmbr.

## Presets tmbr C

| Preset | MASS | TENSION | DAMP | DRIVE | DEPTH | TILT |
|---|---|---|---|---|---|---|
| Init | 45 | 30 | 30 | 0 | 100 | 0 |
| Neutral (Depth 0) | 45 | 30 | 30 | 0 | 0 | 0 |
| Heavy Vowels | 75 | 10 | 70 | 0 | 100 | 0 |
| Wobble | 45 | 0 | 0 | 0 | 100 | 0 |
| Formant Waves | 35 | 85 | 15 | 0 | 100 | 0 |
| Timbre Reverb | 60 | 20 | 10 | 0 | 120 | 0 |
| Anticipation | 50 | 20 | 40 | 0 | −100 | 0 |
| Blur | 20 | 100 | 100 | 0 | 100 | 0 |
| Breathing Pad | 55 | 40 | 20 | 60 | 100 | 0 |
| Tilted Up | 30 | 20 | 60 | 0 | 100 | +0,6 |
| EXTREME Rubber | 30 | 100 | 0 | 100 | 200 | 0 |
| EXTREME Seasick | 90 | 60 | 0 | 100 | 200 | −0,5 |

MIX ist überall 100 %. Anders als bei tmbr ist „Init“ nicht neutral, weil
neutral bei C „DEPTH 0“ bedeutet und dann alle anderen Regler nichts tun.
