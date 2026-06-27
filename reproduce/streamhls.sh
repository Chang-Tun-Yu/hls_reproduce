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
  # run_streamhls.py generates the design AND runs the framework's native g++ csim.
  python run_streamhls.py -b polybench -k gemm -O5
  HLS_DIR="$(find designs/polybench -type d -path '*gemm*/gemm/hls' | head -1)"
  echo "design hls dir: $HLS_DIR"
  # The Stream-HLS testbench loads golden data from $PRJ_PATH/data via getenv("PRJ_PATH").
  # Export the ABSOLUTE design dir so Vitis csim_design/cosim_design find the data and run
  # the real comparison (without it main() early-returns 1; with a wrong path it false-passes
  # on zero data).
  export PRJ_PATH="$EXAMPLES/$HLS_DIR"
  echo "PRJ_PATH=$PRJ_PATH"
  # Default: csim + csynth (fast; csynth always runs). cosim is the slow part (XSIM RTL sim
  # of this large 9024-DSP design, ~20 min), so it is OPT-IN via COSIM=1, which switches to
  # the toCosim task (csim+csynth+cosim). With COSIM unset we run 'syn' (csynth only) and
  # rely on run_streamhls.py's native g++ csim above for the functional check.
  if [ -n "${COSIM:-}" ]; then TASK=toCosim; else TASK=syn; fi
  echo "HLS task: $TASK (set COSIM=1 to include cosim)"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash scripts/run_hls.sh "$HLS_DIR" "$TASK"
  echo "ABS_HLS_DIR=$EXAMPLES/$HLS_DIR"
} 2>&1 | tee -a "$LOG"

HLS_DIR_ABS="$(grep '^ABS_HLS_DIR=' "$LOG" | tail -1 | cut -d= -f2)"
RPT="$HLS_DIR_ABS/reports/${TOP}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
