#!/usr/bin/env bash
# Ad-hoc code signing of the built bundles (all plugins, all formats).
# "Ad-hoc" (identity "-") means: signed without an Apple Developer certificate.
# Apple Silicon refuses to load unsigned code at all; ad-hoc is enough for
# local use. It is NOT notarisation – see docs/DECISIONS.md.
# Usage: scripts/sign.sh <plugin build dir, e.g. build/release/plugin>
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/plugins.sh"
DIR="${1:?Pfad zum Plugin-Build-Ordner angeben, z. B. build/release/plugin}"

for entry in "${TMBR_PLUGINS[@]}"; do
  name="${entry%%:*}"
  ART="$DIR/${name}_artefacts/Release"
  for b in "$ART/VST3/$name.vst3" "$ART/AU/$name.component" "$ART/Standalone/$name.app"; do
    if [[ -d "$b" ]]; then
      codesign --force --deep --sign - --timestamp=none "$b"
      codesign --verify --deep --strict "$b"
      echo "signed: $b  [$(lipo -archs "$b/Contents/MacOS/"* 2>/dev/null)]"
    fi
  done
done
