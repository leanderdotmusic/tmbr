# tmbr in Ableton Live einrichten

Gilt für Ableton Live 11 Suite (getestet wird auf 11.3.43) unter macOS mit
Apple Silicon. tmbr ist ein Universal Binary und läuft deshalb nativ und auch
unter Rosetta.

> Ich kann Ableton nicht selbst bedienen. Die Menüpfade unten stammen aus der
> Ableton-Dokumentation und meinem Wissen über Live 11. Wenn ein Punkt bei dir
> anders heißt, sag es mir, dann korrigiere ich diese Datei.

## 1. Plugin herunterladen und installieren

1. Auf der Release-Seite die neueste ZIP laden:
   https://github.com/leanderdotmusic/tmbr/releases
   (Datei `tmbr-<version>-<commit>-macOS.zip`)
2. ZIP entpacken. Safari macht das oft automatisch.
3. **Ableton beenden.**
4. Terminal öffnen, `bash ` eintippen (mit Leerzeichen), die Datei
   `install.sh` aus dem entpackten Ordner ins Terminal ziehen und Enter
   drücken.

Das Skript
- kopiert `tmbr.vst3` nach `~/Library/Audio/Plug-Ins/VST3`,
- kopiert `tmbr.component` (Audio Unit) nach `~/Library/Audio/Plug-Ins/Components`,
- kopiert `tmbr.app` (Standalone) nach `~/Applications`,
- entfernt die Download-Quarantäne. Ohne diesen Schritt meldet macOS
  „kann nicht geöffnet werden“ oder „ist beschädigt“, weil das Plugin nur
  ad-hoc und nicht mit einem Apple-Zertifikat signiert ist,
- leert den Audio-Unit-Cache von macOS,
- zeigt Version und Buildzeit an.

**Warum ein Terminal-Befehl statt Doppelklick?** macOS (seit 15 Sequoia)
blockiert heruntergeladene, nicht notarisierte Skripte beim Doppelklick.
`bash install.sh` führt dasselbe Skript aus, ohne dass diese Sperre greift.

## 2. Ableton auf Plugins einstellen (einmalig)

1. Live starten, **Live → Einstellungen…** (bzw. *Preferences*, `⌘ ,`),
   Reiter **Plug-Ins**.
2. **Audio Units verwenden**: *Ein*.
3. **VST3-Plug-in-Systemordner verwenden**: *Ein*.
4. Live durchsucht die Ordner beim Start. Nach einer Neuinstallation reicht
   meist ein Neustart von Live.

## 3. tmbr finden

Im Browser links unter **Plug-Ins**:
- **Audio Units → leanderdotmusic → tmbr**
- **VST3 → leanderdotmusic → tmbr**

Auf eine Audiospur ziehen. Ob AU oder VST3 geladen ist, steht unten im
Plugin-Fenster (`AU` / `VST3`). Bleib beim Testen bei *einem* Format, sonst
vergleichst du versehentlich zwei verschiedene Builds.

## 4. Prüfen, welche Version geladen ist

Unten im Plugin-Fenster stehen zwei graue Zeilen:

```
v0.1.0 · a1b2c3d · 2026-12-20 01:00 UTC
AU · 48.0 KHZ · BLOCK 512 · LATENCY 0
```

Version, Commit und Buildzeit müssen mit `VERSION.txt` in der ZIP
übereinstimmen. Steht dort noch die alte Version, hat Live den Cache nicht
aktualisiert, siehe Abschnitt 5.

## 5. Neu scannen und Plugin-Cache zurücksetzen

Gehe die Stufen der Reihe nach durch:

1. **Live neu starten.** Live merkt sich geladene Plugins im Speicher, eine
   neue Version wird erst nach einem Neustart geladen.
2. **Normaler Rescan:** *Einstellungen → Plug-Ins → Neu scannen* (*Rescan*).
3. **Tiefer Rescan:** **Wahltaste (⌥) gedrückt halten und auf
   *Neu scannen* klicken.** Live verwirft dann seine Plugin-Datenbank und
   scannt alles neu. Das dauert bei vielen Plugins einige Minuten.
4. **Audio-Unit-Cache von macOS leeren** (nur bei AU-Problemen), mit beendetem
   Live im Terminal:
   ```bash
   killall -9 AudioComponentRegistrar; rm -rf ~/Library/Caches/AudioUnitCache
   ```
   Danach Live starten. Das Install-Skript erledigt den ersten Teil schon
   automatisch.
5. **AU-Prüfung von Hand** (zeigt, ob macOS das Plugin akzeptiert):
   ```bash
   auval -v aufx Tmbr Lndr
   ```
   Am Ende muss `AU VALIDATION SUCCEEDED` stehen.

## 6. Häufige Probleme

| Symptom | Ursache | Lösung |
|---|---|---|
| tmbr taucht nicht auf | Live lief bei der Installation, oder Plugin-Ordner sind in den Einstellungen deaktiviert | Live neu starten, Abschnitt 2 prüfen, tiefer Rescan |
| „kann nicht geöffnet werden“ / „beschädigt“ | Quarantäne nicht entfernt (z. B. Bundles von Hand kopiert) | `install.sh` erneut ausführen |
| Alte Version wird angezeigt | Live hat den alten Build noch geladen | Live komplett beenden (`⌘ Q`) und neu starten |
| Nur AU fehlt | AU-Cache von macOS | Abschnitt 5, Punkt 4 |

## 7. Deinstallieren

```bash
rm -rf ~/Library/Audio/Plug-Ins/VST3/tmbr.vst3 ~/Library/Audio/Plug-Ins/Components/tmbr.component ~/Applications/tmbr.app
```
