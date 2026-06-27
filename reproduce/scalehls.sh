#!/usr/bin/env bash
# Reproduce scalehls gemm end-to-end (gen -> csim -> csynth -> cosim).
# Usage: bash reproduce/scalehls.sh
set -euo pipefail
source "$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )/lib.sh"
FW=scalehls; KERNEL=gemm; TOP=test_gemm
LOG="$RDIR/logs/$FW.log"; : > "$LOG"
WORK="$RDIR/work/$FW/gemm/hls"; rm -rf "$RDIR/work/$FW"; mkdir -p "$WORK/src"
SAMP="$ROOT/scalehls/samples/polybench"

{
  echo "== reproduce $FW gemm =="
  source "$ROOT/env/scalehls.sh"
  cd "$WORK"   # DSE pipeline writes test_gemm_*space.csv / pareto*.mlir into cwd; keep them here
  cgeist "$SAMP/gemm/test_gemm.c" -function=test_gemm -S -memref-fullrank -raise-scf-to-affine > "$WORK/test_gemm.mlir"
  scalehls-opt "$WORK/test_gemm.mlir" \
    -scalehls-dse-pipeline="top-func=test_gemm target-spec=$SAMP/config.json" \
    | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives > "$WORK/src/gemm.cpp"
  cp "$RDIR/src/scalehls_hida_gemm_tb.cpp" "$WORK/src/gemm_tb.cpp"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash "$ROOT/experiments/common/vitis/run_hls.sh" "$WORK" toCosim
} 2>&1 | tee -a "$LOG"

RPT="$WORK/reports/${TOP}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
