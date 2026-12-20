#!/usr/bin/env bash
# Ad-hoc code signing of the built bundles.
# "Ad-hoc" (identity "-") means: signed without an Apple Developer certificate.
# Apple Silicon refuses to load unsigned code at all; ad-hoc is enough for
# local use. It is NOT notarisation – see docs/DECISIONS.md.
# Usage: scripts/sign.sh <artefacts dir, e.g. build/release/plugin/tmbr_artefacts/Release>
set -euo pipefail
ART="${1:?Pfad zu tmbr_artefacts/Release angeben}"

for b in "$ART/VST3/tmbr.vst3" "$ART/AU/tmbr.component" "$ART/Standalone/tmbr.app"; do
  if [[ -d "$b" ]]; then
    codesign --force --deep --sign - --timestamp=none "$b"
    codesign --verify --deep --strict "$b"
    echo "signed: $b  [$(lipo -archs "$b/Contents/MacOS/"* 2>/dev/null)]"
  fi
done
