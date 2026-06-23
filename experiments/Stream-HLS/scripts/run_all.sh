#!/usr/bin/env bash
# Run every kernel in manifest.tsv through Stream-HLS and print the summary table.
#   bash run_all.sh [--no-syn]
# Requires: cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
set -uo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
EXP_ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
NOSYN="${1:-}"

while read -r k; do
  [ -z "$k" ] && continue
  echo "===================== $k ====================="
  bash "$SCRIPT_DIR/run_kernel.sh" "$k" $NOSYN || true
done < "$SCRIPT_DIR/manifest.tsv"

python "$SCRIPT_DIR/collate.py"
echo
column -t -s, "$EXP_ROOT/summary.csv"
