#!/usr/bin/env bash
# allo adapter: pymodel -> allo.frontend.from_pytorch (vhls) -> Vitis via vitis-run.
#   bash adapters/allo.sh <kernel> <task>   (task toCosim|syn)
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"
source "$SCRIPTS_DIR/lib.sh"
KERNEL="${1:?kernel}"; TASK="${2:-toCosim}"
FW=allo
LOGDIR="$EXP_ROOT/reports/$FW/$KERNEL"; mkdir -p "$LOGDIR"
LOG="$LOGDIR/run.log"; : > "$LOG"
WORK="$EXP_ROOT/builded_artifact/$FW/$KERNEL"; rm -rf "$WORK"; mkdir -p "$WORK/data"
PRJ="$WORK/prj"
if [ "$TASK" = "toCosim" ]; then MODE="csim|csyn|cosim"; else MODE="csim|csyn"; fi

# All work runs in one subshell so an early `exit` (terminal status already
# recorded) skips the success-path collection. Output is teed to the log.
{
  source "$REPO_ROOT/env/$FW.sh"

  echo "### bridge-check"
  python "$SCRIPTS_DIR/bridge_check.py" "$KERNEL" || { emit_row bridge-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; }

  echo "### golden data"
  python "$SCRIPTS_DIR/gen_inputs.py" "$KERNEL" "$WORK/data"

  echo "### allo from_pytorch (mode=$MODE)"
  # run from a neutral cwd so the ./allo submodule doesn't shadow the package
  ( cd "$WORK" && python "$SCRIPTS_DIR/allo_gen.py" "$KERNEL" "$PRJ" "$MODE" )
  if ! grep -q "PROJECT_OK" "$LOG"; then emit_row import-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  TOP="$(grep -oE "PROJECT_OK top=[A-Za-z0-9_]+" "$LOG" | head -1 | cut -d= -f2)"
  echo "emitted top: $TOP"

  echo "### testbench (weights are globals in allo)"
  python "$SCRIPTS_DIR/gen_tb.py" "$KERNEL" "$PRJ/kernel.cpp" "$WORK/data" "$PRJ/host.cpp" "$TOP" globals || true

  echo "### rewrite part -> $PART, clock -> $CLOCK_NS ns"
  sed -i -E "s/set_part \{[^}]*\}/set_part {$PART}/" "$PRJ/run.tcl"
  sed -i -E "s/create_clock -period [0-9.]+(?! -name)/create_clock -period $CLOCK_NS -name ap_clk/" "$PRJ/run.tcl" 2>/dev/null \
    || sed -i -E "s/create_clock -period [0-9.]+/create_clock -period $CLOCK_NS -name ap_clk/" "$PRJ/run.tcl"

  echo "### vitis-run"
  ( cd "$PRJ" && "$VITIS_RUN" --mode hls --tcl run.tcl ) || true

  RPT="$PRJ/out.prj/solution1/syn/report/${TOP}_csynth.rpt"
  if [ -f "$RPT" ]; then
    cp -f "$RPT" "$LOGDIR/"; cp -f "$PRJ/kernel.cpp" "$LOGDIR/" 2>/dev/null || true
    STATUS=ok
    grep -q "CSIM_FAIL" "$LOG" && STATUS=csim-fail
    grep -qi "co-simulation finished: FAIL" "$LOG" && STATUS=cosim-fail
  else
    if grep -q "CSIM_FAIL" "$LOG"; then STATUS=csim-fail; else STATUS=syn-fail; fi
  fi
  emit_row "$STATUS" "$FW" "$KERNEL" "$LOG" "$RPT"
} 2>&1 | tee -a "$LOG"
