# Hör- und Prüfanleitung

Diese Datei wird in jeder Phase neu geschrieben. Die vorherigen Fassungen
findest du in der Git-Historie.

## Phase 1: Skeleton (v0.1.0)

**Was diese Version tut:** nichts Hörbares. tmbr reicht das Signal unverändert
durch. Geprüft wird hier, ob die Kette Download → Installation → Ableton →
Laden funktioniert, bevor irgendeine Klangbearbeitung dazukommt.

### Test 1: Laden
1. Nach [ABLETON_SETUP.md](ABLETON_SETUP.md) installieren.
2. Ein Beispiel-Audio (z. B. Stimme) auf eine Audiospur legen und tmbr als
   **VST3** darauf ziehen. Danach dasselbe noch einmal als **AU**.
3. Prüfen: Öffnet sich das Fenster? Stehen unten Version, Commit, Format,
   Samplerate und Blockgröße?

### Test 2: Null-Test (ist es wirklich neutral?)
So lässt sich ohne Messtechnik prüfen, ob tmbr bitgenau durchreicht:
1. Die Spur duplizieren (`⌘ D`). Auf dem **Original** tmbr laden, auf dem
   **Duplikat** nichts.
2. Auf dem Duplikat einen **Utility** einfügen und dort **Phz-L** und **Phz-R**
   aktivieren (Phasenumkehr).
3. Beide Spuren abspielen.
4. **Erwartet:** völlige Stille, und der Master-Meter bleibt unten. Die beiden
   Spuren löschen sich gegenseitig aus, weil sie identisch sind.
5. Jedes hörbare Restsignal wäre ein **Fehler**. Mögliche Ursachen wären eine
   gemeldete Latenz, die nicht stimmt, oder ein Pegelfehler.

### Test 3: Robustheit
- Samplerate in Ableton wechseln (*Einstellungen → Audio*, z. B. 44,1 → 96 kHz).
  Die Anzeige unten im Plugin sollte folgen, und es sollten keine Knackser
  entstehen.
- Puffergröße wechseln (z. B. 128 → 1024): gleiches Ergebnis erwartet.
- Spur einfrieren (*Freeze*) und Export (*Audio/Video exportieren*): Das
  Ergebnis muss identisch mit dem Original sein. Prüfen kannst du das per
  Null-Test mit der exportierten Datei.
- Set speichern, Live schließen, Set wieder öffnen: tmbr muss wieder geladen
  sein.

### Was du hier nicht beurteilen musst
Klang gibt es noch keinen. Das UI ist absichtlich nur ein Platzhalter mit dem
Farbschema. Regler kommen in Phase 2, das finale Design in Phase 3.

### Rückmeldung an mich
1. Lädt tmbr als VST3? Als AU? Wenn nicht: Fehlermeldung, Screenshot.
2. Welche Zeile steht unten im Plugin-Fenster? Bitte genau abschreiben.
3. Null-Test: Stille, ja oder nein?
4. Gab es bei Samplerate- oder Puffer-Wechsel Knackser oder Abstürze?
5. Stimmen Farben und Typografie in der Grundrichtung (warmes Off-White,
   Anthrazit, ein oranger Punkt), oder stört dich etwas schon jetzt?
6. Welches Konzept soll es werden (siehe [CONCEPTS.md](CONCEPTS.md))?
