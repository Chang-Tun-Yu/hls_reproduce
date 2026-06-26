#!/usr/bin/env bash
# Drive Vitis HLS on a generated design via `vitis-run --mode hls` (no vitis_hls).
# Usage: run_hls.sh <design_hls_dir> [task]
#   <design_hls_dir>  dir containing src/<kernel>.cpp ; <kernel>=basename(dirname(dir))
#   task              csim|syn|cosim|toCosim|all|pnr   (default: csim)
# Env overrides: HLS_PART, HLS_PERIOD_NS, HLS_TOP, VITIS_RUN
set -euo pipefail
HLS_DIR="${1:?usage: run_hls.sh <design_hls_dir> [task]}"
TASK="${2:-csim}"
HLS_DIR="$(cd "$HLS_DIR" && pwd)"
KERNEL="$(basename "$(dirname "$HLS_DIR")")"
TCL="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/hls.tcl"
HLS_PART="${HLS_PART:-xcvu47p-fsvh2892-2-e}"
HLS_PERIOD_NS="${HLS_PERIOD_NS:-4.0}"
HLS_TOP="${HLS_TOP:-forward}"
VITIS_RUN="${VITIS_RUN:-/opt/Xilinx/2025.2/Vitis/bin/vitis-run}"
[ -f "$HLS_DIR/src/$KERNEL.cpp" ] || { echo "ERROR: $HLS_DIR/src/$KERNEL.cpp not found"; exit 1; }
mkdir -p "$HLS_DIR/logs" "$HLS_DIR/reports"
echo "== run_hls: $KERNEL task=$TASK part=$HLS_PART period=${HLS_PERIOD_NS}ns =="
cd "$HLS_DIR"
HLS_KERNEL="$KERNEL" HLS_TASK="$TASK" HLS_TOP="$HLS_TOP" \
  HLS_PART="$HLS_PART" HLS_PERIOD_NS="$HLS_PERIOD_NS" HLS_SRC_DIR="$HLS_DIR" \
  "$VITIS_RUN" --mode hls --tcl "$TCL" 2>&1 | tee "$HLS_DIR/logs/$TASK.log"
RPT="$HLS_DIR/hls_$KERNEL/solution1/syn/report/${HLS_TOP}_csynth.rpt"
if [ -f "$RPT" ]; then cp -f "$RPT" "$HLS_DIR/reports/"; echo "report -> $HLS_DIR/reports/${HLS_TOP}_csynth.rpt"
elif [ "$TASK" != "csim" ]; then echo "WARN: csynth report not found at $RPT"; fi
