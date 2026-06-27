#!/usr/bin/env bash
# scalehls adapter: pymodel -> torch-mlir -> scalehls-opt -> translate -> Vitis.
#   bash adapters/scalehls.sh <kernel> <task>   (task toCosim|syn)
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"
source "$SCRIPTS_DIR/lib.sh"
KERNEL="${1:?kernel}"; TASK="${2:-toCosim}"
FW=scalehls
LOGDIR="$EXP_ROOT/reports/$FW/$KERNEL"; mkdir -p "$LOGDIR"
LOG="$LOGDIR/run.log"; : > "$LOG"
WORK="$EXP_ROOT/builded_artifact/$FW/$KERNEL/hls"; rm -rf "$EXP_ROOT/builded_artifact/$FW/$KERNEL"
mkdir -p "$WORK/src"

# All work runs in one subshell so an early `exit` (terminal status already
# recorded) skips the success-path collection. Output is teed to the log.
{
  source "$REPO_ROOT/env/$FW.sh"
  command -v scalehls-opt >/dev/null || { echo "ERROR: $FW env not active"; exit 3; }

  echo "### bridge-check"
  python "$SCRIPTS_DIR/bridge_check.py" "$KERNEL" || { emit_row bridge-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; }

  echo "### golden data"
  python "$SCRIPTS_DIR/gen_inputs.py" "$KERNEL" "$WORK/src"

  echo "### torch-mlir emit"
  python "$SCRIPTS_DIR/emit_mlir.py" "$KERNEL" "$WORK/$KERNEL.mlir"
  if ! grep -q MLIR_OK "$LOG"; then emit_row import-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi

  echo "### scalehls-opt + translate"
  scalehls-opt "$WORK/$KERNEL.mlir" -scaleflow-pytorch-pipeline="top-func=forward" 2>"$WORK/opt.err" \
    | scalehls-translate -scalehls-emit-hlscpp > "$WORK/src/$KERNEL.cpp" 2>>"$WORK/opt.err" || true
  if [ ! -s "$WORK/src/$KERNEL.cpp" ]; then
    tail -20 "$WORK/opt.err"; emit_row opt-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  echo "### merge split accumulator port (cosim-safe; gemm/matmul only)"
  python "$SCRIPTS_DIR/merge_accum_port.py" "$WORK/src/$KERNEL.cpp" "$WORK/src" || true
  TOP="$(grep -oE "^void [A-Za-z_][A-Za-z0-9_]*\(" "$WORK/src/$KERNEL.cpp" | tail -1 | sed -E 's/^void (\w+)\(/\1/')"
  echo "emitted top: $TOP"

  echo "### testbench"
  python "$SCRIPTS_DIR/gen_tb.py" "$KERNEL" "$WORK/src/$KERNEL.cpp" "$WORK/src" "$WORK/src/${KERNEL}_tb.cpp" || true

  # syn (--no-cosim) -> csimsyn so the testbench still runs a functional check
  VTASK="$TASK"; [ "$TASK" = syn ] && VTASK=csimsyn
  echo "### Vitis (task=$VTASK)"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash "$EXP_ROOT/common/vitis/run_hls.sh" "$WORK" "$VTASK" || true
  # If csim aborted the run before csynth (auto-testbench can't map weight-
  # externalized kernels), fall back to csynth-only so QoR is still collected.
  if [ ! -f "$WORK/reports/${TOP}_csynth.rpt" ] && grep -q "CSIM_FAIL\|CSim failed" "$LOG"; then
    echo "### csim failed -> csynth-only fallback for QoR"
    HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
      bash "$EXP_ROOT/common/vitis/run_hls.sh" "$WORK" syn || true
  fi

  RPT="$WORK/reports/${TOP}_csynth.rpt"
  if [ -f "$RPT" ]; then
    cp -f "$RPT" "$LOGDIR/"; cp -f "$WORK/src/$KERNEL.cpp" "$LOGDIR/" 2>/dev/null || true
    STATUS=ok
    grep -q "CSIM_FAIL" "$LOG" && STATUS=csim-fail
    grep -qi "co-simulation finished: FAIL" "$LOG" && STATUS=cosim-fail
  else
    if grep -q "CSIM_FAIL" "$LOG"; then STATUS=csim-fail; else STATUS=syn-fail; fi
  fi
  emit_row "$STATUS" "$FW" "$KERNEL" "$LOG" "$RPT"
} 2>&1 | tee -a "$LOG"
