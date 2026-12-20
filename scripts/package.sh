#!/usr/bin/env bash
# Builds the download ZIP: bundles + installer + short German instructions +
# validation logs. Prints the ZIP path as its last line.
# Usage: scripts/package.sh <build dir> <validation log dir> <out dir>
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
source scripts/plugins.sh
BUILD="${1:?}"; LOGS="${2:?}"; OUT="${3:?}"

H="$BUILD/plugin/generated/BuildInfo.h"
VERSION=$(sed -n 's/.*kVersion *= *"\(.*\)".*/\1/p' "$H")
HASH=$(sed -n 's/.*kGitHash *= *"\(.*\)".*/\1/p' "$H")
NAME="tmbr-$VERSION-$HASH-macOS"
STAGE="$OUT/$NAME"

rm -rf "$STAGE" && mkdir -p "$STAGE"
for entry in "${TMBR_PLUGINS[@]}"; do
  name="${entry%%:*}"
  ART="$BUILD/plugin/${name}_artefacts/Release"
  ditto "$ART/VST3/$name.vst3" "$STAGE/$name.vst3"
  ditto "$ART/AU/$name.component" "$STAGE/$name.component"
  ditto "$ART/Standalone/$name.app" "$STAGE/$name.app"
done
cp scripts/install.sh "$STAGE/install.sh"
chmod +x "$STAGE/install.sh"
scripts/write_version.sh "$BUILD" > "$STAGE/VERSION.txt"
mkdir -p "$STAGE/validation" && cp "$LOGS"/*.txt "$LOGS"/*.log "$STAGE/validation/" 2>/dev/null || true

cat > "$STAGE/INSTALL.txt" <<'EOF'
tmbr – Installation
===================

1. Diese ZIP entpacken (Doppelklick).
2. Terminal öffnen (Programme > Dienstprogramme > Terminal).
3. "bash " eintippen (mit Leerzeichen), dann die Datei install.sh aus
   diesem Ordner ins Terminal-Fenster ziehen und Enter drücken.
4. Ableton Live neu starten.

Enthalten sind zwei Plugins:
  tmbr    Konzept A, Formant-Rotation
  tmbr C  Konzept C, Formant-Membran   (Dateien heißen tmbrC.*)

Das Skript kopiert:
  *.vst3       -> ~/Library/Audio/Plug-Ins/VST3
  *.component  -> ~/Library/Audio/Plug-Ins/Components   (Audio Unit)
  *.app        -> ~/Applications                         (Standalone)
und entfernt die Download-Sperre von macOS (Quarantäne), die das nur
ad-hoc signierte Plugin sonst blockieren würde.

Welche Version installiert ist, steht in VERSION.txt und klein unten
im Plugin-Fenster.

Prüfprotokolle (pluginval, auval): Ordner "validation".
Ausführliche Anleitung: docs/ABLETON_SETUP.md im GitHub-Repo.
EOF

( cd "$OUT" && rm -f "$NAME.zip" && ditto -c -k --keepParent "$NAME" "$NAME.zip" )
echo "$OUT/$NAME.zip"
