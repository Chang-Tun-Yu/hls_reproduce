#!/usr/bin/env bash
# Run one (framework, kernel) cell end-to-end and write its summary row.
#   bash run.sh <framework> <kernel> [--no-cosim]
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
source "$SCRIPTS_DIR/lib.sh"

FW="${1:?usage: run.sh <framework> <kernel> [--no-cosim]}"
KERNEL="${2:?usage: run.sh <framework> <kernel> [--no-cosim]}"
TASK=toCosim
[ "${3:-}" = "--no-cosim" ] && TASK=syn

ADAPTER="$SCRIPTS_DIR/adapters/$FW.sh"
[ -f "$ADAPTER" ] || { echo "ERROR: no adapter for framework '$FW'"; exit 2; }
echo "===== $FW / $KERNEL (task=$TASK) ====="
bash "$ADAPTER" "$KERNEL" "$TASK"
