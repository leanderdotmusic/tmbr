# Hör- und Prüfanleitung

Diese Datei wird in jeder Phase neu geschrieben. Die vorherigen Fassungen
findest du in der Git-Historie.

## Phase 2: Erster Klang (v0.2.0)

**Was diese Version tut:** Konzept A, die Formant-Rotation, in ihrer
einfachsten Form. Der Klangumriss (die Formanten) wird auf einem Frequenzring
gedreht, die Tonhöhe bleibt. Stereo ist vorerst Dual-Mono (L und R getrennt
mit gleichen Einstellungen). Linked und Mid-Side kommen in Phase 3.

**Wichtig vorab:** Ich habe nichts davon *gehört*. Ich habe gemessen (siehe
unten) und Spektrogramme angesehen. Ob es gut klingt, entscheidest du.

### Vorbereitung
1. Nach [ABLETON_SETUP.md](ABLETON_SETUP.md) installieren (ZIP aus GitHub
   Releases, `install.sh`).
2. Drei Spuren vorbereiten:
   - **Stimme trocken**, gesprochen oder gesungen, möglichst ohne Hall.
   - **Drumloop** mit klarer Kick, Snare und Hi-Hat.
   - **Etwas Breites**: Synth-Pad, Gitarre oder Field Recording.
3. tmbr auf die Spur legen. Unten in der Fußzeile muss **v0.2.0** stehen.
   Unter EXPLAIN + muss bei 44,1/48 kHz „LATENCY 2048“ (etwa 43 ms) stehen.

### Die Oberfläche in 30 Sekunden
- **Oben** das Preset-Menü und ON (orange Punkt) / BYPASS.
- **Die Grafik:** grau die Hüllkurve des Eingangs (IN), schwarz die des
  Ausgangs (OUT), die helle Fläche ist der Ring. Das orange Dreieck markiert
  die Naht, wo Ringende und Ringanfang zusammenstoßen.
- **Regler:** ROTATE, SPAN, FOLD, DRIFT, DETAIL, LOW und abgesetzt MIX.
  Doppelklick setzt zurück. Bewegt man die Maus darüber, erscheint ein Tooltip.
- **EXPLAIN +** öffnet die Abhörpunkte (LISTEN), den LIMITER und technische
  Infos.

### Test 1: Neutral ist neutral
Preset **Init (neutral)**. Mit BYPASS vergleichen. Es sollte kein Unterschied
hörbar sein. Gemessen ist die Abweichung kleiner als −80 dB, aber hör auf
Knacken beim Umschalten. Es soll weich überblenden.

### Test 2: Die Presets der Reihe nach (zuerst mit Stimme)

| Preset | Worauf hören | Gewollt | Fehler wäre |
|---|---|---|---|
| **Small Turn** | Ehrliche Referenz: so nah an einem klassischen Formant-Shift, wie tmbr kommt. Stimme etwas „kleiner“, Tonhöhe gleich | leicht heller, kleinerer Kopf | Tonhöhe ändert sich, Flattern, Blechklang |
| **Inside Out** | Halbe Drehung: Vokale sollten fremd, aber noch Vokale sein | ungewohnte, „umgestülpte“ Vokale | nur noch Rauschen, starkes Pumpen |
| **Sibilant Bass** | „s“- und „sch“-Laute tauchen als dunkles Rauschen unten auf, Bass wandert nach oben | tiefe Zischlaute, luftige Höhen | Knackser bei Zischlauten, Dröhnen |
| **Two Mouths** | Manche Formanten doppelt, wie zwei Münder gleichzeitig | verdoppelte, verwaschene Vokale | hohl, phasig (Kammfilter) |
| **Slow Drift** | Die Klangfarbe wandert langsam und unregelmäßig | organische Bewegung | Ruckeln, hörbare Stufen |
| **Tight Ring** | Nur die Präsenzregion (300–1200 Hz) wird umgewickelt, Grundton und Luft bleiben | nasale, eng begrenzte Bewegung | Klirren an den Ringrändern |
| **Cymbal Thump** (mit Drums) | Becken-Energie wird zu dumpfem Druck, die Kick bekommt einen Zisch-Anschlag | neue Drum-Farben | Vor-Echo vor dem Schlag, Verschmieren |
| **EXTREME Shattered Ring** | Absichtlich instabil: winziger Ring, volle Faltung, volle Drift | wild, zersplittert, aber pegelstabil | Pegelexplosion, Aussetzer, NaN-Stille |
| **EXTREME Harmonic Spin** | DETAIL 8 ms: Obertöne werden mitgedreht | metallisch, tonal (gewollt!) | (hier ist Metall richtig) |

### Test 3: DETAIL (die wichtigste offene Frage)
Preset **Inside Out**, DETAIL langsam von 0,5 bis 8 ms drehen.
- Unten (0,5–1,5 ms): weich, aber der Originalvokal schimmert durch?
- Mitte (2–4 ms): klare, gedrehte Formanten?
- Oben (über 6 ms): ab wann wird es metallisch? Bei hoher Stimme früher.

**Frage an dich:** Wo liegt für deine Stimmen der beste Wert, und passt der
Standard 2,5 ms?

### Test 4: Bekannte Schwachstellen gezielt anhören
1. **Vor-Echo:** Drums, **Cymbal Thump**, LISTEN = DELTA. Hörst du vor dem
   Schlag ein leises „Vorziehen“? Gemessen liegt es 31–56 dB unter dem
   Schlag.
2. **Naht:** Stimme, ROTATE langsam von 0 bis 1 drehen. Gibt es eine Stelle,
   an der es plötzlich hell klirrt oder kippt? Dann ist es die Naht.
3. **Flattern bei Vibrato:** gesungene Stimme mit Vibrato, ROTATE 0,25. Ist
   ein Flattern oder Blubbern im Bass hörbar?
4. **Hohl, phasig, metallisch** bei normalen Einstellungen (DETAIL ≤ 4)? Das
   wäre ein Fehler, bitte mit Preset und Material melden.

### Test 5: Abhörpunkte (EXPLAIN +, LISTEN)
- **DELTA:** nur, was tmbr verändert.
- **ENV IN / ENV OUT:** die Hüllkurve allein als Rauschen. So hört man, was
  der Ring „sieht“ und was er daraus macht.
- **FINE:** nur die Obertöne, ohne Klangfarbe (klingt flach und summend).
  Was hier noch nach Vokal klingt, wird von der Rotation *nicht* erfasst.
- Umschalten kann knacken. Das ist ein Analysewerkzeug.

### Test 6: Stabilität und Ableton
- Laute Quelle, EXTREME-Preset, LIMITER aus: Wird es gefährlich laut? Der
  Pegel sollte gemessen im Bereich ±12 dB bleiben.
- Automation von ROTATE aufnehmen und abspielen: Klickt es?
- Projekt speichern, schließen, neu öffnen: Sind alle Regler und Schalter
  wieder da?
- Export (Offline-Render) zweimal mit DRIFT: sollte identisch sein.
- Samplerate in Ableton auf 96 kHz stellen: Klingt es gleich wie bei 48 kHz?

### Fragen für dein Feedback
1. Stimmt die Richtung? Klingt es *nicht* wie ein normaler
   Formant-Shifter, Vocoder oder Frequency Shifter?
2. Welche Presets und Einstellungen sind musikalisch nützlich, welche
   nutzlos?
3. Wo hörst du ungewollt Metall, Phasing, Hohlheit, Vor-Echo oder Flattern?
   (Preset, Material, Stelle)
4. DETAIL: Welcher Standardwert?
5. Die 43 ms Latenz: In Ableton ausgeglichen. Stört sie beim Live-Spielen?
6. UI: Ist die Grafik verständlich? Fehlt etwas, ist etwas zu viel?
7. Welche Stereo-Variante wünschst du dir für Phase 3 als Standard: Linked
   (beide Kanäle gleiche Hüllkurve), Dual-Mono oder Mid-Side?

### Gemessen vs. vermutet
- **Gemessen** (Tests, Linux): Neutralität < −80 dB, Tonhöhe ±2 %,
  Formant-Verschiebung wie berechnet, Stille bleibt Stille, keine NaN,
  Pegel bleibt begrenzt, Determinismus, Latenz exakt, CPU etwa 1,5 % pro Kanal
  bei 48 kHz (Container, nicht dein Mac). pluginval Strenge 10 auf macOS
  (siehe [VALIDATION.md](VALIDATION.md)).
- **Vermutet / nicht gehört:** alles zum Klangcharakter, ob die Naht
  hörbar ist, ob das Restflattern stört.
