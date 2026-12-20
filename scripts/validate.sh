#!/usr/bin/env bash
# Runs auval and pluginval (VST3 + AU) on every built, signed plugin.
# Logs go to <out dir>; a summary is printed at the end.
# Usage: scripts/validate.sh <plugin build dir> <out dir> [pluginval binary]
#   e.g. scripts/validate.sh build/release/plugin build/validation pluginval
#
# Strictness 10 is pluginval's highest level (all tests, incl. state and
# threading checks). We use it because experimental DSP must survive hostile
# hosts, not just Ableton.
set -uo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/plugins.sh"
DIR="${1:?Plugin-Build-Ordner}"
OUT="${2:?Log-Verzeichnis}"
PV="${3:-pluginval}"
mkdir -p "$OUT"
fail=0

run() { # name, logfile, command...
  local name="$1" log="$2"; shift 2
  echo "== $name =="
  if "$@" >"$log" 2>&1; then
    echo "   PASS  ($log)"; echo "PASS  $name" >>"$OUT/summary.txt"
    # Key result lines, so the CI log alone documents the outcome.
    grep -E "VALIDATION SUCCEEDED|SUCCESS|WARNING|Strictness|Num tests|ALL TESTS" "$log" | tail -8 | sed 's/^/      /'
  else echo "   FAIL  ($log)"; tail -30 "$log"; echo "FAIL  $name" >>"$OUT/summary.txt"; fail=1; fi
}

: >"$OUT/summary.txt"

# AU must be installed in a Components folder for auval/pluginval to find it.
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$AU_DIR"
for entry in "${TMBR_PLUGINS[@]}"; do
  name="${entry%%:*}"
  rm -rf "$AU_DIR/$name.component"
  ditto "$DIR/${name}_artefacts/Release/AU/$name.component" "$AU_DIR/$name.component"
done
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

for entry in "${TMBR_PLUGINS[@]}"; do
  name="${entry%%:*}"; code="${entry##*:}"
  # The AU registry needs a moment; poll instead of a fixed long sleep.
  for _ in $(seq 1 20); do
    auval -a 2>/dev/null | grep -q "aufx $code Lndr" && break
    sleep 1
  done
  run "$name auval (aufx $code Lndr)" "$OUT/${name}_auval.log" auval -strict -v aufx "$code" Lndr
  run "$name pluginval VST3" "$OUT/${name}_pluginval_vst3.log" \
      "$PV" --strictness-level 10 --validate-in-process --timeout-ms 120000 "$DIR/${name}_artefacts/Release/VST3/$name.vst3"
  run "$name pluginval AU" "$OUT/${name}_pluginval_au.log" \
      "$PV" --strictness-level 10 --validate-in-process --timeout-ms 120000 "$AU_DIR/$name.component"
done

echo
cat "$OUT/summary.txt"
exit $fail
