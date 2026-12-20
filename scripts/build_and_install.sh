#!/usr/bin/env bash
# Local build on your Mac: Release (Universal), tests, ad-hoc sign, install.
# Optional – the normal way is to download a finished build from GitHub
# Releases (see README). Requires Xcode/Command Line Tools, CMake, Ninja.
#
# Usage:  scripts/build_and_install.sh
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

PRESET=release
source scripts/plugins.sh

echo "== Konfigurieren =="
cmake --preset "$PRESET"
echo "== Bauen =="
cmake --build --preset "$PRESET"
echo "== Tests =="
ctest --preset "$PRESET"
echo "== Signieren =="
scripts/sign.sh "build/$PRESET/plugin"

# Collect all bundles in one folder and reuse the release installer.
STAGE="build/$PRESET/stage"
rm -rf "$STAGE" && mkdir -p "$STAGE"
for entry in "${TMBR_PLUGINS[@]}"; do
  name="${entry%%:*}"
  ART="build/$PRESET/plugin/${name}_artefacts/Release"
  ditto "$ART/VST3/$name.vst3" "$STAGE/$name.vst3"
  ditto "$ART/AU/$name.component" "$STAGE/$name.component"
  ditto "$ART/Standalone/$name.app" "$STAGE/$name.app"
done
scripts/write_version.sh "build/$PRESET" > "$STAGE/VERSION.txt"

scripts/install.sh "$STAGE"
