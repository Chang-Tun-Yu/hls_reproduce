#!/usr/bin/env bash
# Shared helpers for reproduce/<framework>.sh scripts.
set -euo pipefail
RDIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
ROOT="$( cd "$RDIR/.." && pwd )"
export RDIR ROOT
PART="xcvu47p-fsvh2892-2-e"
CLOCK_NS="4.0"
VITIS_RUN="/opt/Xilinx/2025.2/Vitis/bin/vitis-run"
export PART CLOCK_NS VITIS_RUN
mkdir -p "$RDIR/logs" "$RDIR/results" "$RDIR/work"

SUMMARY="$RDIR/results/summary.csv"
SUMMARY_HEADER="framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM"

# qor_row <fw> <kernel> <part> <clock_ns> <logfile> <rptfile>
# greps the log for csim/cosim PASS, parses QoR from the rpt, upserts a row.
qor_row() {
  local fw="$1" kernel="$2" part="$3" clk="$4" log="$5" rpt="$6"
  local csim cosim qor
  # csim PASS = Vitis csim_design clean, OR the framework's native g++ csim ("Running csim ... Success!")
  if grep -q "CSim done with 0 errors" "$log" \
     || { grep -q "Running csim for" "$log" && grep -qx "Success!" "$log"; }; then csim=PASS
  elif grep -qiE "csim.*(fail|error)" "$log"; then csim=FAIL; else csim=NA; fi
  if grep -q "co-simulation finished: PASS" "$log"; then cosim=PASS
  elif grep -qi "co-simulation finished: FAIL" "$log"; then cosim=FAIL; else cosim=NA; fi
  # Guard against false passes: if the testbench couldn't open its golden data files,
  # inputs/outputs are zero and any "PASS" is meaningless -> downgrade.
  if grep -q "cannot open file" "$log"; then
    [ "$csim" = PASS ] && csim=FAIL
    [ "$cosim" = PASS ] && cosim=FAIL
  fi
  if [ -f "$rpt" ]; then qor="$(python3 "$RDIR/parse_qor.py" "$rpt")"; else qor="NA,NA,NA,NA,NA,NA"; fi
  [ -f "$SUMMARY" ] || echo "$SUMMARY_HEADER" > "$SUMMARY"
  grep -v "^${fw}," "$SUMMARY" > "$SUMMARY.tmp" 2>/dev/null || echo "$SUMMARY_HEADER" > "$SUMMARY.tmp"
  echo "${fw},${kernel},${part},${clk},${csim},${cosim},${qor}" >> "$SUMMARY.tmp"
  mv "$SUMMARY.tmp" "$SUMMARY"
  echo "[reproduce] summary row: ${fw},${kernel},${part},${clk},${csim},${cosim},${qor}"
}
