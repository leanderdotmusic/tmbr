#!/usr/bin/env bash
# tmbr – installs the plugin bundles from a folder into the user's plugin folders.
#
# Used in two ways:
#   1. From a downloaded release ZIP:   bash ~/Downloads/tmbr-<version>/install.sh
#   2. By scripts/build_and_install.sh after a local build (passes the folder).
#
# What it does:
#   - warns if Ableton Live is running (Live only rescans at startup)
#   - removes the macOS download quarantine flag (otherwise macOS blocks the
#     ad-hoc signed plugin with "cannot be opened / damaged")
#   - copies every *.vst3 -> ~/Library/Audio/Plug-Ins/VST3
#            every *.component -> ~/Library/Audio/Plug-Ins/Components
#            every *.app -> ~/Applications (standalone, optional)
#     (tmbr = concept A, tmbrC = concept C)
#   - refreshes the Audio Unit cache
#   - prints version and build time
set -euo pipefail

SRC="${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)}"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
APP_DIR="$HOME/Applications"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "Dieses Skript ist nur für macOS." >&2
  exit 1
fi

echo "== tmbr installieren =="
echo "Quelle: $SRC"

if pgrep -f "Ableton Live" >/dev/null 2>&1; then
  echo
  echo "!! Ableton Live läuft gerade."
  echo "!! Live erkennt neue Plugin-Versionen erst nach einem Neustart."
  echo "!! Am besten Live jetzt beenden. Installation läuft trotzdem weiter."
  echo
fi

installed=0
install_bundle() {
  local name="$1" dest_dir="$2"
  local src="$SRC/$name"
  if [[ ! -d "$src" ]]; then
    echo "   (übersprungen: $name nicht gefunden)"
    return
  fi
  mkdir -p "$dest_dir"
  rm -rf "${dest_dir:?}/$name"
  # ditto keeps bundle structure, symlinks and code signature intact.
  ditto "$src" "$dest_dir/$name"
  xattr -dr com.apple.quarantine "$dest_dir/$name" 2>/dev/null || true
  if codesign --verify --deep "$dest_dir/$name" 2>/dev/null; then
    echo "   OK  $dest_dir/$name  (Signatur gültig)"
  else
    echo "   !!  $dest_dir/$name  (Signatur ungültig – Plugin lädt evtl. nicht)"
  fi
  installed=$((installed + 1))
}

shopt -s nullglob
for b in "$SRC"/*.vst3; do install_bundle "$(basename "$b")" "$VST3_DIR"; done
for b in "$SRC"/*.component; do install_bundle "$(basename "$b")" "$AU_DIR"; done
for b in "$SRC"/*.app; do install_bundle "$(basename "$b")" "$APP_DIR"; done
shopt -u nullglob

if [[ $installed -eq 0 ]]; then
  echo "Keine Plugin-Bundles in $SRC gefunden." >&2
  exit 1
fi

# macOS caches the list of Audio Units. Killing the registrar makes it rebuild
# the list on next use; it restarts by itself. Harmless if it isn't running.
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo
if [[ -f "$SRC/VERSION.txt" ]]; then
  cat "$SRC/VERSION.txt"
else
  plist="$VST3_DIR/tmbr.vst3/Contents/Info.plist"
  [[ -f "$plist" ]] && echo "Version: $(defaults read "$plist" CFBundleShortVersionString 2>/dev/null)"
fi
echo
echo "Fertig. Jetzt Ableton (neu) starten. Anleitung: docs/ABLETON_SETUP.md"
