# Glossar

| Begriff | Erklärung |
|---|---|
| **Ad-hoc-Signatur** | Code-Signatur ohne Apple-Zertifikat. Apple Silicon verlangt mindestens diese, um Code auszuführen. |
| **AU (Audio Unit)** | Apples Plugin-Format. Datei-Endung `.component`. |
| **auval** | Apples Prüfwerkzeug für Audio Units. Ableton nutzt dieselbe Prüfung beim Scannen. |
| **Bin** | Ein einzelnes Frequenzband einer FFT, „ein Fach im Spektrum“. |
| **Callback / Deadline** | Der Host ruft das Plugin alle paar Millisekunden mit einem Puffer Audio auf (Callback). Ist die Arbeit nicht vor dem nächsten Aufruf fertig (Deadline), entstehen Aussetzer. |
| **Cepstrum** | Das Spektrum des (logarithmierten) Spektrums. Trennt langsame Formen (Hüllkurve) von schnellen Zacken (Obertöne). |
| **CI** | Continuous Integration: Bei jedem Push baut und prüft ein Server automatisch. Hier: GitHub Actions. |
| **Dämpfungsgrad** | Wie schnell eine Schwingung abklingt. Unter 1 schwingt die Membran über und nach, ab 1 kriecht sie ohne Überschwingen ans Ziel (Regler DAMP). |
| **Denormal** | Extrem kleine Gleitkommazahl nahe 0, die manche CPUs um ein Vielfaches langsamer rechnen. Wird auf 0 gesetzt. |
| **Dual-Mono** | Beide Stereokanäle werden getrennt, aber mit gleichen Einstellungen bearbeitet. |
| **Eigenfrequenz** | Die Frequenz, mit der ein schwingfähiges System von selbst schwingt. Bei der Membran im Bereich 0,3 bis 12 Hz, also eine Bewegung, kein hörbarer Ton (Regler MASS). |
| **Explain-Tap / Abhörpunkt** | Schalter, der statt des Ausgangs ein Zwischensignal hörbar macht (DELTA, Hüllkurve, Feinstruktur). |
| **Feinstruktur** | Was vom Spektrum übrig bleibt, wenn man die Hüllkurve herausrechnet: im Wesentlichen die Obertöne (Tonhöhe) und Rauschen. |
| **FFT** | Fast Fourier Transform: zerlegt ein kurzes Signalstück in seine Frequenzanteile. |
| **Flavor** | tmbr-Begriff: die Variante des Plugins (A oder C), die beim Kompilieren gewählt wird. |
| **Formant** | Resonanzbereich, z. B. des Vokaltrakts. Formanten bestimmen, welchen Vokal wir hören. |
| **Formant-Membran** | tmbr-Begriff (Konzept C): eine gedachte Gummihaut aus 64 Bändern, auf der der Klangumriss liegt. Sie hat Masse, Spannung und Reibung und gibt der Klangfarbe Trägheit. |
| **Formant-Ring** | tmbr-Begriff: ein Frequenzbereich (LOW bis LOW·2^SPAN), dessen Enden zusammengeklebt sind, sodass die Hüllkurve darauf rotieren kann. |
| **Gain-Lifter** | Zusätzliche Glättung der berechneten Verstärkung pro Band. Verringert Vor-Echo und Flattern. |
| **Hann-Fenster** | Glockenförmige Blende, mit der jedes FFT-Stück ein- und ausgeblendet wird, damit an den Schnittkanten keine Klicks entstehen. |
| **Hop** | Abstand zwischen zwei aufeinanderfolgenden FFT-Fenstern in Samples. |
| **Hüllkurve (spektrale)** | Weicher Umriss über dem Spektrum: die Klangfarbe ohne die einzelnen Obertöne. |
| **Kopplung / Spannung** | Wie stark benachbarte Bänder der Membran aneinander ziehen. Hohe Spannung lässt Bewegungen als Welle über die Frequenzachse laufen (Regler TENSION). |
| **Latenz** | Verzögerung durch das Plugin. tmbr braucht ein volles FFT-Fenster plus einen Hop Vorlauf (etwa 53 ms), das Ableton per PDC ausgleicht. |
| **Lifter** | Filter auf dem Cepstrum. Die Länge legt fest, wie fein die Hüllkurve wird. |
| **Lorenz-Attraktor** | Klassisches chaotisches System aus der Wetterforschung. Erzeugt eine unregelmäßige, aber weiche Bewegung (DRIFT). |
| **Naht** | Die Stelle im Ring, an der das obere Ende ans untere stößt. Wird weich überblendet. |
| **NaN / Inf** | „Not a Number“ / Unendlich: kaputte Zahlenwerte, die ein Audiosignal zerstören. Werden abgefangen. |
| **Notarisierung** | Prüfung durch Apple mit kostenpflichtigem Developer-Konto. Danach öffnet macOS Downloads ohne Warnung. Hier nicht genutzt. |
| **Null-Test** | Zwei Signale gegenphasig addieren. Sind sie identisch, ist das Ergebnis Stille. |
| **Overlap-Add** | Zusammensetzen überlappender, bearbeiteter Fenster zu einem durchgehenden Signal. |
| **PDC** | Plugin Delay Compensation: Ableton gleicht die gemeldete Latenz eines Plugins auf allen Spuren aus. |
| **Pegelangleich** | Automatische Lautstärkekorrektur, damit der Effekt nicht einfach lauter oder leiser macht. |
| **Perzentil (p99,9)** | Wert, den 99,9 % aller Messungen unterschreiten. Für Aussetzer zählt nicht der Durchschnitt, sondern die seltenen langsamsten Callbacks. |
| **pluginval** | Freies Prüfwerkzeug von Tracktion. Testet ein Plugin unter harten Bedingungen (Threads, Zustände, Blockgrößen). |
| **Quarantäne** | Markierung, die macOS heruntergeladenen Dateien anhängt. Sie blockiert nicht notarisierte Software. |
| **Scheibe (Slice)** | tmbr-Begriff: ein Teilstück der Rechenarbeit eines FFT-Frames, etwa eine FFT groß. Die Scheiben werden über mehrere Callbacks verteilt. |
| **Soft-Clipping** | Weiches Abrunden von Spitzen statt hartem Abschneiden. So arbeitet der Sicherheitslimiter. |
| **STFT** | Short-Time Fourier Transform: FFT auf vielen überlappenden kurzen Fenstern, also Spektrum über die Zeit. |
| **True Envelope** | Verfahren, bei dem die Hüllkurve über den Spitzen der Obertöne liegt statt zwischen ihnen. Ruhiger bei Vibrato. |
| **Universal Binary** | Eine Datei mit Code für Apple Silicon (arm64) und Intel (x86_64). |
| **Vor-Echo** | Leises Vorziehen eines Anschlags vor seinen eigentlichen Beginn. Typisches Artefakt von FFT-Bearbeitung. |
| **VST3** | Plugin-Format von Steinberg. Datei-Endung `.vst3`. |
