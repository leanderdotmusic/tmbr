# DSP-Notizen

Pro Modul: Zweck, Mathematik in einfachen Worten, Parameter, klangliche
Wirkung, bekannte Artefakte, Quellen.

## Engine (Phase 1)

**Zweck:** Rahmen für den späteren Algorithmus. Im Moment ist sie ein
Durchlauf.

**Mathematik:** y[n] = x[n], wenn x[n] eine endliche Zahl ist, sonst 0.

**Warum der NaN-Guard schon jetzt?** Ab Phase 2 trägt die Engine Zustand von
Block zu Block weiter: FFT-Puffer, Hüllkurven-Gedächtnis. Ein einziges NaN von
einem defekten vorgeschalteten Plugin würde sich dort festsetzen und den Kanal
dauerhaft stumm oder laut machen. Darum wird es am Eingang abgefangen. Die
Prüfung liest das Bitmuster (Exponent komplett gesetzt bedeutet NaN oder Inf)
statt `std::isfinite`, weil Compiler-Optimierungen (`-ffast-math`) Letzteres
wegoptimieren dürfen.

**Denormals:** Das Plugin setzt pro Block `ScopedNoDenormals`, also
Flush-to-Zero. Auf der Daisy erledigt das ein FPU-Flag (Phase 4).

**Bekannte Artefakte:** keine. Der bitgenaue Durchlauf ist per Unit-Test
belegt.
