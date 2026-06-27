# `reproduce/` Folder Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A top-level `reproduce/` folder with one bash script per framework (`streamhls.sh`, `allo.sh`, `scalehls.sh`, `hida.sh`) that reproduces that framework's **gemm** end-to-end (generate → csim → csynth → cosim) and captures the log + QoR into `reproduce/`.

**Architecture:** Each script is self-contained: it sources the framework's `env/<fw>.sh`, runs the framework's NATIVE generate flow into `reproduce/work/<fw>/`, drives Vitis HLS (csim+csynth+cosim) — scalehls/HIDA via the shared `experiments/common/vitis/run_hls.sh`, allo via its own generated `run.tcl`, Stream-HLS via its own `examples/scripts/run_hls.sh` — then writes `logs/<fw>.log`, copies the csynth `.rpt` to `results/`, and appends a parsed row to `results/summary.csv`. Shared bash helpers live in `reproduce/lib.sh`; QoR parsing in `reproduce/parse_qor.py`.

**Tech Stack:** bash, Vitis HLS 2025.2 via `vitis-run --mode hls`, conda envs (`scalehls`/`hida`/`allo`/`streamhls`), Python 3 (stdlib only for the parser).

## Global Constraints

- **Part / clock:** `xcvu47p-fsvh2892-2-e` @ `4.0` ns (250 MHz) for all four.
- **Stages:** generate → csim → csynth → cosim, every script.
- **Repo root:** `/home/ubuntu/research/hls_reproduce` (referred to as `$ROOT`).
- **No `vitis_hls` binary** — always `vitis-run --mode hls`. Binary: `/opt/Xilinx/2025.2/Vitis/bin/vitis-run`.
- **`experiments/common/vitis/{run_hls.sh,hls.tcl}` STAYS** and is reused by `scalehls.sh`/`hida.sh` (flow target defaults to `vivado`).
- **`experiments/{scalehls,hida,allo}` are DELETED**; their gemm-specific inputs move to `reproduce/src/`. `experiments/` keeps only `Stream-HLS/` and `common/`.
- **Emit flag:** scalehls/HIDA emit with `-scalehls-emit-hlscpp -emit-vitis-directives`.
- **gemm everywhere**; this reproduces each framework's own flow, not the papers' numbers.
- **Committed vs gitignored:** commit `reproduce/{*.sh,lib.sh,parse_qor.py,src/,results/}`; gitignore `reproduce/{work/,logs/}`.
- Commit after each task. Trailer: `Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>`.

## File Structure

```
reproduce/
  lib.sh                       # shared helpers: paths, PART/CLOCK, qor_row()
  parse_qor.py                 # csynth .rpt -> "latency,II,LUT,FF,DSP,BRAM"
  streamhls.sh  allo.sh  scalehls.sh  hida.sh
  src/
    allo_gen_gemm.py           # migrated+generalized from experiments/allo/gemm/gen_gemm.py
    allo_host.cpp              # migrated from experiments/allo/gemm/host.cpp
    scalehls_hida_gemm_tb.cpp  # migrated from experiments/scalehls/gemm/hls/src/gemm_tb.cpp
  work/                        # GITIGNORED: generated designs + Vitis work dirs
  logs/                        # GITIGNORED: <fw>.log
  results/                     # COMMITTED: <fw>_gemm_csynth.rpt + summary.csv
  .gitignore
```

---

## Task 1: Scaffold `reproduce/` + migrate inputs + QoR parser

**Files:**
- Create: `reproduce/.gitignore`, `reproduce/lib.sh`, `reproduce/parse_qor.py`, `reproduce/results/summary.csv`
- Move: `experiments/allo/gemm/gen_gemm.py` → `reproduce/src/allo_gen_gemm.py` (then edit), `experiments/allo/gemm/host.cpp` → `reproduce/src/allo_host.cpp`, `experiments/scalehls/gemm/hls/src/gemm_tb.cpp` → `reproduce/src/scalehls_hida_gemm_tb.cpp`
- Delete: `experiments/scalehls/`, `experiments/hida/`, `experiments/allo/`

**Interfaces:**
- Produces: `reproduce/lib.sh` exposing env vars `PART`, `CLOCK_NS`, `VITIS_RUN`, `RDIR` (the reproduce dir), `ROOT`, and function `qor_row <fw> <kernel> <part> <clock_ns> <logfile> <rptfile>` (greps log for csim/cosim PASS, runs `parse_qor.py`, upserts a row in `results/summary.csv`).
- Produces: `parse_qor.py <rpt>` → prints `latency,II,LUT,FF,DSP,BRAM` (or `NA,NA,NA,NA,NA,NA`).
- Produces: `reproduce/src/allo_gen_gemm.py` reading the output project dir from `$ALLO_PRJ` (default `./prj`).

- [ ] **Step 1: Create `reproduce/.gitignore`**

```
work/
logs/
```

- [ ] **Step 2: Create `reproduce/parse_qor.py`**

```python
#!/usr/bin/env python3
# Parse a Vitis HLS csynth .rpt into a single CSV fragment:
#   latency_cycles,II,LUT,FF,DSP,BRAM
# Prints NA for any field not found. stdlib only.
import re, sys

def main():
    if len(sys.argv) != 2:
        print("NA,NA,NA,NA,NA,NA"); return
    try:
        text = open(sys.argv[1]).read()
    except OSError:
        print("NA,NA,NA,NA,NA,NA"); return
    latency = ii = "NA"
    # Latency summary row, e.g.:
    # |     1300|     1300|  5.200 us|  5.200 us|  1303|  1303|  loop ...|
    m = re.search(r"\|\s*(\d+)\|\s*(\d+)\|\s*[\d.]+ us\|\s*[\d.]+ us\|\s*(\d+)\|\s*(\d+)\|", text)
    if m:
        latency, ii = m.group(2), m.group(4)   # use max latency, max interval
    bram = dsp = ff = lut = "NA"
    # Utilization "Total" row: |Total | BRAM_18K | DSP | FF | LUT | URAM |
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("|Total"):
            cols = [c.strip() for c in s.strip("|").split("|")]
            # cols = ['Total', BRAM, DSP, FF, LUT, URAM]
            if len(cols) >= 5:
                bram, dsp, ff, lut = cols[1], cols[2], cols[3], cols[4]
            break
    print(f"{latency},{ii},{lut},{ff},{dsp},{bram}")

if __name__ == "__main__":
    main()
```

- [ ] **Step 3: Verify the parser on an EXISTING report (before deleting experiments/)**

Run: `python3 reproduce/parse_qor.py experiments/scalehls/gemm/hls/reports/test_gemm_csynth.rpt`
Expected: a line like `1300,1303,27382,51751,211,0` (latency,II,LUT,FF,DSP,BRAM — non-NA numbers).

- [ ] **Step 4: Create `reproduce/lib.sh`**

```bash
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
  if grep -q "CSim done with 0 errors" "$log"; then csim=PASS
  elif grep -qiE "csim.*(fail|error)" "$log"; then csim=FAIL; else csim=NA; fi
  if grep -q "co-simulation finished: PASS" "$log"; then cosim=PASS
  elif grep -qi "co-simulation finished: FAIL" "$log"; then cosim=FAIL; else cosim=NA; fi
  if [ -f "$rpt" ]; then qor="$(python3 "$RDIR/parse_qor.py" "$rpt")"; else qor="NA,NA,NA,NA,NA,NA"; fi
  [ -f "$SUMMARY" ] || echo "$SUMMARY_HEADER" > "$SUMMARY"
  grep -v "^${fw}," "$SUMMARY" > "$SUMMARY.tmp" 2>/dev/null || echo "$SUMMARY_HEADER" > "$SUMMARY.tmp"
  echo "${fw},${kernel},${part},${clk},${csim},${cosim},${qor}" >> "$SUMMARY.tmp"
  mv "$SUMMARY.tmp" "$SUMMARY"
  echo "[reproduce] summary row: ${fw},${kernel},${part},${clk},${csim},${cosim},${qor}"
}
```

- [ ] **Step 5: Seed `reproduce/results/summary.csv` with the header**

```
framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM
```

- [ ] **Step 6: Migrate the gemm inputs into `reproduce/src/`**

Run:
```bash
cd $ROOT
mkdir -p reproduce/src
git mv experiments/allo/gemm/gen_gemm.py reproduce/src/allo_gen_gemm.py
git mv experiments/allo/gemm/host.cpp     reproduce/src/allo_host.cpp
git mv experiments/scalehls/gemm/hls/src/gemm_tb.cpp reproduce/src/scalehls_hida_gemm_tb.cpp
```
Expected: three files now under `reproduce/src/`.

- [ ] **Step 7: Generalize `allo_gen_gemm.py` to take the project dir from `$ALLO_PRJ`**

In `reproduce/src/allo_gen_gemm.py`, replace the line:
```python
prj = os.path.join(os.path.dirname(os.path.abspath(__file__)), "prj")
```
with:
```python
prj = os.environ.get("ALLO_PRJ", os.path.join(os.path.dirname(os.path.abspath(__file__)), "prj"))
```

- [ ] **Step 8: Delete the now-empty experiments gemm trees**

Run:
```bash
cd $ROOT
git rm -r experiments/scalehls experiments/hida experiments/allo 2>/dev/null; rm -rf experiments/scalehls experiments/hida experiments/allo
ls experiments    # expect: Stream-HLS  common
```
Expected: `experiments/` contains only `Stream-HLS` and `common`.

- [ ] **Step 9: Commit**

```bash
cd $ROOT
chmod +x reproduce/parse_qor.py
git add reproduce experiments
git commit -m "reproduce: scaffold (lib.sh, parse_qor.py, src/) + migrate gemm inputs out of experiments/

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 2: `reproduce/allo.sh` (template — do first)

**Files:**
- Create: `reproduce/allo.sh`

**Interfaces:**
- Consumes: `lib.sh` (`qor_row`, `PART`, `RDIR`, `ROOT`, `VITIS_RUN`), `src/allo_gen_gemm.py` (reads `$ALLO_PRJ`, arg1=mode), `src/allo_host.cpp`, `env/allo.sh`.
- Produces: `logs/allo.log`, `results/allo_gemm_csynth.rpt`, a `summary.csv` row `allo,gemm,...`.

- [ ] **Step 1: Write `reproduce/allo.sh`**

```bash
#!/usr/bin/env bash
# Reproduce allo's gemm end-to-end (gen -> csim -> csynth -> cosim) via allo's
# OWN run.tcl driven by vitis-run. Usage: bash reproduce/allo.sh
set -euo pipefail
source "$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )/lib.sh"
FW=allo; KERNEL=gemm
LOG="$RDIR/logs/$FW.log"; : > "$LOG"
WORK="$RDIR/work/$FW/gemm"; rm -rf "$WORK"; mkdir -p "$WORK"
PRJ="$WORK/prj"

{
  echo "== reproduce $FW gemm =="
  source "$ROOT/env/allo.sh"
  # generate allo's project (run.tcl + kernel.cpp) with all stages; run from a
  # neutral cwd so the ./allo submodule dir doesn't shadow the installed package.
  ( cd "$WORK" && ALLO_PRJ="$PRJ" python "$RDIR/src/allo_gen_gemm.py" "csim|csyn|cosim" )
  cp "$RDIR/src/allo_host.cpp" "$PRJ/host.cpp"
  # part is already rewritten to $PART by allo_gen_gemm.py; drive allo's run.tcl
  ( cd "$PRJ" && "$VITIS_RUN" --mode hls --tcl run.tcl )
} 2>&1 | tee -a "$LOG"

RPT="$PRJ/out.prj/solution1/syn/report/${KERNEL}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
```

- [ ] **Step 2: Run it**

Run: `cd $ROOT && bash reproduce/allo.sh`
Expected: log shows `CSim done with 0 errors`, `Finished Command csynth_design`, `C/RTL co-simulation finished: PASS`; ends with `[reproduce] summary row: allo,gemm,...PASS,PASS,<nums>`.

- [ ] **Step 3: Verify artifacts**

Run: `ls reproduce/results/allo_gemm_csynth.rpt && grep '^allo,' reproduce/results/summary.csv`
Expected: report exists; one `allo,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,PASS,<latency>,<II>,<LUT>,<FF>,<DSP>,<BRAM>` row.

- [ ] **Step 4: Commit**

```bash
cd $ROOT && chmod +x reproduce/allo.sh
git add reproduce/allo.sh reproduce/results/allo_gemm_csynth.rpt reproduce/results/summary.csv
git commit -m "reproduce: allo.sh (gemm gen+csim+csynth+cosim via native run.tcl)

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 3: `reproduce/scalehls.sh`

**Files:**
- Create: `reproduce/scalehls.sh`

**Interfaces:**
- Consumes: `lib.sh`, `src/scalehls_hida_gemm_tb.cpp`, `experiments/common/vitis/run_hls.sh`, `env/scalehls.sh`, `scalehls/samples/polybench/gemm/test_gemm.c`, `scalehls/samples/polybench/config.json`.
- Produces: `logs/scalehls.log`, `results/scalehls_gemm_csynth.rpt`, `summary.csv` row `scalehls,gemm,...`.

- [ ] **Step 1: Write `reproduce/scalehls.sh`**

```bash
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
```

- [ ] **Step 2: Run it**

Run: `cd $ROOT && bash reproduce/scalehls.sh`
Expected: `CSim done with 0 errors`, `Finished Command csynth_design`, `C/RTL co-simulation finished: PASS`; summary row `scalehls,gemm,...,PASS,PASS,...`.

- [ ] **Step 3: Verify artifacts**

Run: `ls reproduce/results/scalehls_gemm_csynth.rpt && grep '^scalehls,' reproduce/results/summary.csv`
Expected: report exists; one `scalehls,gemm,...,PASS,PASS,<nums>` row.

- [ ] **Step 4: Commit**

```bash
cd $ROOT && chmod +x reproduce/scalehls.sh
git add reproduce/scalehls.sh reproduce/results/scalehls_gemm_csynth.rpt reproduce/results/summary.csv
git commit -m "reproduce: scalehls.sh (gemm gen+csim+csynth+cosim)

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 4: `reproduce/hida.sh`

**Files:**
- Create: `reproduce/hida.sh`

**Interfaces:**
- Consumes: `lib.sh`, `src/scalehls_hida_gemm_tb.cpp`, `experiments/common/vitis/run_hls.sh`, `env/hida.sh`, `scalehls/samples/polybench/gemm/test_gemm.c` + `config.json` (HIDA ships no gemm sample, so it borrows scalehls's C source — same as the env-validation milestone).
- Produces: `logs/hida.log`, `results/hida_gemm_csynth.rpt`, `summary.csv` row `hida,gemm,...`.

- [ ] **Step 1: Write `reproduce/hida.sh`**

```bash
#!/usr/bin/env bash
# Reproduce ScaleHLS-HIDA gemm end-to-end (gen -> csim -> csynth -> cosim).
# HIDA ships no gemm polybench sample, so it borrows scalehls's test_gemm.c.
# Usage: bash reproduce/hida.sh
set -euo pipefail
source "$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )/lib.sh"
FW=hida; KERNEL=gemm; TOP=test_gemm
LOG="$RDIR/logs/$FW.log"; : > "$LOG"
WORK="$RDIR/work/$FW/gemm/hls"; rm -rf "$RDIR/work/$FW"; mkdir -p "$WORK/src"
SAMP="$ROOT/scalehls/samples/polybench"

{
  echo "== reproduce $FW gemm =="
  source "$ROOT/env/hida.sh"
  cgeist "$SAMP/gemm/test_gemm.c" -function=test_gemm -S -memref-fullrank -raise-scf-to-affine > "$WORK/test_gemm.mlir"
  scalehls-opt "$WORK/test_gemm.mlir" \
    -hida-cpp-pipeline="top-func=test_gemm loop-tile-size=8 loop-unroll-factor=4" \
    | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives > "$WORK/src/gemm.cpp"
  cp "$RDIR/src/scalehls_hida_gemm_tb.cpp" "$WORK/src/gemm_tb.cpp"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash "$ROOT/experiments/common/vitis/run_hls.sh" "$WORK" toCosim
} 2>&1 | tee -a "$LOG"

RPT="$WORK/reports/${TOP}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
```

- [ ] **Step 2: Run it**

Run: `cd $ROOT && bash reproduce/hida.sh`
Expected: `CSim done with 0 errors`, `Finished Command csynth_design`, `C/RTL co-simulation finished: PASS`; summary row `hida,gemm,...,PASS,PASS,...`.

- [ ] **Step 3: Verify + commit**

Run: `grep '^hida,' reproduce/results/summary.csv`
Expected: one `hida,gemm,...,PASS,PASS,<nums>` row.

```bash
cd $ROOT && chmod +x reproduce/hida.sh
git add reproduce/hida.sh reproduce/results/hida_gemm_csynth.rpt reproduce/results/summary.csv
git commit -m "reproduce: hida.sh (gemm gen+csim+csynth+cosim, hida-cpp-pipeline)

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 5: `reproduce/streamhls.sh` (highest risk — verify csynth/cosim)

**Files:**
- Create: `reproduce/streamhls.sh`

**Interfaces:**
- Consumes: `lib.sh`, `env/streamhls.sh`, `Stream-HLS/examples/run_streamhls.py`, `Stream-HLS/examples/scripts/run_hls.sh` (Stream-HLS's OWN driver; top func `forward`).
- Produces: `logs/streamhls.log`, `results/streamhls_gemm_csynth.rpt`, `summary.csv` row `streamhls,gemm,...`.

- [ ] **Step 1: Discover the generated design path + top function (one-time recon)**

Run:
```bash
cd $ROOT && source env/streamhls.sh
cd Stream-HLS/examples && python run_streamhls.py -b polybench -k gemm -O5 2>&1 | tail -5
find designs/polybench -type d -name hls | grep gemm
grep -n "HLS_TOP" scripts/run_hls.sh | head -1
```
Expected: a design dir like `designs/polybench/opt5/gemm_9024/gemm/hls`; `run_hls.sh` default `HLS_TOP=forward`. Record the exact `hls` dir glob and confirm the top is `forward`.

- [ ] **Step 2: Write `reproduce/streamhls.sh`**

```bash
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
  python run_streamhls.py -b polybench -k gemm -O5
  HLS_DIR="$(find designs/polybench -type d -path '*gemm*/gemm/hls' | head -1)"
  echo "design hls dir: $HLS_DIR"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash scripts/run_hls.sh "$HLS_DIR" toCosim
  echo "ABS_HLS_DIR=$EXAMPLES/$HLS_DIR"
} 2>&1 | tee -a "$LOG"

HLS_DIR_ABS="$(grep '^ABS_HLS_DIR=' "$LOG" | tail -1 | cut -d= -f2)"
RPT="$HLS_DIR_ABS/reports/${TOP}_csynth.rpt"
cp -f "$RPT" "$RDIR/results/${FW}_gemm_csynth.rpt"
qor_row "$FW" "$KERNEL" "$PART" "$CLOCK_NS" "$LOG" "$RDIR/results/${FW}_gemm_csynth.rpt"
echo "[reproduce] $FW done -> logs/$FW.log, results/${FW}_gemm_csynth.rpt"
```

- [ ] **Step 3: Run it**

Run: `cd $ROOT && bash reproduce/streamhls.sh`
Expected: `CSim done with 0 errors`, `Finished Command csynth_design`, `C/RTL co-simulation finished: PASS`; summary row `streamhls,gemm,...`.

> **Risk handling (csynth/cosim was unverified for Stream-HLS):**
> - If `run_hls.sh ... toCosim` fails at csynth on an `s_axilite` bundle error like scalehls hit, retry with the vivado flow target: `HLS_FLOW=vivado` is NOT supported by Stream-HLS's tcl, so instead edit the copied design's `hls.tcl` `-flow_target vitis` → `vivado`, or fall back to `syn` only and set cosim=NA. Record the outcome.
> - If cosim fails but csynth passes, keep the csynth report and let `qor_row` record `cosim=NA`/`FAIL` (the script still completes; QoR is captured). Note it in the log.
> - If `run_streamhls.py` fails on the AMPL license, confirm the license is current (env spec notes expiry) before debugging further.

- [ ] **Step 4: Verify + commit**

Run: `grep '^streamhls,' reproduce/results/summary.csv`
Expected: one `streamhls,gemm,...` row (csim PASS; cosim PASS or NA per risk handling).

```bash
cd $ROOT && chmod +x reproduce/streamhls.sh
git add reproduce/streamhls.sh reproduce/results/streamhls_gemm_csynth.rpt reproduce/results/summary.csv
git commit -m "reproduce: streamhls.sh (gemm via run_streamhls.py + native run_hls.sh)

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 6: `docs/how-to-reproduce.md` + delete old how-to-run

**Files:**
- Create: `docs/how-to-reproduce.md`
- Delete: `docs/Stream-HLS/how-to-run.md`

**Interfaces:**
- Consumes: the four scripts + `results/summary.csv` from Tasks 2–5.

- [ ] **Step 1: Write `docs/how-to-reproduce.md`**

Content must include:
- One-liner intro: each `bash reproduce/<fw>.sh` reproduces that framework's gemm end-to-end (generate → csim → csynth → cosim) on `xcvu47p-fsvh2892-2-e` @ 4.0 ns (250 MHz), via the framework's own flow — not the papers' exact numbers.
- Prerequisites: the per-framework conda envs + LLVM builds are already set up (point to `docs/superpowers/specs/2026-06-22-streamhls-reproduction-design.md` and `2026-06-25-scalehls-hida-allo-environment-design.md`); AMPL/Gurobi license valid for streamhls.
- The four commands:
  ```bash
  bash reproduce/streamhls.sh
  bash reproduce/allo.sh
  bash reproduce/scalehls.sh
  bash reproduce/hida.sh
  ```
- Outputs table: `reproduce/logs/<fw>.log` (full run), `reproduce/results/<fw>_gemm_csynth.rpt` (raw QoR), `reproduce/results/summary.csv` (one row/framework: `framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM`).
- Note: per-framework flow specifics — scalehls/HIDA use `experiments/common/vitis/run_hls.sh` (flow_target vivado); allo uses its own `run.tcl`; Stream-HLS uses `run_streamhls.py` + its own `scripts/run_hls.sh`.
- Note: `reproduce/work/` and `reproduce/logs/` are gitignored.

- [ ] **Step 2: Delete the superseded doc**

Run: `cd $ROOT && git rm docs/Stream-HLS/how-to-run.md`
Expected: file removed.

- [ ] **Step 3: Commit**

```bash
cd $ROOT
git add docs/how-to-reproduce.md
git commit -m "docs: add how-to-reproduce.md (all four frameworks); remove Stream-HLS/how-to-run.md

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Self-Review (against the spec)

- **Spec coverage:** §1/§2 goal+example → Tasks 2–5 (gemm, gen+csim+csynth+cosim per fw). §3 layout → Task 1 (scaffold) + per-script tasks. §4 per-script behavior → Tasks 2 (allo), 3 (scalehls), 4 (hida), 5 (streamhls). §5 QoR/summary.csv → Task 1 (`parse_qor.py` + `qor_row`), populated in 2–5. §6 doc → Task 6. Migration (keep `common/vitis`, move inputs, delete `experiments/{scalehls,hida,allo}`) → Task 1 Steps 6–8. §7 risks → Task 5 risk handling. Part/clock constant → `lib.sh`.
- **Placeholder scan:** none — every script, the parser, and lib.sh are given in full; commands have expected output. The doc task (6) lists exact required content rather than prose-to-be-written.
- **Type consistency:** `qor_row <fw> <kernel> <part> <clock_ns> <log> <rpt>` signature used identically in Tasks 2–5; `summary.csv` columns defined once in `lib.sh` (`SUMMARY_HEADER`) and matched by `qor_row` output; report paths per framework are concrete (allo `out.prj/.../gemm_csynth.rpt`, scalehls/hida `reports/test_gemm_csynth.rpt`, streamhls `reports/forward_csynth.rpt`); `ALLO_PRJ` env contract defined in Task 1 Step 7 and consumed in Task 2.
