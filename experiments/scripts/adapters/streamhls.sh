#!/usr/bin/env bash
# streamhls adapter: pymodel -> Stream-HLS (torch-mlir + AMPL/Gurobi) -> HLS -> Vitis.
#   bash adapters/streamhls.sh <kernel> <task>   task: toCosim|syn
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"
source "$SCRIPTS_DIR/lib.sh"
KERNEL="${1:?kernel}"; TASK="${2:-toCosim}"
FW=streamhls
LOGDIR="$EXP_ROOT/reports/$FW/$KERNEL"; mkdir -p "$LOGDIR"
LOG="$LOGDIR/run.log"; : > "$LOG"

KSRC="$EXP_ROOT/kernels/$KERNEL/src/$KERNEL.py"
EXAMPLES="$REPO_ROOT/Stream-HLS/examples"
KDIR="$EXAMPLES/pymodels/kernels"
ART="$EXP_ROOT/builded_artifact/$FW/$KERNEL"

{
  source "$REPO_ROOT/env/streamhls.sh"
  command -v streamhls-opt >/dev/null && command -v ampl >/dev/null \
    || { echo "ERROR: streamhls env not active"; exit 3; }

  echo "### bridge-check"
  python "$SCRIPTS_DIR/bridge_check.py" "$KERNEL" || { emit_row bridge-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; }

  mkdir -p "$KDIR"; cp "$KSRC" "$KDIR/$KERNEL.py"
  cd "$EXAMPLES"
  echo "### generate+csim"
  python run_streamhls.py -b kernels -k "$KERNEL" -O5 || true
  DDIR="$(ls -d designs/kernels/opt5/${KERNEL}_*/${KERNEL} 2>/dev/null | head -1)"

  if [ -z "$DDIR" ] || [ ! -f "$DDIR/mlir/input/${KERNEL}.mlir" ]; then
    emit_row import-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  if [ ! -f "$DDIR/hls/src/${KERNEL}.cpp" ]; then
    emit_row opt-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  if ! grep -qx "Success!" "$LOG"; then
    emit_row csim-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi

  echo "### syn (task=$TASK)"
  export PRJ_PATH="$EXAMPLES/$DDIR/hls"
  HLS_TOP=forward HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash scripts/run_hls.sh "$DDIR/hls" "$TASK" || true

  RPT="$EXAMPLES/$DDIR/hls/reports/forward_csynth.rpt"
  echo "RPT=$RPT"
} 2>&1 | tee -a "$LOG"

# collect outside the subshell so paths are stable
DDIR="$(ls -d "$EXAMPLES"/designs/kernels/opt5/${KERNEL}_*/${KERNEL} 2>/dev/null | head -1)"
RPT="$DDIR/hls/reports/forward_csynth.rpt"
if [ -f "$RPT" ]; then
  cp -f "$RPT" "$LOGDIR/forward_csynth.rpt"
  cp -f "$DDIR/hls/src/${KERNEL}.cpp" "$LOGDIR/" 2>/dev/null || true
  mkdir -p "$ART"
  rsync -a --delete --exclude="hls/hls_${KERNEL}/" --exclude="*.bin" "$DDIR/" "$ART/" 2>/dev/null || true
  STATUS=ok
  grep -qi "co-simulation finished: FAIL" "$LOG" && STATUS=cosim-fail
else
  STATUS=syn-fail
fi
emit_row "$STATUS" "$FW" "$KERNEL" "$LOG" "$LOGDIR/forward_csynth.rpt"
