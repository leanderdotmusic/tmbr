#!/usr/bin/env bash
# Prints version, git hash and build time from the generated BuildInfo.h,
# so the ZIP, the installer output and the plugin UI show identical values.
# Usage: scripts/write_version.sh <build dir>
set -euo pipefail
H="${1:?Build-Verzeichnis angeben}/plugin/generated/BuildInfo.h"
get() { sed -n "s/.*$1 *= *\"\(.*\)\".*/\1/p" "$H"; }
echo "tmbr $(get kVersion)  (Commit $(get kGitHash), gebaut $(get kBuildTime))"
