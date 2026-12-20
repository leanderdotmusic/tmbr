#!/usr/bin/env bash
# tmbr – Phase 0: Umgebungscheck für macOS.
# Installiert NICHTS. Gibt nur aus, was vorhanden ist und was fehlt.
# Aufruf:  bash scripts/check_env.sh   (Ausgabe bitte komplett zurückschicken)

set -u

ok()   { printf "  [OK]    %-26s %s\n" "$1" "$2"; }
miss() { printf "  [FEHLT] %-26s %s\n" "$1" "$2"; MISSING=$((MISSING+1)); }
info() { printf "  [INFO]  %-26s %s\n" "$1" "$2"; }
MISSING=0

echo "== tmbr Umgebungscheck =="
echo

echo "-- System"
if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "  Das ist kein macOS ($(uname -s)). Skript bitte auf dem Mac ausführen."
  exit 1
fi
ok "Architektur"        "$(uname -m)"
ok "macOS"              "$(sw_vers -productVersion) (Build $(sw_vers -buildVersion))"
info "CPU"              "$(sysctl -n machdep.cpu.brand_string 2>/dev/null)"
if [[ "$(uname -m)" == "arm64" ]]; then
  if /usr/bin/pgrep -q oahd; then info "Rosetta 2" "installiert"; else info "Rosetta 2" "nicht aktiv (nur für Intel-Tests nötig)"; fi
fi
info "Freier Speicher (~)" "$(df -h ~ | awk 'NR==2{print $4}')"
echo

echo "-- Apple Toolchain"
if xcode-select -p >/dev/null 2>&1; then
  ok "xcode-select Pfad" "$(xcode-select -p)"
else
  miss "Command Line Tools" "-> xcode-select --install"
fi
if xcodebuild -version >/dev/null 2>&1; then
  ok "Xcode" "$(xcodebuild -version | tr '\n' ' ')"
else
  info "Xcode (voll)" "nicht installiert – optional, CLT reichen für den Build"
fi
if command -v clang >/dev/null 2>&1; then
  ok "Apple Clang" "$(clang --version | head -1)"
else
  miss "clang" "kommt mit den Command Line Tools"
fi
if xcrun --show-sdk-version >/dev/null 2>&1; then
  ok "macOS SDK" "$(xcrun --show-sdk-version)"
else
  miss "macOS SDK" "kommt mit den Command Line Tools"
fi
command -v codesign >/dev/null 2>&1 && ok "codesign" "$(command -v codesign)" || miss "codesign" "kommt mit den Command Line Tools"
command -v lipo     >/dev/null 2>&1 && ok "lipo" "vorhanden (für Universal Binary)" || miss "lipo" "kommt mit den Command Line Tools"
[[ -x /usr/bin/auval ]] && ok "auval" "/usr/bin/auval" || miss "auval" "sollte Teil von macOS sein"
echo

echo "-- Build-Tools"
command -v brew  >/dev/null 2>&1 && ok "Homebrew" "$(brew --version | head -1)" || info "Homebrew" "nicht gefunden (empfohlen für cmake/ninja)"
if command -v cmake >/dev/null 2>&1; then
  v=$(cmake --version | head -1 | awk '{print $3}')
  ok "CMake" "$v  (JUCE 8 braucht >= 3.22)"
else
  miss "CMake" "-> brew install cmake"
fi
command -v ninja >/dev/null 2>&1 && ok "Ninja" "$(ninja --version)" || miss "Ninja" "-> brew install ninja"
command -v git   >/dev/null 2>&1 && ok "Git" "$(git --version)" || miss "Git" "kommt mit den Command Line Tools"
command -v python3 >/dev/null 2>&1 && ok "Python 3" "$(python3 --version 2>&1)" || info "Python 3" "nicht gefunden (nur für Analyse-Skripte)"
echo

echo "-- Plugin-Umgebung"
if command -v pluginval >/dev/null 2>&1; then ok "pluginval" "$(command -v pluginval)"
elif [[ -d /Applications/pluginval.app ]]; then ok "pluginval" "/Applications/pluginval.app"
else info "pluginval" "nicht gefunden – installieren wir in Phase 1"; fi
for d in "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"; do
  [[ -d "$d" ]] && ok "Ordner" "$d" || info "Ordner" "$d fehlt (legt das Install-Skript an)"
done
live=$(ls -d /Applications/Ableton\ Live*.app 2>/dev/null | head -3 | tr '\n' ';')
[[ -n "$live" ]] && ok "Ableton Live" "$live" || info "Ableton Live" "nicht in /Applications gefunden"
for app in /Applications/Ableton\ Live*.app; do
  [[ -d "$app" ]] || continue
  v=$(defaults read "$app/Contents/Info.plist" CFBundleShortVersionString 2>/dev/null)
  a=$(lipo -archs "$app/Contents/MacOS/"* 2>/dev/null | head -1)
  info "  Version/Archs" "$v / $a"
done
echo

if [[ $MISSING -eq 0 ]]; then
  echo "Ergebnis: nichts Notwendiges fehlt."
else
  echo "Ergebnis: $MISSING notwendige Komponente(n) fehlen, siehe [FEHLT]."
fi
