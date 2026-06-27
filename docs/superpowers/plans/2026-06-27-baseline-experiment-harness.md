# Baseline Experiment Harness Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Run all six local kernels through all four HLS frameworks (streamhls, scalehls, hida, allo) from one shared PyTorch source, via a unified harness that emits a single combined `summary.csv`, plus a systematic how-to doc.

**Architecture:** One canonical `nn.Module` per kernel lives in `experiments/kernels/<kernel>/src/`. A unified harness `experiments/scripts/run.sh <framework> <kernel>` dispatches to a per-framework adapter that ingests that same module via the framework's PyTorch frontend, emits HLS C++, drives Vitis HLS (`toCosim` = csim+csynth+cosim) via the shared `experiments/common/vitis/run_hls.sh`, and records a landing status + QoR row. Outputs are grouped framework-then-kernel under `experiments/reports/<fw>/<kernel>/` and `experiments/builded_artifact/<fw>/<kernel>/`.

**Tech Stack:** Bash, Python 3 (PyTorch, torch-mlir, allo), MLIR tools (`scalehls-opt`, `scalehls-translate`, `streamhls-opt`, `cgeist`), Vitis HLS 2025.2 via `vitis-run --mode hls`, per-framework conda envs activated by `env/<fw>.sh`.

## Global Constraints

- **FPGA part:** `xcvu47p-fsvh2892-2-e` (exact string, everywhere).
- **Clock:** `4.0` ns (250 MHz).
- **Vitis flow target:** `vivado` (already the default in `experiments/common/vitis/hls.tcl`).
- **HLS task default:** `toCosim` (csim + csynth + cosim — cosim ON by default). `--no-cosim` downgrades to `syn` (csynth only) where the framework still provides a separate csim signal.
- **Vitis binary:** `/opt/Xilinx/2025.2/Vitis/bin/vitis-run --mode hls` (no `vitis_hls` binary on this machine).
- **Framework keys (lowercase, exact):** `streamhls`, `scalehls`, `hida`, `allo`.
- **Kernel list (manifest order):** `vec_add`, `matmul`, `gemm`, `attention`, `gated_mlp`, `moe`.
- **Combined summary schema (exact column order):** `status,framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM,URAM`.
- **Status taxonomy (first failing stage wins):** `bridge-fail`, `import-fail`, `opt-fail`, `csim-fail`, `syn-fail`, `cosim-fail`, `ok`.
- **Each conda env is activated by sourcing `env/<fw>.sh`** (it calls `conda activate <fw>` and sets PATH for that framework's tools). Adapters run inside a subshell that sources the right env.
- **Allo caveat:** run allo Python from a neutral CWD (not the repo root) so the `./allo` submodule dir doesn't shadow the installed `allo` package.
- This is a research harness: a task's "test" is running its adapter/script and observing a concrete artifact (a `csim PASS` line, a `*_csynth.rpt`, a populated `summary.csv` row). Non-`ok` matrix cells (e.g. `moe`) are valid recorded results, not failures of the task.

---

## File Structure

**Create:**
- `experiments/kernels/<kernel>/src/{<kernel>.py,origin.py}` — canonical source (moved, 6 kernels).
- `experiments/scripts/manifest.tsv` — kernel list.
- `experiments/scripts/lib.sh` — shared helpers: env sourcing, status/row emission, combined-summary upsert.
- `experiments/scripts/parse_qor.py` — csynth `.rpt` → `latency,II,LUT,FF,DSP,BRAM,URAM`.
- `experiments/scripts/bridge_check.py` — moved from Stream-HLS, repointed to `kernels/`.
- `experiments/scripts/gen_tb.py` — golden data + `<kernel>_tb.cpp` for scalehls/hida.
- `experiments/scripts/gen_inputs.py` — dump golden inputs/weights/output for a kernel (shared by gen_tb and adapters).
- `experiments/scripts/allo_gen.py` — drive `allo.frontend.from_pytorch` on a canonical pymodel.
- `experiments/scripts/adapters/{streamhls,scalehls,hida,allo}.sh` — per-framework flow.
- `experiments/scripts/run.sh` — dispatcher: `run.sh <framework> <kernel> [--no-cosim]`.
- `experiments/scripts/run_all.sh` — loop manifest × 4 frameworks, then collate.
- `experiments/scripts/collate.py` — gather per-cell rows into `experiments/summary.csv`.
- `docs/how-to-run-baseline-experiment.md` — systematic doc.

**Modify:**
- `.gitignore` — repoint `builded_artifact` ignore at the new path; keep Vitis workdir ignores.

**Delete (after migration):**
- `experiments/Stream-HLS/` tree (dissolves into `kernels/` + `reports/streamhls/` + `builded_artifact/streamhls/`).
- `experiments/{allo,scalehls,hida}/gemm/` manual trees (superseded by the harness).
- `experiments/Stream-HLS/scripts/README.md` (superseded by the docs file).

---

## Task 1: Migrate to shared `kernels/` layout

**Files:**
- Create: `experiments/kernels/<kernel>/src/{<kernel>.py,origin.py}` (6 kernels)
- Create: `experiments/reports/streamhls/<kernel>/` (relocate existing curated reports)
- Modify: `.gitignore`
- Delete: `experiments/Stream-HLS/<kernel>/` trees (after copy), keep `experiments/Stream-HLS/scripts/` until Task 2 reads from it

**Interfaces:**
- Produces: canonical pymodels at `experiments/kernels/<kernel>/src/<kernel>.py` exposing `DIMS`, `CONFIG`, the `nn.Module` subclass named `<kernel>`, and `bridge_check_io(dims)`; plus `origin.py` with `pytorch_reference(dims)`.

- [ ] **Step 1: Move kernel sources into the shared dir**

```bash
cd /home/ubuntu/research/hls_reproduce
mkdir -p experiments/kernels
for k in vec_add matmul gemm attention gated_mlp moe; do
  mkdir -p "experiments/kernels/$k"
  git mv "experiments/Stream-HLS/$k/src" "experiments/kernels/$k/src"
done
rm -rf experiments/kernels/*/src/__pycache__
```

- [ ] **Step 2: Relocate the already-collected streamhls reports**

```bash
cd /home/ubuntu/research/hls_reproduce
mkdir -p experiments/reports/streamhls
for k in vec_add matmul gemm attention gated_mlp moe; do
  if [ -d "experiments/Stream-HLS/$k/reports" ]; then
    git mv "experiments/Stream-HLS/$k/reports" "experiments/reports/streamhls/$k"
  fi
done
```

- [ ] **Step 3: Remove the now-empty old per-kernel trees (keep scripts/ for Task 2)**

```bash
cd /home/ubuntu/research/hls_reproduce
for k in vec_add matmul gemm attention gated_mlp moe; do
  rm -rf "experiments/Stream-HLS/$k"
done
# remove the manual single-kernel trees for the other three frameworks
rm -rf experiments/allo/gemm experiments/scalehls/gemm experiments/hida/gemm
```

- [ ] **Step 4: Update `.gitignore`**

Replace the two stale experiment-specific lines with paths under the new layout. Open `.gitignore` and change:

```gitignore
# OLD lines to remove:
experiments/Stream-HLS/*/builded_artifact/
experiments/allo/gemm/prj/
```

to:

```gitignore
# Copied HLS build artifacts — large + regenerable
experiments/builded_artifact/
```

Keep the existing `experiments/**/hls/hls_*/`, `experiments/**/hls/logs/`, `experiments/**/hls/reports/`, `experiments/**/hls/*.log`, `experiments/**/*.err`, and `__pycache__/` lines unchanged.

- [ ] **Step 5: Verify the moved sources load and bridge-check still works**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python - <<'PY'
import importlib.util, pathlib
root = pathlib.Path("experiments/kernels")
for k in ["vec_add","matmul","gemm","attention","gated_mlp","moe"]:
    p = root/k/"src"/f"{k}.py"
    spec = importlib.util.spec_from_file_location(k, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    print(k, "DIMS=", m.DIMS, "module=", getattr(m, k).__name__)
PY
```

Expected: six lines, each printing the kernel name, its `DIMS` dict, and a module class whose name equals the kernel.

- [ ] **Step 6: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add -A
git commit -m "experiments: migrate kernels to shared experiments/kernels/ layout

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 2: Shared harness skeleton (manifest, parse_qor, lib.sh, collate, bridge_check, dispatcher)

**Files:**
- Create: `experiments/scripts/manifest.tsv`
- Create: `experiments/scripts/parse_qor.py`
- Create: `experiments/scripts/collate.py`
- Create: `experiments/scripts/lib.sh`
- Create: `experiments/scripts/bridge_check.py`
- Create: `experiments/scripts/run.sh`
- Create: `experiments/scripts/run_all.sh`

**Interfaces:**
- Produces (sourced by adapters): `lib.sh` exports `EXP_ROOT`, `REPO_ROOT`, `PART`, `CLOCK_NS`, `VITIS_RUN`, and the function `emit_row <status> <fw> <kernel> <logfile> <rptfile>` which writes `experiments/reports/<fw>/<kernel>/row.csv` (one line: the 14-column schema) by grepping the log for csim/cosim and parsing QoR from the rpt.
- Produces: `parse_qor.py <rpt>` prints `latency_cycles,II,LUT,FF,DSP,BRAM,URAM` (or `NA,...` ×7).
- Produces: `run.sh <fw> <kernel> [--no-cosim]` dispatches to `adapters/<fw>.sh <kernel> <task>` where `task` ∈ {`toCosim`,`syn`}.
- Produces: `collate.py` reads every `experiments/reports/<fw>/<kernel>/row.csv` and writes `experiments/summary.csv`.

- [ ] **Step 1: Create the manifest**

Create `experiments/scripts/manifest.tsv`:

```tsv
vec_add
matmul
gemm
attention
gated_mlp
moe
```

- [ ] **Step 2: Create `parse_qor.py` (extends reproduce/parse_qor.py with URAM)**

Create `experiments/scripts/parse_qor.py`:

```python
#!/usr/bin/env python3
# Parse a Vitis HLS csynth .rpt into: latency_cycles,II,LUT,FF,DSP,BRAM,URAM
# Prints NA for any field not found. stdlib only.
import re, sys

NA = "NA,NA,NA,NA,NA,NA,NA"

def main():
    if len(sys.argv) != 2:
        print(NA); return
    try:
        text = open(sys.argv[1]).read()
    except OSError:
        print(NA); return
    latency = ii = "NA"
    m = re.search(r"\|\s*(\d+)\|\s*(\d+)\|\s*[\d.]+ \w+\|\s*[\d.]+ \w+\|\s*(\d+)\|\s*(\d+)\|", text)
    if m:
        latency, ii = m.group(2), m.group(4)  # max latency, max interval
    bram = dsp = ff = lut = uram = "NA"
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("|Total"):
            cols = [c.strip() for c in s.strip("|").split("|")]
            # cols = ['Total', BRAM_18K, DSP, FF, LUT, URAM]
            if len(cols) >= 6:
                bram, dsp, ff, lut, uram = cols[1], cols[2], cols[3], cols[4], cols[5]
            elif len(cols) >= 5:
                bram, dsp, ff, lut = cols[1], cols[2], cols[3], cols[4]
            break
    print(f"{latency},{ii},{lut},{ff},{dsp},{bram},{uram}")

if __name__ == "__main__":
    main()
```

- [ ] **Step 3: Create `lib.sh`**

Create `experiments/scripts/lib.sh`:

```bash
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
```

- [ ] **Step 4: Create `collate.py`**

Create `experiments/scripts/collate.py`:

```python
#!/usr/bin/env python3
"""Gather experiments/reports/<fw>/<kernel>/row.csv into experiments/summary.csv."""
import pathlib

EXP = pathlib.Path(__file__).resolve().parents[1]
HEADER = ("status,framework,kernel,part,clock_ns,csim,cosim,"
          "latency_cycles,II,LUT,FF,DSP,BRAM,URAM")
FRAMEWORKS = ["streamhls", "scalehls", "hida", "allo"]

def main():
    manifest = (EXP / "scripts" / "manifest.tsv").read_text().split()
    rows = []
    for fw in FRAMEWORKS:
        for k in manifest:
            f = EXP / "reports" / fw / k / "row.csv"
            if f.is_file():
                rows.append(f.read_text().strip())
    out = EXP / "summary.csv"
    out.write_text(HEADER + "\n" + "\n".join(rows) + ("\n" if rows else ""))
    print(f"[collate] wrote {out} ({len(rows)} rows)")

if __name__ == "__main__":
    main()
```

- [ ] **Step 5: Create `bridge_check.py` (moved, repointed to kernels/)**

Create `experiments/scripts/bridge_check.py`:

```python
#!/usr/bin/env python3
"""Bridge faithfulness check: bridged nn.Module output == origin reference.
Usage: python bridge_check.py <kernel>
Loads experiments/kernels/<kernel>/src/<kernel>.py and origin.py, runs both at
DIMS, asserts allclose. Pure PyTorch.
"""
import sys, pathlib, importlib.util, torch

EXP = pathlib.Path(__file__).resolve().parents[1]

def _load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
    return mod

def main():
    if len(sys.argv) != 2:
        print("usage: python bridge_check.py <kernel>", file=sys.stderr); return 2
    kernel = sys.argv[1]
    ksrc = EXP / "kernels" / kernel / "src"
    mod = _load(ksrc / f"{kernel}.py", kernel)
    out = mod.bridge_check_io(mod.DIMS)
    ns = {"torch": torch}
    exec((ksrc / "origin.py").read_text(), ns)
    ref = ns["pytorch_reference"](mod.DIMS)
    ok = bool(torch.allclose(out, ref, atol=1e-6, rtol=1e-5))
    err = (out - ref).abs().max().item()
    print(f"[bridge_check] {kernel}: allclose={ok} max_abs_err={err:.3e} shape={tuple(out.shape)}")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
```

- [ ] **Step 6: Create `run.sh` dispatcher**

Create `experiments/scripts/run.sh`:

```bash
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
```

- [ ] **Step 7: Create `run_all.sh`**

Create `experiments/scripts/run_all.sh`:

```bash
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
```

- [ ] **Step 8: Verify the skeleton (no adapters yet)**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
chmod +x experiments/scripts/*.sh
python experiments/scripts/bridge_check.py gemm
python3 experiments/scripts/parse_qor.py experiments/reports/streamhls/gemm/forward_csynth.rpt
python3 experiments/scripts/collate.py && cat experiments/summary.csv
bash experiments/scripts/run.sh nosuchfw gemm; echo "exit=$?"
```

Expected:
- `bridge_check` prints `allclose=True` for gemm.
- `parse_qor.py` prints 7 comma-separated values (numbers, not all `NA`) from the existing streamhls gemm report.
- `collate.py` writes `summary.csv` containing just the header (no `row.csv` files exist yet).
- the bad-framework dispatch prints `ERROR: no adapter for framework 'nosuchfw'` and `exit=2`.

- [ ] **Step 9: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/scripts
git commit -m "experiments: shared harness skeleton (lib, parse_qor, collate, dispatcher)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 3: streamhls adapter

**Files:**
- Create: `experiments/scripts/adapters/streamhls.sh`

**Interfaces:**
- Consumes: `lib.sh` (`emit_row`, `EXP_ROOT`, `REPO_ROOT`, `PART`, `CLOCK_NS`), `bridge_check.py`, the canonical pymodel at `experiments/kernels/<kernel>/src/<kernel>.py`.
- Produces: `experiments/reports/streamhls/<kernel>/row.csv`, curated reports, status.

**Background:** Stream-HLS ingests a pymodel pasted into `Stream-HLS/examples/pymodels/kernels/<kernel>.py`, then `run_streamhls.py -b kernels -k <kernel> -O5` lowers (torch-mlir → AMPL/Gurobi scheduler → HLS C++) and runs native g++ csim. csynth/cosim then run through Stream-HLS's own `examples/scripts/run_hls.sh` (its emitted design differs from the others, and its cosim testbench reads golden data via `PRJ_PATH`). Top function is `forward`.

- [ ] **Step 1: Write the adapter**

Create `experiments/scripts/adapters/streamhls.sh`:

```bash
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
```

- [ ] **Step 2: Verify on gemm**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh streamhls gemm --no-cosim
cat experiments/reports/streamhls/gemm/row.csv
```

Expected: a row beginning `ok,streamhls,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,NA,` followed by non-`NA` QoR numbers. (`--no-cosim` ⇒ cosim column `NA`.)

- [ ] **Step 3: Spot-check a second kernel (vec_add, fast)**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh streamhls vec_add --no-cosim
cat experiments/reports/streamhls/vec_add/row.csv
```

Expected: `ok,streamhls,vec_add,...,PASS,NA,<numbers>`.

- [ ] **Step 4: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/scripts/adapters/streamhls.sh experiments/reports/streamhls
git commit -m "experiments: streamhls adapter (6-kernel pymodel flow into unified harness)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 4: golden-data + testbench generator, and scalehls adapter (signature spike)

**Files:**
- Create: `experiments/scripts/gen_inputs.py`
- Create: `experiments/scripts/gen_tb.py`
- Create: `experiments/scripts/adapters/scalehls.sh`

**Interfaces:**
- Produces: `gen_inputs.py <kernel> <outdir>` writes, into `<outdir>/`: one `arg<N>.dat` per emitted top argument (whitespace-separated float32, row-major) for inputs **and weights** in the emitted order, plus `golden.dat` (expected output) and `meta.json` (`{"args":[{"name","shape","role"}],"out":{"shape"},"tol":{"atol","rtol"}}`).
- Produces: `gen_tb.py <kernel> <emitted_cpp> <datadir> <out_tb>` writes `<out_tb>` (`<kernel>_tb.cpp`) that forward-declares the top with the introspected signature (no `#include` of the kernel .cpp — `hls.tcl` compiles it separately), loads the golden `.dat` files, calls the top, compares against `golden.dat` within tolerance, and prints `CSIM_PASS` or `CSIM_FAIL`.
- Consumes: canonical pymodel; `torch_mlir` (for emitting MLIR in the adapter); `scalehls-opt`, `scalehls-translate`.

**Background / spike:** scalehls's torch path emits top **`main_graph`** with **weights as function arguments** (input first, weights next, output last — confirmed from `scalehls/samples/pytorch/resnet18/resnet18_base.cpp`). The exact argument order/shapes for *our* kernels are unknown until emitted, so the adapter introspects the emitted `.cpp` signature; `gen_inputs.py` derives golden data from the pymodel's `state_dict()` (weights) + `bridge_check_io` (inputs/output) and must map them onto that signature.

- [ ] **Step 1: Write `gen_inputs.py`**

Create `experiments/scripts/gen_inputs.py`:

```python
#!/usr/bin/env python3
"""Dump golden inputs, weights, and expected output for a kernel.
Usage: python gen_inputs.py <kernel> <outdir>
Writes <outdir>/input_<name>.dat, weight_<name>.dat, golden.dat, meta.json.
The adapter maps these onto the emitted top signature (which orders them).
"""
import sys, json, pathlib, importlib.util, torch

EXP = pathlib.Path(__file__).resolve().parents[1]

def _load(kernel):
    p = EXP / "kernels" / kernel / "src" / f"{kernel}.py"
    spec = importlib.util.spec_from_file_location(kernel, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    return m

def _dump(path, t):
    flat = t.detach().contiguous().view(-1).float().tolist()
    path.write_text(" ".join(repr(x) for x in flat))

def main():
    kernel, outdir = sys.argv[1], pathlib.Path(sys.argv[2])
    outdir.mkdir(parents=True, exist_ok=True)
    m = _load(kernel)
    torch.manual_seed(42)
    # Rebuild the exact inputs bridge_check_io uses, plus the constructed module,
    # so weights match. We re-derive inputs from DIMS the same way the kernel does.
    # Strategy: call bridge_check_io for the golden OUTPUT; reconstruct module+inputs
    # for weights/inputs via the module's own CONFIG where needed.
    out = m.bridge_check_io(m.DIMS)
    _dump(outdir / "golden.dat", out)
    meta = {"out_shape": list(out.shape), "tol": {"atol": 1e-2, "rtol": 1e-2},
            "inputs": [], "weights": []}
    # Inputs: reproduce the same RNG the kernel's bridge_check_io used.
    torch.manual_seed(42)
    # NOTE: for weight-bearing kernels the module is constructed BEFORE inputs in
    # bridge_check_io, consuming RNG. The adapter spike (Step 5) confirms ordering;
    # gen_inputs mirrors each kernel's documented RNG order via its module.
    name = kernel
    cls = getattr(m, name)
    import inspect
    if "self" in inspect.signature(cls.forward).parameters and \
       len(inspect.signature(cls.__init__).parameters) > 1:
        # weight-bearing module (gated_mlp, moe): construct then dump params
        cfg = m.CONFIG.get("config", {})
        mod = cls(**cfg) if cfg else cls()
        for pname, p in mod.named_parameters():
            fn = f"weight_{pname.replace('.', '_')}.dat"
            _dump(outdir / fn, p)
            meta["weights"].append({"name": pname, "file": fn, "shape": list(p.shape)})
    # inputs from CONFIG['input'] tensors (already at DIMS)
    for i, t in enumerate(m.CONFIG["input"]):
        fn = f"input_{i}.dat"
        _dump(outdir / fn, t if torch.is_tensor(t) else torch.tensor(t))
        meta["inputs"].append({"name": f"in{i}", "file": fn,
                               "shape": list(t.shape) if torch.is_tensor(t) else []})
    (outdir / "meta.json").write_text(json.dumps(meta, indent=2))
    print(f"[gen_inputs] {kernel}: {len(meta['inputs'])} inputs, "
          f"{len(meta['weights'])} weights, out{meta['out_shape']}")

if __name__ == "__main__":
    main()
```

- [ ] **Step 2: Run the scalehls emit spike on gemm to capture the real signature**

Run (this is a throwaway probe — it tells you the emitted top name and argument list):

```bash
cd /home/ubuntu/research/hls_reproduce && source env/scalehls.sh
mkdir -p /tmp/sp && cd /tmp/sp
python - <<'PY'
import torch, importlib.util, pathlib, torch_mlir
p = pathlib.Path("/home/ubuntu/research/hls_reproduce/experiments/kernels/gemm/src/gemm.py")
spec = importlib.util.spec_from_file_location("gemm", p)
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
mod = m.gemm().eval()
ex = [t for t in m.CONFIG["input"]]
mlir = torch_mlir.compile(mod, ex, output_type=torch_mlir.OutputType.LINALG_ON_TENSORS)
open("gemm.mlir","w").write(str(mlir))
print("wrote gemm.mlir")
PY
scalehls-opt gemm.mlir -scaleflow-pytorch-pipeline="top-func=forward" \
  | scalehls-translate -scalehls-emit-hlscpp > gemm.cpp 2>opt.err || cat opt.err
echo "=== emitted top signature ==="; grep -nE "void (forward|main_graph)\(" gemm.cpp
sed -n '1,40p' gemm.cpp
```

Expected: a `void main_graph(...)` (or `void forward(...)`) signature listing array-typed parameters. **Record the exact top name and argument order** — they parameterize Steps 3–4. (If the pipeline errors, capture `opt.err`; that becomes the `import-fail`/`opt-fail` path for this kernel.)

- [ ] **Step 3: Write `gen_tb.py` to match the introspected signature**

Create `experiments/scripts/gen_tb.py`. It parses the emitted `.cpp` for the top function signature (parameter C type + array dims, in order), classifies each parameter as input / weight / output by shape against `meta.json`, and emits a testbench:

```python
#!/usr/bin/env python3
"""Generate a Vitis-HLS C++ testbench for a scalehls/hida-emitted top.
Usage: python gen_tb.py <kernel> <emitted_cpp> <datadir> <out_tb>
Parses the top signature from <emitted_cpp>, matches params to golden data in
<datadir> (input_*/weight_*/golden via meta.json shapes), and writes <out_tb>
that calls the top and prints CSIM_PASS / CSIM_FAIL.
"""
import sys, re, json, pathlib

def parse_top(cpp_text):
    m = re.search(r"void\s+(\w+)\s*\(([^)]*)\)\s*\{", cpp_text, re.S)
    if not m:
        raise SystemExit("could not find top function signature")
    top, arglist = m.group(1), m.group(2)
    params = []
    for raw in arglist.split(","):
        raw = raw.strip()
        if not raw:
            continue
        dims = [int(d) for d in re.findall(r"\[(\d+)\]", raw)]
        am = re.match(r"([A-Za-z_][\w: <>]*?)\s+(\w+)\s*(\[.*)?$", raw)
        ctype = am.group(1).strip() if am else "float"
        pname = am.group(2) if am else raw
        params.append({"ctype": ctype, "name": pname, "dims": dims})
    return top, params

def main():
    kernel, cpp, datadir, out_tb = sys.argv[1:5]
    datadir = pathlib.Path(datadir)
    meta = json.loads((datadir / "meta.json").read_text())
    top, params = parse_top(pathlib.Path(cpp).read_text())
    # build a lookup: shape (tuple) -> list of data files (inputs+weights), in order
    pool = []
    for d in meta["inputs"] + meta["weights"]:
        pool.append((tuple(d["shape"]), d["file"]))
    out_shape = tuple(meta["out_shape"])
    assigned, used = [], set()
    for p in params:
        dims = tuple(p["dims"])
        if dims == out_shape and "out" not in [a[2] for a in assigned]:
            assigned.append((p, "golden.dat", "out")); continue
        match = next((f for (sh, f) in pool if sh == dims and f not in used), None)
        if match:
            used.add(match); assigned.append((p, match, "in"))
        else:
            assigned.append((p, None, "out"))  # unmatched => treat as output buffer
    # emit testbench. Do NOT #include the kernel .cpp — hls.tcl compiles it as a
    # separate source; including it would duplicate symbols. Emit a prototype.
    L = []
    L.append('#include <cmath>\n#include <cstdio>\n#include <fstream>\n')
    proto_args = ", ".join(p["ctype"] + " " + p["name"] + "".join(f"[{d}]" for d in p["dims"])
                           for p in params)
    L.append(f'void {top}({proto_args});\n')
    def decl(p):
        return f'static {p["ctype"]} {p["name"]}' + "".join(f"[{d}]" for d in p["dims"]) + ";"
    L.append("int main() {")
    for p, f, role in assigned:
        L.append("  " + decl(p))
    L.append("  std::ifstream fin;")
    for p, f, role in assigned:
        if f and f != "golden.dat":
            n = " * ".join(str(d) for d in p["dims"]) or "1"
            L.append(f'  fin.open("{datadir}/{f}"); for (int i=0;i<{n};++i) '
                     f'fin >> (&{p["name"]}[0]'+ "[0]"*(len(p["dims"])-1) + f')[i]; fin.close();')
    L.append(f"  {top}(" + ", ".join(p["name"] for p, _, _ in assigned) + ");")
    # compare the output buffer to golden
    outp = next(p for p, f, role in assigned if role == "out" and f != "golden.dat") \
        if any(role == "out" and f != "golden.dat" for p, f, role in assigned) \
        else next(p for p, f, role in assigned if f == "golden.dat")
    n = " * ".join(str(d) for d in outp["dims"]) or "1"
    L.append(f'  static float gold[{n}]; fin.open("{datadir}/golden.dat");'
             f' for (int i=0;i<{n};++i) fin >> gold[i]; fin.close();')
    L.append(f'  float *flat = &{outp["name"]}[0]' + "[0]"*(len(outp["dims"])-1) + ";")
    L.append(f'  double atol={meta["tol"]["atol"]}, rtol={meta["tol"]["rtol"]}; int bad=0;')
    L.append(f'  for (int i=0;i<{n};++i) {{ double a=flat[i], g=gold[i];'
             f' if (std::fabs(a-g) > atol + rtol*std::fabs(g)) bad++; }}')
    L.append('  if (bad==0) { printf("CSIM_PASS\\n"); return 0; }')
    L.append('  printf("CSIM_FAIL %d mismatches\\n", bad); return 1;')
    L.append("}")
    pathlib.Path(out_tb).write_text("\n".join(L) + "\n")
    print(f"[gen_tb] {kernel}: top={top}, {len(assigned)} params -> {out_tb}")

if __name__ == "__main__":
    main()
```

> **Spike note:** if Step 2 showed the top is `forward` (not `main_graph`), no change is needed — `gen_tb.py` reads the name from the emitted file. If a weight's flattened layout differs from PyTorch row-major (e.g. transposed `nn.Linear` weight), adjust `gen_inputs.py` to transpose before dumping; gemm/matmul/vec_add/attention have no weights so they validate the path first.

- [ ] **Step 4: Write the scalehls adapter**

Create `experiments/scripts/adapters/scalehls.sh`:

```bash
#!/usr/bin/env bash
# scalehls adapter: pymodel -> torch-mlir -> scalehls-opt -> translate -> Vitis.
#   bash adapters/scalehls.sh <kernel> <task>
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"
source "$SCRIPTS_DIR/lib.sh"
KERNEL="${1:?kernel}"; TASK="${2:-toCosim}"
FW=scalehls
LOGDIR="$EXP_ROOT/reports/$FW/$KERNEL"; mkdir -p "$LOGDIR"
LOG="$LOGDIR/run.log"; : > "$LOG"
WORK="$EXP_ROOT/builded_artifact/$FW/$KERNEL/hls"; rm -rf "$EXP_ROOT/builded_artifact/$FW/$KERNEL"
mkdir -p "$WORK/src"

{
  source "$REPO_ROOT/env/$FW.sh"
  command -v scalehls-opt >/dev/null || { echo "ERROR: $FW env not active"; exit 3; }

  echo "### bridge-check"
  python "$SCRIPTS_DIR/bridge_check.py" "$KERNEL" || { emit_row bridge-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; }

  echo "### golden data"
  python "$SCRIPTS_DIR/gen_inputs.py" "$KERNEL" "$WORK/src"

  echo "### torch-mlir emit"
  python - "$KERNEL" "$WORK/$KERNEL.mlir" <<'PY' || { echo IMPORT_FAIL; }
import sys, importlib.util, pathlib, torch, torch_mlir
kernel, outp = sys.argv[1], sys.argv[2]
EXP = pathlib.Path("/home/ubuntu/research/hls_reproduce/experiments")
p = EXP/"kernels"/kernel/"src"/f"{kernel}.py"
spec = importlib.util.spec_from_file_location(kernel, p)
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
cfg = m.CONFIG.get("config", {})
mod = (getattr(m, kernel)(**cfg) if cfg else getattr(m, kernel)()).eval()
ex = [t for t in m.CONFIG["input"]]
mlir = torch_mlir.compile(mod, ex, output_type=torch_mlir.OutputType.LINALG_ON_TENSORS)
open(outp, "w").write(str(mlir))
print("MLIR_OK")
PY
  if ! grep -q MLIR_OK "$LOG"; then emit_row import-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi

  echo "### scalehls-opt + translate"
  scalehls-opt "$WORK/$KERNEL.mlir" -scaleflow-pytorch-pipeline="top-func=forward" \
    | scalehls-translate -scalehls-emit-hlscpp > "$WORK/src/$KERNEL.cpp" 2>"$WORK/opt.err" || true
  if [ ! -s "$WORK/src/$KERNEL.cpp" ]; then
    cat "$WORK/opt.err"; emit_row opt-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  TOP="$(grep -oE "void (forward|main_graph)\(" "$WORK/src/$KERNEL.cpp" | head -1 | sed -E 's/void (\w+).*/\1/')"
  echo "emitted top: $TOP"

  echo "### testbench"
  python "$SCRIPTS_DIR/gen_tb.py" "$KERNEL" "$WORK/src/$KERNEL.cpp" "$WORK/src" "$WORK/src/${KERNEL}_tb.cpp"

  echo "### Vitis (task=$TASK)"
  HLS_TOP="$TOP" HLS_PART="$PART" HLS_PERIOD_NS="$CLOCK_NS" \
    bash "$EXP_ROOT/common/vitis/run_hls.sh" "$WORK" "$TASK" || true
} 2>&1 | tee -a "$LOG"

RPT="$WORK/reports/$(grep -oE 'void (forward|main_graph)' "$WORK/src/$KERNEL.cpp" 2>/dev/null | head -1 | awk '{print $2}')_csynth.rpt"
if [ -f "$RPT" ]; then
  cp -f "$RPT" "$LOGDIR/"; cp -f "$WORK/src/$KERNEL.cpp" "$LOGDIR/" 2>/dev/null || true
  STATUS=ok; grep -qi "co-simulation finished: FAIL" "$LOG" && STATUS=cosim-fail
  grep -q "CSIM_FAIL" "$LOG" && STATUS=csim-fail
else
  STATUS=syn-fail
  grep -q "CSIM_FAIL" "$LOG" && STATUS=csim-fail
fi
emit_row "$STATUS" "$FW" "$KERNEL" "$LOG" "$RPT"
```

- [ ] **Step 5: Verify scalehls on gemm (csim path first)**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh scalehls gemm --no-cosim
cat experiments/reports/scalehls/gemm/row.csv
grep -E "CSIM_PASS|CSIM_FAIL|emitted top" experiments/reports/scalehls/gemm/run.log
```

Expected: `run.log` shows `emitted top: <name>` and `CSIM_PASS`; `row.csv` begins `ok,scalehls,gemm,...,PASS,NA,<numbers>`. If `CSIM_FAIL`, inspect the signature/data mapping (spike note in Step 3) before continuing.

- [ ] **Step 6: Verify a weight-bearing kernel (gated_mlp)**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh scalehls gated_mlp --no-cosim
cat experiments/reports/scalehls/gated_mlp/row.csv
```

Expected: either `ok,...,PASS,...` (weights mapped correctly) or a clear `csim-fail`/`opt-fail`/`import-fail` status recorded. If `csim-fail` due to transposed `nn.Linear` weights, apply the transpose fix from the Step-3 spike note and re-run.

- [ ] **Step 7: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/scripts/gen_inputs.py experiments/scripts/gen_tb.py \
        experiments/scripts/adapters/scalehls.sh experiments/reports/scalehls
git commit -m "experiments: gen_inputs/gen_tb + scalehls torch-path adapter

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 5: hida adapter

**Files:**
- Create: `experiments/scripts/adapters/hida.sh`

**Interfaces:**
- Consumes: `lib.sh`, `bridge_check.py`, `gen_inputs.py`, `gen_tb.py`, `common/vitis/run_hls.sh`.
- Produces: `experiments/reports/hida/<kernel>/row.csv`.

**Background:** Identical structure to scalehls, but: env is `env/hida.sh`, the pipeline is `-hida-pytorch-pipeline`, the translate adds `-emit-vitis-directives`, and the emitted top is `forward` (confirmed from `ScaleHLS-HIDA/samples/pytorch/resnet18/resnet18.cpp`). `gen_tb.py` reads the actual name regardless.

- [ ] **Step 1: Write the hida adapter**

Create `experiments/scripts/adapters/hida.sh` — same as `scalehls.sh` with these four differences: `FW=hida`; `source "$REPO_ROOT/env/hida.sh"`; the opt line becomes

```bash
  scalehls-opt "$WORK/$KERNEL.mlir" \
    -hida-pytorch-pipeline="top-func=forward loop-tile-size=8 loop-unroll-factor=4" \
    | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives > "$WORK/src/$KERNEL.cpp" 2>"$WORK/opt.err" || true
```

and everything else (bridge-check, gen_inputs, torch-mlir emit block, gen_tb, Vitis drive via `common/vitis/run_hls.sh`, report collection, `emit_row`) is copied verbatim from `scalehls.sh`. Write the complete file (do not `source` scalehls.sh — repeat the body so each adapter is self-contained).

- [ ] **Step 2: Verify hida on gemm**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh hida gemm --no-cosim
cat experiments/reports/hida/gemm/row.csv
grep -E "CSIM_PASS|CSIM_FAIL|emitted top" experiments/reports/hida/gemm/run.log
```

Expected: `emitted top: forward`, `CSIM_PASS`, and `row.csv` `ok,hida,gemm,...,PASS,NA,<numbers>`.

- [ ] **Step 3: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/scripts/adapters/hida.sh experiments/reports/hida
git commit -m "experiments: hida torch-path adapter

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 6: allo env (install torch) + allo adapter

**Files:**
- Create: `experiments/scripts/allo_gen.py`
- Create: `experiments/scripts/adapters/allo.sh`
- Modify: `docs/how-to-run-baseline-experiment.md` is written later (Task 8); record the torch version in commit message here.

**Interfaces:**
- Consumes: `lib.sh`, `bridge_check.py`, `allo.frontend.from_pytorch`, `VITIS_RUN`.
- Produces: `experiments/reports/allo/<kernel>/row.csv`. allo self-generates `kernel.cpp` + `host.cpp` (testbench) + `run.tcl`; the adapter rewrites the part to `xcvu47p` and drives `vitis-run --mode hls`.

**Background:** `allo.frontend.from_pytorch(model, example_inputs, target="vitis_hls", mode=..., project=PRJ)` writes a full project. The part isn't in allo's device table, so the adapter rewrites `set_part {...}` in `run.tcl` to the global part (as `reproduce/src/allo_gen_gemm.py` does at lines 40-50). The csynth report lands at `PRJ/out.prj/solution1/syn/report/<top>_csynth.rpt`. allo torch.fx supports a narrow op set (no `where`/topk) — `moe` is expected `import-fail` here.

- [ ] **Step 1: Install a compatible torch into the allo env**

Run and record the resolved version:

```bash
cd /home/ubuntu/research/hls_reproduce && source env/allo.sh
python -c "import torch; print('already:', torch.__version__)" 2>/dev/null \
  || pip install "torch==2.2.0" --index-url https://download.pytorch.org/whl/cpu
( cd /tmp && python -c "import torch, allo, allo.frontend; print('torch', torch.__version__); print('allo', allo.__file__)" )
```

Expected: prints a torch version and the installed allo package path (not the repo `./allo`). If `2.2.0` conflicts with allo's torch.fx, retry with the version pinned in `allo/setup.py`/`requirements*.txt` (inspect those first).

- [ ] **Step 2: Write `allo_gen.py`**

Create `experiments/scripts/allo_gen.py`:

```python
#!/usr/bin/env python3
"""Drive allo.frontend.from_pytorch on a canonical kernel pymodel.
Usage: python allo_gen.py <kernel> <project_dir> <mode>
  mode e.g. "csim|csyn|cosim" or "csim". Writes the allo HLS project; prints
  PROJECT_OK and the top function name, or IMPORT_FAIL on a frontend error.
Run from a NEUTRAL cwd so ./allo doesn't shadow the installed package.
"""
import sys, importlib.util, pathlib

EXP = pathlib.Path("/home/ubuntu/research/hls_reproduce/experiments")

def main():
    kernel, prj, mode = sys.argv[1], sys.argv[2], sys.argv[3]
    p = EXP / "kernels" / kernel / "src" / f"{kernel}.py"
    spec = importlib.util.spec_from_file_location(kernel, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    import torch  # noqa
    import allo, allo.frontend
    from allo.ir.types import float32
    cfg = m.CONFIG.get("config", {})
    model = (getattr(m, kernel)(**cfg) if cfg else getattr(m, kernel)()).eval()
    example_inputs = list(m.CONFIG["input"])
    try:
        mod = allo.frontend.from_pytorch(
            model, example_inputs=example_inputs,
            target="vitis_hls", mode=mode, project=prj,
            op_dtypes={"default": float32},
        )
    except Exception as e:
        print(f"IMPORT_FAIL {type(e).__name__}: {e}")
        return 1
    print(f"PROJECT_OK top={mod.top_func_name}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
```

- [ ] **Step 3: Write the allo adapter**

Create `experiments/scripts/adapters/allo.sh`:

```bash
#!/usr/bin/env bash
# allo adapter: pymodel -> allo.frontend.from_pytorch -> Vitis project -> vitis-run.
#   bash adapters/allo.sh <kernel> <task>   (task toCosim|syn -> allo mode)
set -uo pipefail
SCRIPTS_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )/.." && pwd )"
source "$SCRIPTS_DIR/lib.sh"
KERNEL="${1:?kernel}"; TASK="${2:-toCosim}"
FW=allo
LOGDIR="$EXP_ROOT/reports/$FW/$KERNEL"; mkdir -p "$LOGDIR"
LOG="$LOGDIR/run.log"; : > "$LOG"
WORK="$EXP_ROOT/builded_artifact/$FW/$KERNEL"; rm -rf "$WORK"; mkdir -p "$WORK"
PRJ="$WORK/prj"
if [ "$TASK" = "toCosim" ]; then MODE="csim|csyn|cosim"; else MODE="csim|csyn"; fi

{
  source "$REPO_ROOT/env/$FW.sh"

  echo "### bridge-check"
  python "$SCRIPTS_DIR/bridge_check.py" "$KERNEL" || { emit_row bridge-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; }

  echo "### allo from_pytorch (mode=$MODE)"
  # run from a neutral cwd so ./allo submodule doesn't shadow the package
  ( cd "$WORK" && python "$SCRIPTS_DIR/allo_gen.py" "$KERNEL" "$PRJ" "$MODE" )
  if ! grep -q "PROJECT_OK" "$LOG"; then emit_row import-fail "$FW" "$KERNEL" "$LOG" ""; exit 0; fi
  TOP="$(grep -oE "PROJECT_OK top=\w+" "$LOG" | head -1 | cut -d= -f2)"

  echo "### rewrite part to $PART"
  sed -i -E "s/set_part \{[^}]*\}/set_part {$PART}/" "$PRJ/run.tcl"

  echo "### vitis-run"
  ( cd "$PRJ" && "$VITIS_RUN" --mode hls --tcl run.tcl ) || true
  echo "TOP=$TOP"
} 2>&1 | tee -a "$LOG"

TOP="$(grep -oE 'PROJECT_OK top=\w+' "$LOG" | head -1 | cut -d= -f2)"
RPT="$PRJ/out.prj/solution1/syn/report/${TOP}_csynth.rpt"
if [ -f "$RPT" ]; then
  cp -f "$RPT" "$LOGDIR/"; cp -f "$PRJ/kernel.cpp" "$LOGDIR/" 2>/dev/null || true
  STATUS=ok; grep -qi "co-simulation finished: FAIL" "$LOG" && STATUS=cosim-fail
else
  STATUS=syn-fail
fi
emit_row "$STATUS" "$FW" "$KERNEL" "$LOG" "$RPT"
```

- [ ] **Step 4: Verify allo on gemm**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh allo gemm --no-cosim
cat experiments/reports/allo/gemm/row.csv
grep -E "PROJECT_OK|csim|CSim" experiments/reports/allo/gemm/run.log | head
```

Expected: `PROJECT_OK top=forward` (or allo's chosen top), a csim pass signal in the log, and `row.csv` `ok,allo,gemm,...,PASS,NA,<numbers>`. (allo's csim PASS string is detected by `emit_row`'s `CSim done with 0 errors`; if allo prints a different marker, extend the csim grep in `lib.sh` to match it and re-run.)

- [ ] **Step 5: Confirm moe records import-fail cleanly**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh allo moe --no-cosim
cat experiments/reports/allo/moe/row.csv
```

Expected: `import-fail,allo,moe,...` (torch.fx can't trace `topk`/`where`) — a recorded result, not an error.

- [ ] **Step 6: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/scripts/allo_gen.py experiments/scripts/adapters/allo.sh experiments/reports/allo
git commit -m "experiments: allo from_pytorch adapter (+torch <version> in allo env)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 7: Run the full matrix and commit results

**Files:**
- Create/Modify: `experiments/summary.csv`, `experiments/reports/<fw>/<kernel>/{row.csv,*_csynth.rpt,*.cpp}`

**Interfaces:**
- Consumes: all four adapters, `run_all.sh`, `collate.py`.
- Produces: the committed combined `summary.csv` (up to 24 rows) + curated reports.

- [ ] **Step 1: Run the full matrix with cosim ON (default)**

Run (this is long — cosim of larger designs can take many minutes each):

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run_all.sh 2>&1 | tee /tmp/run_all.log
```

Expected: the script finishes all 24 cells (failures recorded, not fatal), then prints the collated table.

- [ ] **Step 2: Inspect the combined summary**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
column -t -s, experiments/summary.csv
```

Expected: header + up to 24 rows. `status` ∈ the taxonomy; weightless kernels (`vec_add`, `matmul`, `gemm`, `attention`) should be mostly `ok` with `csim=PASS`/`cosim=PASS`; `moe` likely `import-fail` across frameworks; some `gated_mlp`/`attention` cells may be `opt-fail`/`csim-fail` depending on op coverage. Every row must be well-formed (14 columns).

- [ ] **Step 3: Sanity-check against the existing reproduce gemm numbers**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
echo "experiments gemm rows:"; grep ",gemm," experiments/summary.csv
echo "reproduce gemm rows:";  grep ",gemm,"  reproduce/results/summary.csv
```

Expected: the experiments streamhls/allo gemm QoR is in the same ballpark as `reproduce/` (allo/streamhls share frontends with reproduce). scalehls/hida will differ from reproduce (reproduce used the C frontend; experiments use the torch frontend) — that's expected; note it.

- [ ] **Step 4: Commit results**

```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/summary.csv experiments/reports
git commit -m "experiments: populate 6-kernel x 4-framework results (combined summary.csv)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Task 8: Systematic doc + retire the Stream-HLS README

**Files:**
- Create: `docs/how-to-run-baseline-experiment.md`
- Delete: `experiments/Stream-HLS/scripts/README.md` (and the now-empty `experiments/Stream-HLS/`)

**Interfaces:**
- Consumes: the finished harness + summary.

- [ ] **Step 1: Write `docs/how-to-run-baseline-experiment.md`**

Create the doc with these sections (fill QoR examples from the actual `experiments/summary.csv` produced in Task 7):

```markdown
# How to Run the Baseline Experiments — Six Kernels × Four Frameworks

Runs all six local kernels (`vec_add, matmul, gemm, attention, gated_mlp, moe`)
through all four HLS frameworks (`streamhls, scalehls, hida, allo`) from a single
PyTorch source per kernel, recording a landing status + QoR per cell.

This complements `docs/how-to-reproduce.md` (which reproduces each framework on
gemm through its *native* frontend). Here, every framework ingests the SAME
PyTorch `nn.Module` via its PyTorch frontend.

## Run it

    cd /home/ubuntu/research/hls_reproduce
    bash experiments/scripts/run_all.sh                 # full 6×4 matrix, cosim ON
    bash experiments/scripts/run_all.sh --no-cosim      # faster: csim + csynth only
    bash experiments/scripts/run.sh scalehls gemm       # one cell
    bash experiments/scripts/run.sh allo gated_mlp --no-cosim

## Layout

- `experiments/kernels/<kernel>/src/{<kernel>.py,origin.py}` — canonical source of truth.
- `experiments/scripts/` — unified harness: `run.sh`, `run_all.sh`, `adapters/<fw>.sh`,
  `bridge_check.py`, `gen_inputs.py`, `gen_tb.py`, `allo_gen.py`, `collate.py`, `lib.sh`.
- `experiments/common/vitis/` — shared Vitis driver (scalehls/hida/allo).
- `experiments/reports/<fw>/<kernel>/` — curated reports + `row.csv` (committed).
- `experiments/builded_artifact/<fw>/<kernel>/` — copied design (gitignored).
- `experiments/summary.csv` — combined table.

## Per-framework flow

- **streamhls** — pymodel pasted into Stream-HLS, `run_streamhls.py -b kernels -O5`
  (torch-mlir → AMPL/Gurobi scheduler → HLS C++ + native g++ csim), then Stream-HLS's
  own run_hls.sh for csynth/cosim.
- **scalehls** — torch-mlir (LINALG_ON_TENSORS) → `scalehls-opt -scaleflow-pytorch-pipeline`
  → `scalehls-translate -scalehls-emit-hlscpp`; testbench from `gen_tb.py`; Vitis via
  `common/vitis/run_hls.sh`.
- **hida** — same as scalehls but `-hida-pytorch-pipeline` + `-emit-vitis-directives`.
- **allo** — `allo.frontend.from_pytorch(target="vitis_hls")` self-generates kernel +
  host + run.tcl; part rewritten to xcvu47p; driven by `vitis-run --mode hls`.

## Synthesis target

`xcvu47p-fsvh2892-2-e @ 4.0 ns`, `-flow_target vivado`, task `toCosim`
(csim+csynth+cosim; cosim ON by default), Vitis HLS 2025.2 via `vitis-run --mode hls`.

## Status values

`bridge-fail` · `import-fail` · `opt-fail` · `csim-fail` · `syn-fail` · `cosim-fail` · `ok`.
`moe` is expected `import-fail` (data-dependent top-k/`where`). Allo's torch.fx op set is
narrowest, so some attention/gated_mlp cells may not import there.

## summary.csv schema

`status,framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM,URAM`

<paste the actual summary.csv table here from Task 7>

## Prerequisites

Per-framework conda envs + LLVM builds (see the env/ scripts and the specs under
docs/superpowers/specs/). Vitis HLS 2025.2 at /opt/Xilinx/2025.2. AMPL/Gurobi license
for streamhls; Gurobi WLS license for allo. torch <version> installed in the allo env.
```

- [ ] **Step 2: Delete the superseded README and empty dir**

```bash
cd /home/ubuntu/research/hls_reproduce
git rm experiments/Stream-HLS/scripts/README.md
git rm -r --ignore-unmatch experiments/Stream-HLS/scripts
rmdir experiments/Stream-HLS 2>/dev/null || true
```

- [ ] **Step 3: Verify the doc's commands are accurate**

Run:

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run.sh scalehls gemm --no-cosim >/dev/null 2>&1 && echo "run.sh OK"
test -f experiments/summary.csv && echo "summary OK"
grep -c "," experiments/summary.csv
```

Expected: `run.sh OK`, `summary OK`, and a line count matching header + populated rows.

- [ ] **Step 4: Commit**

```bash
cd /home/ubuntu/research/hls_reproduce
git add docs/how-to-run-baseline-experiment.md
git add -A experiments/Stream-HLS 2>/dev/null || true
git commit -m "docs: how-to-run-baseline-experiment.md; retire Stream-HLS scripts/README

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Self-Review Notes (for the implementer)

- The genuine risk is the **emitted top signature** for scalehls/hida torch path
  (Task 4 Step 2 spike) and **allo's csim PASS marker / weight handling** (Task 6
  Step 4). Both are surfaced as explicit verify-then-adjust steps; do them on gemm
  (weightless) first, then a weight-bearing kernel.
- If `gen_tb.py`'s signature parser fails on a real emitted file (unusual C types,
  `ap_fixed`, pointers instead of arrays), adjust `parse_top`'s regex against the
  actual `.cpp` — do not assume.
- Non-`ok` cells are valid results. Do not "fix" a kernel that legitimately can't be
  expressed in a framework; record its status and move on.
```

