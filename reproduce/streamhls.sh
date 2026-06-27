#!/usr/bin/env bash
# Reproduce Stream-HLS gemm end-to-end: PyTorch -> MLIR -> AMPL/Gurobi scheduler
# -> HLS C++ -> csim (run_streamhls.py), then csynth+cosim via Stream-HLS's own
# examples/scripts/run_hls.sh. Usage: bash reproduce/streamhls.sh
set -euo pipefail
source "$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )/lib.sh"
FW=streamhls; KERNEL=gemm; TOP=forward
LOG="$RDIR/logs/$FW.log"; : > "$LOG"
EXAMPLES="$ROOT/Stream-HLS/examples"

{
  echo "== reproduce $FW gemm =="
  source "$ROOT/env/streamhls.sh"
  cd "$EXAMPLES"
  # run_streamhls.py generates the design AND runs the framework's native g++ csim
  # (prints "Running csim for gemm... Success!") — that is the functional check.
  python run_streamhls.py -b polybench -k gemm -O5
  HLS_DIR="$(find designs/polybench -type d -path '*gemm*/gemm/hls' | head -1)"
  echo "design hls dir: $HLS_DIR"
  # Vitis csim_design/cosim can't run the Stream-HLS testbench (it reads golden data via an
  # argv-supplied path that csim_design does not pass), so we run csynth only for QoR; the
  # native g++ csim above covers functional correctness, and cosim is recorded as NA.
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash scripts/run_hls.sh "$HLS_DIR" syn
  echo "ABS_HLS_DIR=$EXAMPLES/$HLS_DIR"
} 2>&1 | tee -a "$LOG"

HLS_DIR_ABS="$(grep '^ABS_HLS_DIR=' "$LOG" | tail -1 | cut -d= -f2)"
RPT="$HLS_DIR_ABS/reports/${TOP}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
