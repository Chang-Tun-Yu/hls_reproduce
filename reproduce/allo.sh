#!/usr/bin/env bash
# Reproduce allo's gemm end-to-end (gen -> csim -> csynth -> cosim) via allo's
# OWN run.tcl driven by vitis-run. Usage: bash reproduce/allo.sh
set -euo pipefail
source "$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )/lib.sh"
FW=allo; KERNEL=gemm
LOG="$RDIR/logs/$FW.log"; : > "$LOG"
WORK="$RDIR/work/$FW/gemm"; rm -rf "$WORK"; mkdir -p "$WORK"
PRJ="$WORK/prj"

{
  echo "== reproduce $FW gemm =="
  source "$ROOT/env/allo.sh"
  # generate allo's project (run.tcl + kernel.cpp) with all stages; run from a
  # neutral cwd so the ./allo submodule dir doesn't shadow the installed package.
  ( cd "$WORK" && ALLO_PRJ="$PRJ" python "$RDIR/src/allo_gen_gemm.py" "csim|csyn|cosim" )
  cp "$RDIR/src/allo_host.cpp" "$PRJ/host.cpp"
  # part is already rewritten to $PART by allo_gen_gemm.py; drive allo's run.tcl
  ( cd "$PRJ" && "$VITIS_RUN" --mode hls --tcl run.tcl )
} 2>&1 | tee -a "$LOG"

RPT="$PRJ/out.prj/solution1/syn/report/${KERNEL}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
