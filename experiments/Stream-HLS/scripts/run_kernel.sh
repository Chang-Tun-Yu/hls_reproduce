#!/usr/bin/env bash
# Run one kernel through Stream-HLS end-to-end and record its landing status.
#   bash run_kernel.sh <kernel> [--no-syn]
# Requires the Stream-HLS env to be sourced first:
#   cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
set -uo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
EXP_ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
REPO_ROOT=$(cd "$EXP_ROOT/../.." && pwd)
SHLS_EX="$REPO_ROOT/Stream-HLS/examples"
KDIR_SHLS="$SHLS_EX/pymodels/kernels"

KERNEL="${1:?usage: run_kernel.sh <kernel> [--no-syn]}"
DO_SYN=1
[ "${2:-}" = "--no-syn" ] && DO_SYN=0

KSRC="$EXP_ROOT/$KERNEL/src"
KREPORTS="$EXP_ROOT/$KERNEL/reports"
KART="$EXP_ROOT/$KERNEL/builded_artifact"
mkdir -p "$KREPORTS" "$KART"

if ! command -v streamhls-opt >/dev/null || ! command -v ampl >/dev/null; then
  echo "ERROR: Stream-HLS env not active. Run: cd $REPO_ROOT && source env/streamhls.sh" >&2
  exit 2
fi

finish () {  # finish <status>
  local status="$1"
  local sumcsv="$SHLS_EX/designs/hls_summary.csv"
  local row=""
  if [ -f "$sumcsv" ]; then
    row=$(grep -E "^designs/kernels/opt5/${KERNEL}_[0-9]+/${KERNEL}/hls," "$sumcsv" | head -1)
  fi
  if [ -z "$row" ]; then
    # 25-field placeholder matching parse_report FIELDS: empty design, kernel
    # name, then 23 empty fields (total 25 -> 26 columns once status is prepended).
    row=",${KERNEL}$(printf ',%.0s' $(seq 1 23))"
  fi
  echo "${status},${row}" > "$KREPORTS/qor_row.csv"
  python "$SCRIPT_DIR/collate.py" >/dev/null
  echo "[run_kernel] $KERNEL -> status=$status"
  exit 0
}

# 1. bridge check (module == original)
echo "### bridge-check: $KERNEL"
python "$SCRIPT_DIR/bridge_check.py" "$KERNEL" || finish "bridge-fail"

# 2. paste pymodel into Stream-HLS
mkdir -p "$KDIR_SHLS"
cp "$KSRC/$KERNEL.py" "$KDIR_SHLS/$KERNEL.py"

# 3. generate + csim (inside Stream-HLS)
cd "$SHLS_EX"
echo "### generate+csim: $KERNEL"
python run_streamhls.py -b kernels -k "$KERNEL" -O5 2>&1 | tee "$KREPORTS/generate.log"
DDIR=$(ls -d designs/kernels/opt5/${KERNEL}_*/${KERNEL} 2>/dev/null | head -1)

[ -n "$DDIR" ] && [ -f "$DDIR/mlir/input/${KERNEL}.mlir" ] || finish "lower-fail"
[ -f "$DDIR/hls/src/${KERNEL}.cpp" ] || finish "sched-fail"
grep -q "Success!" "$KREPORTS/generate.log" || finish "csim-fail"

# 4. synthesize (Vitis HLS via make / vitis-run)
STATUS="ok"
if [ "$DO_SYN" = "1" ]; then
  echo "### syn: $KERNEL"
  make ${HLS_PART:+PART=$HLS_PART} ${HLS_PERIOD:+PERIOD=$HLS_PERIOD} syn DESIGN="kernels/opt5/${KERNEL}_" || true
  make summary || true
  [ -f "$DDIR/hls/reports/forward_csynth.rpt" ] || STATUS="syn-fail"
fi

# 5. collect artifacts + curated reports
echo "### collect: $KERNEL"
cp -f "$DDIR/hls/src/${KERNEL}.cpp" "$KREPORTS/" 2>/dev/null || true
cp -f "$DDIR/hls/reports/forward_csynth.rpt" "$KREPORTS/" 2>/dev/null || true
rsync -a --delete \
  --exclude="hls/hls_${KERNEL}/" --exclude="hls/data/*.bin" --exclude="hls/*.bin" \
  "$DDIR/" "$KART/"

finish "$STATUS"
