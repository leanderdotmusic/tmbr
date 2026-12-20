# Hör- und Prüfanleitung

Diese Datei wird in jeder Phase neu geschrieben. Die vorherigen Fassungen
findest du in der Git-Historie.

## v0.3.0: Zweiter Entwurf (Konzept C) und Aussetzer-Fix

**Was diese Version bringt:**
1. **Ein zweites Plugin, tmbr C.** Es setzt Konzept C um, die
   „Formant-Membran“. Der Klangumriss liegt auf einer Art Gummihaut aus 64
   Bändern. Die Haut hat Masse, Spannung und Reibung. Sie folgt dem echten
   Klang verspätet, schießt über, schwingt nach, und Bewegungen laufen als
   Welle über die Frequenzachse. Die Klangfarbe bekommt also ein Gedächtnis.
   Die Tonhöhe bleibt.
2. **tmbr (Konzept A) bleibt**, klanglich unverändert.
3. **Fix für die „furzigen“ Geräusche** bei 88,2/96 kHz mit kleinen Puffern,
   in beiden Plugins.
4. **Die Latenz steigt** von etwa 43 auf etwa 53 ms (Grund unten). Ableton
   gleicht das automatisch aus.

**Wichtig vorab:** Ich habe nichts davon *gehört*. Ich habe gemessen (siehe
unten) und Spektrogramme angesehen. Ob es gut klingt, entscheidest du.

### Vorbereitung
1. ZIP laden und `install.sh` ausführen wie bisher
   ([ABLETON_SETUP.md](ABLETON_SETUP.md)). Das Skript installiert beide
   Plugins.
2. In Ableton liegen jetzt unter *leanderdotmusic* **tmbr** und **tmbr C**.
   Falls tmbr C fehlt: Ableton-Einstellungen → Plug-Ins → „Neu scannen“.
3. Unten in der Fußzeile beider Plugins muss **v0.3.0** stehen. Unter
   EXPLAIN + steht bei 44,1/48 kHz „LATENCY 2560“ und „FFT 2048“, bei
   88,2/96 kHz „LATENCY 5120“ und „FFT 4096“.
4. Dieselben drei Spuren wie zuletzt: Stimme trocken, Drumloop, etwas
   Breites (Pad, Gitarre, Field Recording).

### Test 1: Sind die Aussetzer weg? (zuerst!)
1. Ableton auf **96 kHz**, Puffergröße **32 Samples** stellen.
2. tmbr (A) auf eine Spur mit Stimme legen, abspielen, eine Minute zuhören.
3. Dasselbe mit tmbr C.
4. Wiederholen mit 88,2 kHz und mit 64 Samples.
5. Zum Schluss: vier Spuren gleichzeitig mit tmbr bei 96 kHz/32.

**Gewollt:** sauberer Klang wie bei großen Puffern.
**Fehler wäre:** weiterhin Knattern, Furzen oder Aussetzer. Dann bitte melden:
Samplerate, Puffer, Anzahl Instanzen und die CPU-Anzeige von Ableton (oben
rechts).

Bei sehr kleinen Puffern kann ein M1 Max auch an Ableton selbst scheitern.
Wenn es auch ohne tmbr knackt, liegt es nicht am Plugin.

### Test 2: Die Idee von tmbr C begreifen
Lege tmbr C auf die **trockene Stimme**. Preset **Neutral (Depth 0)**: klingt
wie das Original. Dann **Init**: Die Klangfarbe hinkt hinterher. Sprich
oder sing deutlich wechselnde Vokale („a – i – u – a“). Hör darauf, wie
der neue Vokal verspätet „einrastet“.

Dann die Regler einzeln von Init aus:
- **MASS** hoch: Die Verzögerung wird länger, bis zu Sekunden. Runter: fast
  keine Verzögerung.
- **DAMP** runter: Nach jedem Vokalwechsel schießt die Klangfarbe über und
  wabert nach. Hoch: zäh, kein Wabern.
- **TENSION** hoch: Formantbewegungen laufen als Welle über die Frequenzen,
  und die Kontur wird insgesamt weicher.
- **DRIVE** hoch: Auch ein gehaltener Ton bewegt sich langsam.
- **DEPTH**: 0 = neutral, 100 = volle Membran, 200 = übertrieben,
  negativ = vorweggenommene, überbetonte Wechsel.
- **TILT**: verschiebt den Klangumriss um bis zu eine Oktave nach oben oder
  unten.

### Test 3: Die Presets von tmbr C (zuerst mit Stimme, dann Drums)

| Preset | Worauf hören | Gewollt | Fehler wäre |
|---|---|---|---|
| **Init** | Vokale gleiten verspätet ineinander | weiches „Nachziehen“ der Klangfarbe | Tonhöhe ändert sich, Blechklang |
| **Heavy Vowels** | Sehr träge, gedämpft: die Klangfarbe kommt kaum hinterher | Vokale verschmelzen zu einer Mischfarbe | dumpfes Rauschen, Pumpen |
| **Wobble** | Keine Dämpfung: nach jedem Wechsel ein Nachschwingen | „gummiartiges“ Wabern | Flattern im Takt der FFT, Klirren |
| **Formant Waves** | Hohe Spannung: Bewegungen wandern von tief nach hoch und zurück | Wellen in der Klangfarbe | Kammfilter, hohl, phasig |
| **Timbre Reverb** | Die alte Klangfarbe klingt nach, während schon neu gesprochen wird | „Hall der Klangfarbe“, ohne echten Hall | Echo oder Doppelung in der Zeit |
| **Anticipation** | Negatives DEPTH: Wechsel wirken betont und vorweggenommen | überdeutliche Konsonanten und Vokale | harsch, zischelnd |
| **Blur** | Maximale Spannung und Dämpfung: der Klangumriss wird glattgebügelt | weich, vokal-neutraler | nur dumpf |
| **Breathing Pad** (mit Pad) | DRIVE 60: auch ohne Eingangsänderung atmet die Klangfarbe | langsame, lebendige Bewegung | regelmäßiges Pumpen wie ein LFO |
| **Tilted Up** | Klangumriss um 0,6 Oktaven nach oben | kleinerer, hellerer „Kopf“, Tonhöhe gleich | Tonhöhe steigt |
| **EXTREME Rubber** | Alles auf Anschlag: wild und überzogen | absichtlich übertrieben, aber pegelstabil | Pegelexplosion, Aussetzer, Stille |
| **EXTREME Seasick** | Sehr träge, ungedämpft, nach unten verschoben, mit DRIVE | „seekrank“, schwankend | Pegelexplosion |

**Drums:** Mit **Timbre Reverb** und **Wobble** sollte die Klangfarbe eines
Schlags in den nächsten hineinwirken, z. B. die Hi-Hat einen Hauch Snare-Farbe
behalten. Achte auf ein „Vorziehen“ vor dem Schlag (LISTEN = DELTA).
Gemessen liegt das Vor-Echo 60 bis 73 dB unter dem Schlag.

### Test 4: A gegen C
Zwei Spuren mit derselben Stimme, eine mit tmbr, eine mit tmbr C. Abwechselnd
solo hören.
- A ändert die Klangfarbe **sofort und dauerhaft** (Drehung des Umrisses).
- C ändert sie **über die Zeit** (Trägheit). Bei einem gehaltenen Vokal ohne
  DRIVE und TILT tut C fast nichts, das ist gewollt.

### Test 5: Stabilität und Ableton (beide Plugins)
- Laute Quelle, EXTREME-Preset, LIMITER aus: Der Pegel sollte gemessen im
  Bereich −24 bis +12 dB bleiben.
- Automation eines Reglers aufnehmen und abspielen: Klickt es?
- Projekt speichern, schließen, neu öffnen: Sind alle Regler wieder da? Alte
  Sets mit tmbr v0.2.0 sollen unverändert laden.
- Export zweimal mit DRIVE (C) bzw. DRIFT (A): sollte identisch sein.
- Gleiche Einstellungen bei 48 und 96 kHz: Klingt es gleich?

### Fragen für dein Feedback
1. **Aussetzer:** Sind sie bei 88,2/96 kHz und 32/64 Samples weg?
2. **Konzept C:** Hörst du die Idee „Klangfarbe mit Gedächtnis“? Ist sie
   musikalisch nützlich, oder zu subtil bzw. zu verwaschen?
3. **A, C oder beides?** Welche Richtung soll weitergehen? Eine Kombination
   ist auch möglich (z. B. die Drehung von A mit der Trägheit von C).
4. **Pegelangleich gegen „Timbre Reverb“:** Wirkt das Nachklingen der
   Klangfarbe stellenweise wie ein Pumpen der Lautstärke?
5. **DEPTH-Standard:** Soll Init bei 100 % bleiben, oder lieber 50 %?
6. **Konsonanten:** Werden bei hohem MASS Konsonanten „verschluckt“ oder
   verwaschen (s, t, k)?
7. **Latenz 53 ms:** Stört sie beim Live-Spielen? Ein Low-Latency-Modus wäre
   möglich (kleineres Fenster, dafür gröbere Bässe).
8. Wo hörst du ungewollt Metall, Phasing, Hohlheit, Vor-Echo oder Flattern?
   (Plugin, Preset, Material, Stelle)

### Gemessen vs. vermutet
- **Gemessen** (Tests, Linux-Container, nicht dein Mac):
  - Aussetzer-Ursache: Bei v0.2.0 brauchte der langsamste Callback bei
    96 kHz/32 Samples 208 % der verfügbaren Zeit (p99,9). Bei v0.3.0 sind es
    35 %. Bei 16 Samples: 403 % vorher, 47 % jetzt.
  - Ein Callback trägt höchstens zwei Arbeitsscheiben, bei jeder Samplerate.
  - Ausgang bitgleich bei Puffergröße 1, 37 und 4096.
  - tmbr C: DEPTH 0 neutral (< −80 dB), Tonhöhe ±2 %, TILT +1 Oktave
    verschiebt den Umriss um Faktor 2 (±10 %), Stille bleibt Stille, keine
    NaN, Pegel bleibt begrenzt. Gedächtnis-Test (Vokalwechsel): schwere
    Membran 30 dB Abweichung vom Eingang, leichte 2,4 dB.
  - CPU pro Kanal etwa 1,3 % (C) bzw. 1,5 % (A) bei 48 kHz.
  - pluginval Strenge 10 auf Linux für beide Plugins bestanden. Ergebnisse
    der macOS-CI: [VALIDATION.md](VALIDATION.md).
- **Vermutet / nicht gehört:** alles zum Klangcharakter, ob die Aussetzer
  auf deinem Mac wirklich weg sind, ob die Presets musikalisch sinnvoll sind.
