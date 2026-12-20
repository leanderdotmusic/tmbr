#!/usr/bin/env bash
# Local build on your Mac: Release (Universal), tests, ad-hoc sign, install.
# Optional – the normal way is to download a finished build from GitHub
# Releases (see README). Requires Xcode/Command Line Tools, CMake, Ninja.
#
# Usage:  scripts/build_and_install.sh
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

PRESET=release
ART="build/$PRESET/plugin/tmbr_artefacts/Release"

echo "== Konfigurieren =="
cmake --preset "$PRESET"
echo "== Bauen =="
cmake --build --preset "$PRESET"
echo "== Tests =="
ctest --preset "$PRESET"
echo "== Signieren =="
scripts/sign.sh "$ART"

# Collect the three bundles in one folder and reuse the release installer.
STAGE="build/$PRESET/stage"
rm -rf "$STAGE" && mkdir -p "$STAGE"
ditto "$ART/VST3/tmbr.vst3" "$STAGE/tmbr.vst3"
ditto "$ART/AU/tmbr.component" "$STAGE/tmbr.component"
ditto "$ART/Standalone/tmbr.app" "$STAGE/tmbr.app"
scripts/write_version.sh "build/$PRESET" > "$STAGE/VERSION.txt"

scripts/install.sh "$STAGE"
