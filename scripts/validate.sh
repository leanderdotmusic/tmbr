#!/usr/bin/env bash
# Runs pluginval (VST3 + AU) and auval on the built, signed bundles.
# Logs go to <out dir>; a summary is printed at the end.
# Usage: scripts/validate.sh <artefacts dir> <out dir> [pluginval binary]
#
# Strictness 10 is pluginval's highest level (all tests, incl. state and
# threading checks). We use it because experimental DSP must survive hostile
# hosts, not just Ableton.
set -uo pipefail
ART="${1:?Artefakt-Pfad}"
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
    grep -E "VALIDATION SUCCEEDED|SUCCESS|Strictness|Testing|Num tests|ALL TESTS" "$log" | tail -8 | sed 's/^/      /'

  else echo "   FAIL  ($log)"; tail -30 "$log"; echo "FAIL  $name" >>"$OUT/summary.txt"; fail=1; fi
}

: >"$OUT/summary.txt"

# AU must be installed in a Components folder for auval/pluginval to find it.
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$AU_DIR"
rm -rf "$AU_DIR/tmbr.component"
ditto "$ART/AU/tmbr.component" "$AU_DIR/tmbr.component"
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
# The AU registry needs a moment; poll instead of a fixed long sleep.
for _ in $(seq 1 20); do
  auval -a 2>/dev/null | grep -q "aufx Tmbr Lndr" && break
  sleep 1
done

run "auval (aufx Tmbr Lndr)" "$OUT/auval.log" auval -strict -v aufx Tmbr Lndr
run "pluginval VST3" "$OUT/pluginval_vst3.log" \
    "$PV" --strictness-level 10 --validate-in-process --timeout-ms 120000 "$ART/VST3/tmbr.vst3"
run "pluginval AU" "$OUT/pluginval_au.log" \
    "$PV" --strictness-level 10 --validate-in-process --timeout-ms 120000 "$AU_DIR/tmbr.component"

echo
cat "$OUT/summary.txt"
exit $fail
