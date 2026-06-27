#!/usr/bin/env bash
# Run the full kernel × framework matrix, then collate the combined summary.
#   bash run_all.sh [--no-cosim] [--frameworks "a b c"]
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
source "$SCRIPTS_DIR/lib.sh"

NOCOSIM=""; FRAMEWORKS="streamhls scalehls hida allo"
while [ $# -gt 0 ]; do
  case "$1" in
    --no-cosim) NOCOSIM="--no-cosim" ;;
    --frameworks) FRAMEWORKS="$2"; shift ;;
  esac; shift
done

mapfile -t KERNELS < "$SCRIPTS_DIR/manifest.tsv"
for fw in $FRAMEWORKS; do
  for k in "${KERNELS[@]}"; do
    [ -z "$k" ] && continue
    bash "$SCRIPTS_DIR/run.sh" "$fw" "$k" $NOCOSIM || true
  done
done
python3 "$SCRIPTS_DIR/collate.py"
echo; column -t -s, "$EXP_ROOT/summary.csv"
