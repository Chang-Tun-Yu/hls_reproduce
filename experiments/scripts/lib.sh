#!/usr/bin/env bash
# Shared helpers for the experiments harness.
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
EXP_ROOT="$( cd "$SCRIPTS_DIR/.." && pwd )"
REPO_ROOT="$( cd "$EXP_ROOT/.." && pwd )"
export SCRIPTS_DIR EXP_ROOT REPO_ROOT
PART="xcvu47p-fsvh2892-2-e"
CLOCK_NS="4.0"
VITIS_RUN="/opt/Xilinx/2025.2/Vitis/bin/vitis-run"
export PART CLOCK_NS VITIS_RUN

SUMMARY_HEADER="status,framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM,URAM"

# emit_row <status> <fw> <kernel> <logfile> <rptfile>
# Determines csim/cosim PASS/FAIL/NA from the log, QoR from the rpt, writes
# experiments/reports/<fw>/<kernel>/row.csv (one schema line).
emit_row() {
  local status="$1" fw="$2" kernel="$3" log="$4" rpt="$5"
  local csim cosim qor
  if grep -q "CSim done with 0 errors" "$log" 2>/dev/null \
     || { grep -q "Running csim for" "$log" 2>/dev/null && grep -qx "Success!" "$log" 2>/dev/null; } \
     || grep -q "CSIM_PASS" "$log" 2>/dev/null; then csim=PASS
  elif grep -qiE "csim.*(fail|error)|CSIM_FAIL" "$log" 2>/dev/null; then csim=FAIL; else csim=NA; fi
  if grep -q "co-simulation finished: PASS" "$log" 2>/dev/null; then cosim=PASS
  elif grep -qi "co-simulation finished: FAIL" "$log" 2>/dev/null; then cosim=FAIL; else cosim=NA; fi
  if grep -q "cannot open file" "$log" 2>/dev/null; then
    [ "$csim" = PASS ] && csim=FAIL
    [ "$cosim" = PASS ] && cosim=FAIL
  fi
  if [ -n "$rpt" ] && [ -f "$rpt" ]; then
    qor="$(python3 "$SCRIPTS_DIR/parse_qor.py" "$rpt")"
  else
    qor="NA,NA,NA,NA,NA,NA,NA"
  fi
  local out="$EXP_ROOT/reports/$fw/$kernel"
  mkdir -p "$out"
  echo "${status},${fw},${kernel},${PART},${CLOCK_NS},${csim},${cosim},${qor}" > "$out/row.csv"
  echo "[harness] row: ${status},${fw},${kernel},...,${csim},${cosim},${qor}"
}
