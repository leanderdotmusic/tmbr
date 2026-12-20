# Glossar

| Begriff | Erklärung |
|---|---|
| **Ad-hoc-Signatur** | Code-Signatur ohne Apple-Zertifikat. Apple Silicon verlangt mindestens diese, um Code auszuführen. |
| **AU (Audio Unit)** | Apples Plugin-Format. Datei-Endung `.component`. |
| **auval** | Apples Prüfwerkzeug für Audio Units. Ableton nutzt dieselbe Prüfung beim Scannen. |
| **Bin** | Ein einzelnes Frequenzband einer FFT, „ein Fach im Spektrum“. |
| **Cepstrum** | Das Spektrum des (logarithmierten) Spektrums. Trennt langsame Formen (Hüllkurve) von schnellen Zacken (Obertöne). |
| **CI** | Continuous Integration: Bei jedem Push baut und prüft ein Server automatisch. Hier: GitHub Actions. |
| **Denormal** | Extrem kleine Gleitkommazahl nahe 0, die manche CPUs um ein Vielfaches langsamer rechnen. Wird auf 0 gesetzt. |
| **FFT** | Fast Fourier Transform: zerlegt ein kurzes Signalstück in seine Frequenzanteile. |
| **Formant** | Resonanzbereich, z. B. des Vokaltrakts. Formanten bestimmen, welchen Vokal wir hören. |
| **Hop** | Abstand zwischen zwei aufeinanderfolgenden FFT-Fenstern in Samples. |
| **Hüllkurve (spektrale)** | Weicher Umriss über dem Spektrum: die Klangfarbe ohne die einzelnen Obertöne. |
| **Lifter** | Filter auf dem Cepstrum. Die Länge legt fest, wie fein die Hüllkurve wird. |
| **NaN / Inf** | „Not a Number“ / Unendlich: kaputte Zahlenwerte, die ein Audiosignal zerstören. Werden abgefangen. |
| **Notarisierung** | Prüfung durch Apple mit kostenpflichtigem Developer-Konto. Danach öffnet macOS Downloads ohne Warnung. Hier nicht genutzt. |
| **Null-Test** | Zwei Signale gegenphasig addieren. Sind sie identisch, ist das Ergebnis Stille. |
| **Overlap-Add** | Zusammensetzen überlappender, bearbeiteter Fenster zu einem durchgehenden Signal. |
| **PDC** | Plugin Delay Compensation: Ableton gleicht die gemeldete Latenz eines Plugins auf allen Spuren aus. |
| **pluginval** | Freies Prüfwerkzeug von Tracktion. Testet ein Plugin unter harten Bedingungen (Threads, Zustände, Blockgrößen). |
| **Quarantäne** | Markierung, die macOS heruntergeladenen Dateien anhängt. Sie blockiert nicht notarisierte Software. |
| **STFT** | Short-Time Fourier Transform: FFT auf vielen überlappenden kurzen Fenstern, also Spektrum über die Zeit. |
| **Universal Binary** | Eine Datei mit Code für Apple Silicon (arm64) und Intel (x86_64). |
| **VST3** | Plugin-Format von Steinberg. Datei-Endung `.vst3`. |
