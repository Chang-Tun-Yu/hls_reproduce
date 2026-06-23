# Stream-HLS Kernel Experiment Harness Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Bridge the 6 PyTorch kernels in `pytorch_step_correctness/` into Stream-HLS's PyTorch→HLS frontend, run generate→csim→synth inside `Stream-HLS/`, and collect QoR + a per-kernel landing status into `experiments/Stream-HLS/`.

**Architecture:** Each kernel becomes a self-contained pymodel file (`nn.Module` + a `CONFIG` dict + a `DIMS` dict + a `bridge_check_io` function), whose source of truth lives in `experiments/Stream-HLS/<kernel>/src/`. A new Stream-HLS benchmark group `kernels` auto-discovers these via `pymodels/kernels/__init__.py`. A shared bash runner (`scripts/run_kernel.sh`) does bridge-check → paste-in → generate+csim → synth → collect, recording a status per kernel; `scripts/collate.py` aggregates rows into `summary.csv`.

**Tech Stack:** Python 3.11 + PyTorch + torch-mlir (Stream-HLS `streamhls` conda env), AMPL/Gurobi (`ampl` env), Vitis HLS 2025.2 via `vitis-run`, GNU Make + bash.

## Global Constraints

- **Env (every run):** `cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh` — puts `streamhls-opt`, `streamhls-translate`, `ampl`, and the `streamhls` conda env on PATH. Scripts must assert this and refuse to run otherwise.
- **FPGA part / clock:** `xcvu47p-fsvh2892-2-e` @ `4.0` ns (250 MHz). Overridable via `PART` / `PERIOD` on `make`, surfaced through `HLS_PART` / `HLS_PERIOD` env in the runner.
- **Optimization level:** `-O5` (permutation + parallelization + combined scheduling).
- **DSP budget:** `dsps = 9024` (set in `run_streamhls.py`); design path component is `<kernel>_9024`. Scripts glob `<kernel>_*` to stay robust.
- **Problem sizes:** each kernel's own config dims (see per-task `DIMS`). Not Stream-HLS native sizes.
- **Model-loading convention (Stream-HLS, do not break):** `gen_mlir_designs.py` imports `pymodels.<bench>.<class>` where `<class> == CONFIG["class"] ==` the file stem `==` the kernel name. So file name, class name, and kernel key are all identical.
- **Correctness:** rely on Stream-HLS's own g++ csim for HLS==module; the experiment-side `bridge_check` (`torch.allclose`, atol 1e-6 / rtol 1e-5) guards module==original. The STeP `evaluator.py` is NOT used.
- **Git:** Stream-HLS changes go on its `reproduce` branch (`git@github.com:Chang-Tun-Yu/Stream-HLS.git`); bump the submodule pointer in `hls_reproduce` (branch `main`). `experiments/Stream-HLS/*/builded_artifact/` and pasted `Stream-HLS/examples/pymodels/kernels/*.py` are gitignored (regenerable). `__init__.py`, the `data.py` hook, `scripts/`, each `src/`, `reports/`, `summary.csv`, `manifest.tsv` are committed.
- **Status vocabulary:** `bridge-fail`, `lower-fail`, `sched-fail`, `csim-fail`, `syn-fail`, `ok`.
- **Paths:** `REPO_ROOT=/home/ubuntu/research/hls_reproduce`; `SHLS_EX=$REPO_ROOT/Stream-HLS/examples`; `EXP_ROOT=$REPO_ROOT/experiments/Stream-HLS`; benchmark sources at `/home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/<kernel>/`.

---

### Task 1: Scaffold + Stream-HLS `kernels` group wiring + bridge_check + vec_add

Sets up the whole tree, wires a new auto-discovered `kernels` benchmark group into Stream-HLS, adds the generic `bridge_check.py`, and proves it on the simplest kernel (`vec_add`). This is the walking skeleton (everything except the heavy runner).

**Files:**
- Create: `experiments/Stream-HLS/scripts/manifest.tsv`
- Create: `experiments/Stream-HLS/scripts/bridge_check.py`
- Create: `experiments/Stream-HLS/vec_add/src/vec_add.py`
- Create: `experiments/Stream-HLS/vec_add/src/origin.py`
- Create: `Stream-HLS/examples/pymodels/kernels/__init__.py`
- Modify: `Stream-HLS/examples/data.py` (append hook at end of file)
- Modify: `Stream-HLS/.gitignore` (ignore pasted kernel pymodels)
- Create: `.gitignore` (repo root — ignore builded_artifact)

**Interfaces:**
- Produces (each pymodel file): module-level `DIMS: dict`, `CONFIG: dict` with keys `class`/`config`/`input`, a class named exactly the kernel, and `bridge_check_io(dims) -> torch.Tensor`.
- Produces: `Stream-HLS/examples/pymodels/kernels/kernels_configs: dict[str, CONFIG]` exposed as `model_configs["kernels"]`.
- Produces: `scripts/bridge_check.py` CLI — `python bridge_check.py <kernel>` exits 0 on allclose, 1 on mismatch.

- [ ] **Step 1: Create the directory tree and manifest**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
mkdir -p experiments/Stream-HLS/scripts
for k in vec_add matmul gemm attention gated_mlp moe; do
  mkdir -p experiments/Stream-HLS/$k/{src,reports,builded_artifact}
done
mkdir -p Stream-HLS/examples/pymodels/kernels
```

Create `experiments/Stream-HLS/scripts/manifest.tsv` (one kernel per line, defines run order):
```
vec_add
matmul
gemm
attention
gated_mlp
moe
```

- [ ] **Step 2: Repo-root .gitignore**

Create `/home/ubuntu/research/hls_reproduce/.gitignore`:
```
# Copied Stream-HLS build artifacts — large + regenerable (see docs spec §6/R7)
experiments/Stream-HLS/*/builded_artifact/
```

- [ ] **Step 3: Stream-HLS .gitignore — ignore pasted kernel pymodels (source of truth is experiments/)**

Append to `Stream-HLS/.gitignore`:
```
# Kernel pymodels pasted in by experiments/Stream-HLS/scripts/run_kernel.sh.
# Source of truth lives in experiments/Stream-HLS/<kernel>/src/. __init__.py is tracked.
/examples/pymodels/kernels/*.py
!/examples/pymodels/kernels/__init__.py
```

- [ ] **Step 4: Auto-discovery `__init__.py` for the kernels group**

Create `Stream-HLS/examples/pymodels/kernels/__init__.py`:
```python
"""Auto-discovered Stream-HLS benchmark group for the experiment harness.

Each sibling <kernel>.py defines a module-level CONFIG dict. We collect them into
kernels_configs, which data.py exposes as model_configs["kernels"]. Files are
pasted in by experiments/Stream-HLS/scripts/run_kernel.sh; this module just
discovers whatever is present.
"""
import os
import importlib

kernels_configs = {}
_here = os.path.dirname(__file__)
for _f in sorted(os.listdir(_here)):
    if _f.endswith(".py") and _f != "__init__.py":
        _name = _f[:-3]
        _mod = importlib.import_module(f"pymodels.kernels.{_name}")
        if hasattr(_mod, "CONFIG"):
            kernels_configs[_name] = _mod.CONFIG
```

- [ ] **Step 5: Hook the kernels group into data.py**

Append to the very end of `Stream-HLS/examples/data.py`:
```python

# --- experiment harness: auto-discovered kernels group (see pymodels/kernels) ---
from pymodels.kernels import kernels_configs  # noqa: E402
model_configs["kernels"] = kernels_configs
```

- [ ] **Step 6: vec_add pymodel (source of truth)**

Create `experiments/Stream-HLS/vec_add/src/vec_add.py`:
```python
"""vec_add bridged for Stream-HLS: element-wise A + B (M,K)."""
import torch
import torch.nn as nn


def _rt(*shape):
    # Matches Stream-HLS utils.randTensor float semantics (rand in [-1, 1)),
    # used only for HLS golden-I/O shapes (values need not match the original).
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 32, "K": 48}


class vec_add(nn.Module):
    def forward(self, A, B):
        return A + B


CONFIG = {"class": "vec_add", "config": {}, "input": (_rt(32, 48), _rt(32, 48))}


def bridge_check_io(dims):
    """Reproduce the original RNG order (seed -> A -> B) and run the bridged module."""
    M, K = dims["M"], dims["K"]
    torch.manual_seed(42)
    A = torch.randn(M, K)
    B = torch.randn(M, K)
    return vec_add()(A, B)
```

- [ ] **Step 7: vec_add origin (faithfulness reference)**

Run (copy the untouched original for provenance + as the bridge-check reference):
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/vec_add/initial_program.py \
   experiments/Stream-HLS/vec_add/src/origin.py
```

- [ ] **Step 8: Write the generic bridge_check.py**

Create `experiments/Stream-HLS/scripts/bridge_check.py`:
```python
"""Bridge faithfulness check: bridged nn.Module output == original pytorch_reference.

Usage: python bridge_check.py <kernel>
Loads experiments/Stream-HLS/<kernel>/src/<kernel>.py (the module Stream-HLS uses)
and origin.py (the untouched original), runs both at DIMS, and asserts allclose.
Pure PyTorch — independent of the STeP evaluator and of torch-mlir.
"""
import sys
import pathlib
import importlib.util
import torch

EXP_ROOT = pathlib.Path(__file__).resolve().parents[1]


def _load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    if len(sys.argv) != 2:
        print("usage: python bridge_check.py <kernel>", file=sys.stderr)
        return 2
    kernel = sys.argv[1]
    ksrc = EXP_ROOT / kernel / "src"

    mod = _load(ksrc / f"{kernel}.py", kernel)
    dims = mod.DIMS
    out = mod.bridge_check_io(dims)

    # origin.py has no `import torch` (it relied on an injected scaffold); supply it.
    ns = {"torch": torch}
    exec((ksrc / "origin.py").read_text(), ns)
    ref = ns["pytorch_reference"](dims)

    ok = bool(torch.allclose(out, ref, atol=1e-6, rtol=1e-5))
    err = (out - ref).abs().max().item()
    print(f"[bridge_check] {kernel}: allclose={ok} max_abs_err={err:.3e} shape={tuple(out.shape)}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
```

- [ ] **Step 9: Verify bridge_check passes for vec_add**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py vec_add
```
Expected: `[bridge_check] vec_add: allclose=True max_abs_err=0.000e+00 shape=(32, 48)` and exit 0.

- [ ] **Step 10: Verify the kernels group registers in Stream-HLS**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
cd Stream-HLS/examples
cp ../../experiments/Stream-HLS/vec_add/src/vec_add.py pymodels/kernels/vec_add.py
python -c "from data import model_configs; assert 'kernels' in model_configs and 'vec_add' in model_configs['kernels'], model_configs.get('kernels'); print('OK', model_configs['kernels']['vec_add']['class'])"
```
Expected: `OK vec_add`. (If torch_mlir import noise appears, that's fine — the assert is what matters.)

- [ ] **Step 11: Commit Stream-HLS-side changes on its reproduce branch**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce/Stream-HLS
git checkout reproduce
git add examples/pymodels/kernels/__init__.py examples/data.py .gitignore
git commit -m "Add auto-discovered 'kernels' benchmark group for experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

- [ ] **Step 12: Commit experiment scaffold + bump submodule pointer (hls_reproduce/main)**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
git add .gitignore Stream-HLS \
  experiments/Stream-HLS/scripts/manifest.tsv \
  experiments/Stream-HLS/scripts/bridge_check.py \
  experiments/Stream-HLS/vec_add/src/vec_add.py \
  experiments/Stream-HLS/vec_add/src/origin.py
git commit -m "Scaffold Stream-HLS kernel experiment harness + vec_add bridge

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 2: Runner + collate, validated end-to-end on vec_add

Builds the shared runner and the summary collator, then runs `vec_add` all the way through synthesis to produce a real QoR row with status `ok`.

**Files:**
- Create: `experiments/Stream-HLS/scripts/run_kernel.sh`
- Create: `experiments/Stream-HLS/scripts/collate.py`

**Interfaces:**
- Consumes: `bridge_check.py` (Task 1); pymodel files in each `<kernel>/src/`; Stream-HLS `run_streamhls.py`, `make syn`, `make summary`.
- Produces: per-kernel `experiments/Stream-HLS/<kernel>/reports/qor_row.csv` (one line: `status,<24 parse fields>`); aggregated `experiments/Stream-HLS/summary.csv`.
- Produces: `run_kernel.sh <kernel> [--no-syn]` CLI; `collate.py` (no args) regenerates `summary.csv` from all `*/reports/qor_row.csv`.

- [ ] **Step 1: Write collate.py**

Create `experiments/Stream-HLS/scripts/collate.py`:
```python
"""Aggregate per-kernel qor_row.csv files into experiments/Stream-HLS/summary.csv."""
import pathlib

EXP = pathlib.Path(__file__).resolve().parents[1]
HEADER = ["status", "design", "kernel", "top", "part", "target_ns", "estimated_ns",
          "fmax_mhz", "latency_cycles_max", "interval_max", "pipeline_type",
          "BRAM_18K", "DSP", "FF", "LUT", "URAM",
          "BRAM_pct", "DSP_pct", "FF_pct", "LUT_pct", "URAM_pct",
          "BRAM_slr_pct", "DSP_slr_pct", "FF_slr_pct", "LUT_slr_pct", "URAM_slr_pct"]


def main():
    order = []
    manifest = EXP / "scripts" / "manifest.tsv"
    if manifest.is_file():
        order = [ln.strip() for ln in manifest.read_text().splitlines() if ln.strip()]
    rows = []
    seen = set()
    for k in order + sorted(d.name for d in EXP.iterdir() if d.is_dir() and d.name != "scripts"):
        if k in seen:
            continue
        seen.add(k)
        f = EXP / k / "reports" / "qor_row.csv"
        if f.is_file():
            rows.append(f.read_text().strip())
    out = EXP / "summary.csv"
    with out.open("w") as fh:
        fh.write(",".join(HEADER) + "\n")
        for r in rows:
            fh.write(r + "\n")
    print(f"[collate] wrote {out} ({len(rows)} kernel rows)")


if __name__ == "__main__":
    main()
```

- [ ] **Step 2: Write run_kernel.sh**

Create `experiments/Stream-HLS/scripts/run_kernel.sh`:
```bash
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
```

- [ ] **Step 3: Make the runner executable**

Run:
```bash
chmod +x /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/scripts/run_kernel.sh
```

- [ ] **Step 4: Run vec_add end-to-end**

Run (synthesis takes ~10 min):
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
bash experiments/Stream-HLS/scripts/run_kernel.sh vec_add
```
Expected tail: `[run_kernel] vec_add -> status=ok` (status `csim-fail`/`syn-fail` would indicate a real Stream-HLS limitation to investigate before proceeding).

- [ ] **Step 5: Verify the artifacts and summary row**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
column -t -s, experiments/Stream-HLS/summary.csv
test -f experiments/Stream-HLS/vec_add/reports/forward_csynth.rpt && echo "RPT OK"
test -f experiments/Stream-HLS/vec_add/reports/vec_add.cpp && echo "CPP OK"
test -d experiments/Stream-HLS/vec_add/builded_artifact/mlir && echo "MLIR OK"
du -sh experiments/Stream-HLS/vec_add/builded_artifact   # should be MBs, not ~1GB
```
Expected: one data row with `status=ok` and non-empty `fmax_mhz`/`latency_cycles_max`/`LUT`; `RPT OK`, `CPP OK`, `MLIR OK`; artifact size in MBs (the multi-GB Vitis workdir + `.bin` are excluded).

- [ ] **Step 6: Commit the runner + collator + vec_add results**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/Stream-HLS/scripts/run_kernel.sh \
        experiments/Stream-HLS/scripts/collate.py \
        experiments/Stream-HLS/summary.csv \
        experiments/Stream-HLS/vec_add/reports
git commit -m "Add Stream-HLS kernel runner + collator; vec_add end-to-end QoR

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 3: matmul kernel

**Files:**
- Create: `experiments/Stream-HLS/matmul/src/matmul.py`
- Create: `experiments/Stream-HLS/matmul/src/origin.py`

**Interfaces:** Consumes Task 1/2 infra. Produces `matmul` pymodel (`DIMS`/`CONFIG`/class/`bridge_check_io`) + `matmul/reports/qor_row.csv`.

- [ ] **Step 1: Write the matmul pymodel**

Create `experiments/Stream-HLS/matmul/src/matmul.py`:
```python
"""matmul bridged for Stream-HLS: dense A @ B  (A:(M,K), B:(K,N))."""
import torch
import torch.nn as nn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 32, "K": 48, "N": 64}


class matmul(nn.Module):
    def forward(self, A, B):
        return torch.matmul(A, B)


CONFIG = {"class": "matmul", "config": {}, "input": (_rt(32, 48), _rt(48, 64))}


def bridge_check_io(dims):
    M, K, N = dims["M"], dims["K"], dims["N"]
    torch.manual_seed(42)
    A = torch.randn(M, K)
    B = torch.randn(K, N)
    return matmul()(A, B)
```

- [ ] **Step 2: Copy the original**

Run:
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/matmul/initial_program.py \
   /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/matmul/src/origin.py
```

- [ ] **Step 3: Verify bridge_check passes**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py matmul
```
Expected: `allclose=True ... shape=(32, 64)`, exit 0.

- [ ] **Step 4: Run end-to-end**

Run:
```bash
bash experiments/Stream-HLS/scripts/run_kernel.sh matmul
```
Expected: `[run_kernel] matmul -> status=ok`.

- [ ] **Step 5: Verify and commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
grep -E "^ok,.*,matmul," experiments/Stream-HLS/summary.csv && echo "ROW OK"
git add experiments/Stream-HLS/matmul/src experiments/Stream-HLS/matmul/reports experiments/Stream-HLS/summary.csv
git commit -m "Add matmul kernel to Stream-HLS experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 4: gemm kernel

The user's `gemm` source is a pure `A @ B` (identical compute to `matmul`, distinct kernel slot). Kept separate to honor the 6-kernel set.

**Files:**
- Create: `experiments/Stream-HLS/gemm/src/gemm.py`
- Create: `experiments/Stream-HLS/gemm/src/origin.py`

**Interfaces:** Consumes Task 1/2 infra. Produces `gemm` pymodel + `gemm/reports/qor_row.csv`.

- [ ] **Step 1: Write the gemm pymodel**

Create `experiments/Stream-HLS/gemm/src/gemm.py`:
```python
"""gemm bridged for Stream-HLS: dense A @ B  (A:(M,K), B:(K,N)).

The pytorch_step_correctness 'gemm' source is a pure matmul (no alpha/beta),
distinct from Stream-HLS's built-in polybench gemm.
"""
import torch
import torch.nn as nn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 32, "K": 48, "N": 64}


class gemm(nn.Module):
    def forward(self, A, B):
        return torch.matmul(A, B)


CONFIG = {"class": "gemm", "config": {}, "input": (_rt(32, 48), _rt(48, 64))}


def bridge_check_io(dims):
    M, K, N = dims["M"], dims["K"], dims["N"]
    torch.manual_seed(42)
    A = torch.randn(M, K)
    B = torch.randn(K, N)
    return gemm()(A, B)
```

- [ ] **Step 2: Copy the original**

Run:
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/gemm/initial_program.py \
   /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/gemm/src/origin.py
```

- [ ] **Step 3: Verify bridge_check passes**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py gemm
```
Expected: `allclose=True ... shape=(32, 64)`, exit 0.

- [ ] **Step 4: Run end-to-end**

Run:
```bash
bash experiments/Stream-HLS/scripts/run_kernel.sh gemm
```
Expected: `[run_kernel] gemm -> status=ok`.

- [ ] **Step 5: Verify and commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
grep -E "^ok,.*,gemm," experiments/Stream-HLS/summary.csv && echo "ROW OK"
git add experiments/Stream-HLS/gemm/src experiments/Stream-HLS/gemm/reports experiments/Stream-HLS/summary.csv
git commit -m "Add gemm kernel to Stream-HLS experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 5: attention kernel (SDPA)

**Files:**
- Create: `experiments/Stream-HLS/attention/src/attention.py`
- Create: `experiments/Stream-HLS/attention/src/origin.py`

**Interfaces:** Consumes Task 1/2 infra. Produces `attention` pymodel + `attention/reports/qor_row.csv`. May land at `lower-fail` if torch-mlir cannot lower `exp`/row-sum — record whatever it produces.

- [ ] **Step 1: Write the attention pymodel**

Create `experiments/Stream-HLS/attention/src/attention.py`:
```python
"""attention bridged for Stream-HLS: SDPA core with exp-normalize softmax.

  scores = Q @ K^T ; e = exp(scores) ; out = (e @ V) / e.sum(-1, keepdim=True)
  Q:(M,D), K:(N,D), V:(N,D) -> out:(M,D)
"""
import torch
import torch.nn as nn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"M": 4, "N": 4, "D": 8}


class attention(nn.Module):
    def forward(self, Q, K, V):
        scores = Q @ K.transpose(-2, -1)
        e = torch.exp(scores)
        return (e @ V) / e.sum(dim=-1, keepdim=True)


CONFIG = {"class": "attention", "config": {}, "input": (_rt(4, 8), _rt(4, 8), _rt(4, 8))}


def bridge_check_io(dims):
    M, N, D = dims["M"], dims["N"], dims["D"]
    torch.manual_seed(42)
    Q = torch.randn(M, D)
    K = torch.randn(N, D)
    V = torch.randn(N, D)
    return attention()(Q, K, V)
```

- [ ] **Step 2: Copy the original**

Run:
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/attention/initial_program.py \
   /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/attention/src/origin.py
```

- [ ] **Step 3: Verify bridge_check passes**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py attention
```
Expected: `allclose=True ... shape=(4, 8)`, exit 0. (The original uses `K.T`; `K.transpose(-2,-1)` is identical for 2-D.)

- [ ] **Step 4: Run end-to-end**

Run:
```bash
bash experiments/Stream-HLS/scripts/run_kernel.sh attention
```
Expected: a recorded status (`ok` if it synthesizes; otherwise `lower-fail`/`sched-fail`/`csim-fail` — a real Stream-HLS data point, not a harness bug). If `lower-fail`, inspect `experiments/Stream-HLS/attention/reports/generate.log` for the torch-mlir error and note it.

- [ ] **Step 5: Verify and commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
grep -E ",attention," experiments/Stream-HLS/summary.csv && echo "ROW OK"
git add experiments/Stream-HLS/attention/src experiments/Stream-HLS/attention/reports experiments/Stream-HLS/summary.csv
git commit -m "Add attention (SDPA) kernel to Stream-HLS experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 6: gated_mlp kernel (SwiGLU)

**Files:**
- Create: `experiments/Stream-HLS/gated_mlp/src/gated_mlp.py`
- Create: `experiments/Stream-HLS/gated_mlp/src/origin.py`

**Interfaces:** Consumes Task 1/2 infra. Produces `gated_mlp` pymodel + `gated_mlp/reports/qor_row.csv`. RNG order seed→gate→up→down→x is preserved so weights match the original.

- [ ] **Step 1: Write the gated_mlp pymodel**

Create `experiments/Stream-HLS/gated_mlp/src/gated_mlp.py`:
```python
"""gated_mlp bridged for Stream-HLS: SwiGLU  down(silu(gate(x)) * up(x)).

x:(B,D); gate/up: Linear(D,F,bias=False); down: Linear(F,D,bias=False).
__init__ creates gate, up, down in that order so the RNG sequence
(seed -> gate -> up -> down -> x) matches the original reference exactly.
"""
import torch
import torch.nn as nn
import torch.nn.functional as Fn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"B": 4, "D": 32, "F": 48}


class gated_mlp(nn.Module):
    def __init__(self, D, F):
        super().__init__()
        self.gate = nn.Linear(D, F, bias=False)
        self.up = nn.Linear(D, F, bias=False)
        self.down = nn.Linear(F, D, bias=False)

    def forward(self, x):
        return self.down(Fn.silu(self.gate(x)) * self.up(x))


CONFIG = {"class": "gated_mlp", "config": {"D": 32, "F": 48}, "input": (_rt(4, 32),)}


def bridge_check_io(dims):
    B, D, F = dims["B"], dims["D"], dims["F"]
    torch.manual_seed(42)
    m = gated_mlp(D, F)
    x = torch.randn(B, D)
    return m(x)
```

- [ ] **Step 2: Copy the original**

Run:
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/gated_mlp/initial_program.py \
   /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/gated_mlp/src/origin.py
```

- [ ] **Step 3: Verify bridge_check passes**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py gated_mlp
```
Expected: `allclose=True ... shape=(4, 32)`, exit 0. (If `allclose=False`, the RNG order in the bridged module does not match the original — recheck the gate/up/down/x construction order before proceeding.)

- [ ] **Step 4: Run end-to-end**

Run:
```bash
bash experiments/Stream-HLS/scripts/run_kernel.sh gated_mlp
```
Expected: a recorded status (`ok` expected; `silu` is supported by torch-mlir).

- [ ] **Step 5: Verify and commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
grep -E ",gated_mlp," experiments/Stream-HLS/summary.csv && echo "ROW OK"
git add experiments/Stream-HLS/gated_mlp/src experiments/Stream-HLS/gated_mlp/reports experiments/Stream-HLS/summary.csv
git commit -m "Add gated_mlp (SwiGLU) kernel to Stream-HLS experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 7: moe kernel (routed top-k)

**Files:**
- Create: `experiments/Stream-HLS/moe/src/moe.py`
- Create: `experiments/Stream-HLS/moe/src/origin.py`

**Interfaces:** Consumes Task 1/2 infra. Produces `moe` pymodel + `moe/reports/qor_row.csv`. **Expected to land at `lower-fail`** (data-dependent `torch.topk`/`torch.where` are not statically lowerable by torch-mlir) — that is the intended result.

- [ ] **Step 1: Write the moe pymodel**

Create `experiments/Stream-HLS/moe/src/moe.py`:
```python
"""moe bridged for Stream-HLS: routed top-k SwiGLU mixture-of-experts.

Expert weights live in __init__ (created gate_w[*], up_w[*], down_w[*] in order);
x and router_w follow at call time. This matches the original RNG order
(seed -> gate_w -> up_w -> down_w -> x -> router_w). The router (topk/where) is
data-dependent and is expected to defeat torch-mlir lowering (status lower-fail).
"""
import torch
import torch.nn as nn
import torch.nn.functional as Fn


def _rt(*shape):
    return torch.rand(*shape, dtype=torch.float32) * 2 - 1


DIMS = {"B": 4, "D": 16, "F": 32, "n_experts": 2, "n_active": 1}


class moe(nn.Module):
    def __init__(self, D, F, n_experts, n_active):
        super().__init__()
        self.n_experts = n_experts
        self.n_active = n_active
        self.gate_w = nn.ParameterList([nn.Parameter(torch.randn(D, F)) for _ in range(n_experts)])
        self.up_w = nn.ParameterList([nn.Parameter(torch.randn(D, F)) for _ in range(n_experts)])
        self.down_w = nn.ParameterList([nn.Parameter(torch.randn(F, D)) for _ in range(n_experts)])

    def forward(self, x, router_w):
        logits = x @ router_w
        vals, idx = torch.topk(logits, self.n_active, dim=-1)
        w = torch.softmax(vals, dim=-1)
        B, D = x.shape
        y = torch.zeros(B, D)
        for i in range(self.n_experts):
            rows, pos = torch.where(idx == i)
            if len(rows) == 0:
                continue
            proj = Fn.silu(x[rows] @ self.gate_w[i]) * (x[rows] @ self.up_w[i])
            y[rows] += (proj @ self.down_w[i]) * w[rows, pos, None]
        return y


CONFIG = {"class": "moe", "config": {"D": 16, "F": 32, "n_experts": 2, "n_active": 1},
          "input": (_rt(4, 16), _rt(16, 2))}


def bridge_check_io(dims):
    torch.manual_seed(42)
    m = moe(dims["D"], dims["F"], dims["n_experts"], dims["n_active"])
    x = torch.randn(dims["B"], dims["D"])
    router_w = torch.randn(dims["D"], dims["n_experts"])
    return m(x, router_w)
```

- [ ] **Step 2: Copy the original**

Run:
```bash
cp /home/ubuntu/research/evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/moe/initial_program.py \
   /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/moe/src/origin.py
```

- [ ] **Step 3: Verify bridge_check passes (pure PyTorch must still match)**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
python experiments/Stream-HLS/scripts/bridge_check.py moe
```
Expected: `allclose=True ... shape=(4, 16)`, exit 0. The rewrite is faithful even though Stream-HLS will later reject it.

- [ ] **Step 4: Run end-to-end (expect lower-fail)**

Run:
```bash
bash experiments/Stream-HLS/scripts/run_kernel.sh moe
```
Expected: `[run_kernel] moe -> status=lower-fail` (or `sched-fail`). Confirm the cause:
```bash
grep -iE "error|topk|where|unsupported|fail" experiments/Stream-HLS/moe/reports/generate.log | head
```
Expected: a torch-mlir / lowering error mentioning the dynamic routing op. This is the intended "Stream-HLS cannot handle this kernel" data point.

- [ ] **Step 5: Verify and commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
grep -E ",moe," experiments/Stream-HLS/summary.csv && echo "ROW OK"
git add experiments/Stream-HLS/moe/src experiments/Stream-HLS/moe/reports experiments/Stream-HLS/summary.csv
git commit -m "Add moe (routed top-k) kernel to Stream-HLS experiment harness

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

### Task 8: Sweep runner + README + final summary

Ties it together: a one-command sweep over all kernels (re-runnable), a README, and the final aggregated table.

**Files:**
- Create: `experiments/Stream-HLS/scripts/run_all.sh`
- Create: `experiments/Stream-HLS/scripts/README.md`

**Interfaces:** Consumes `run_kernel.sh`, `collate.py`, `manifest.tsv`. Produces `run_all.sh` CLI and a finalized `summary.csv`.

- [ ] **Step 1: Write run_all.sh**

Create `experiments/Stream-HLS/scripts/run_all.sh`:
```bash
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
```

- [ ] **Step 2: Make it executable**

Run:
```bash
chmod +x /home/ubuntu/research/hls_reproduce/experiments/Stream-HLS/scripts/run_all.sh
```

- [ ] **Step 3: Write the README**

Create `experiments/Stream-HLS/scripts/README.md`:
```markdown
# Stream-HLS Kernel Experiment Harness

Bridges the PyTorch kernels from
`evolve_agents/benchmarks/fpga_sim/pytorch_step_correctness/` into Stream-HLS's
PyTorch→HLS flow and collects QoR + a landing status per kernel.

## Run

```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
bash experiments/Stream-HLS/scripts/run_all.sh           # all kernels, full synth
bash experiments/Stream-HLS/scripts/run_kernel.sh gemm   # one kernel
bash experiments/Stream-HLS/scripts/run_kernel.sh gemm --no-syn  # skip synthesis
```

Override part/clock: `HLS_PART=xcu280-fsvh2892-2L-e HLS_PERIOD=3.33 bash scripts/run_kernel.sh gemm`.

## Layout

- `<kernel>/src/` — bridged pymodel (`nn.Module` + `CONFIG` + `DIMS` + `bridge_check_io`) and `origin.py` (the untouched original). Source of truth; pasted into `Stream-HLS/examples/pymodels/kernels/` at run time.
- `<kernel>/reports/` — `forward_csynth.rpt`, generated `.cpp`, `generate.log`, `qor_row.csv`.
- `<kernel>/builded_artifact/` — copied design (`mlir/`, `hls/src`, tcl, logs); the multi-GB Vitis workdir + `.bin` are excluded. Gitignored.
- `summary.csv` — one row per kernel: `status` + QoR (Fmax, cycles, LUT/FF/DSP/BRAM/URAM + util% + per-SLR %).

## Status values

`bridge-fail` (rewrite ≠ original) · `lower-fail` (torch-mlir can't lower) ·
`sched-fail` (AMPL/Gurobi or emission) · `csim-fail` (functional mismatch) ·
`syn-fail` (Vitis synthesis) · `ok` (synthesized, QoR collected).

`moe` is expected at `lower-fail` (data-dependent top-k routing).
```

- [ ] **Step 4: Re-run the full sweep to produce the canonical summary**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
bash experiments/Stream-HLS/scripts/run_all.sh
```
Expected: a printed table with a row per kernel — `ok` for vec_add/matmul/gemm (and likely gated_mlp/attention), `lower-fail` for moe. Every kernel has a non-empty status.

- [ ] **Step 5: Verify completeness**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
python - <<'PY'
import csv
rows = list(csv.DictReader(open("experiments/Stream-HLS/summary.csv")))
ks = {r["kernel"] for r in rows}
expect = {"vec_add", "matmul", "gemm", "attention", "gated_mlp", "moe"}
missing = expect - ks
assert not missing, f"missing kernels: {missing}"
for r in rows:
    assert r["status"], f"empty status for {r['kernel']}"
    print(f"{r['kernel']:<12} {r['status']:<10} Fmax={r['fmax_mhz'] or '-':<8} cyc={r['latency_cycles_max'] or '-':<8} LUT={r['LUT'] or '-'}")
print("ALL 6 KERNELS PRESENT WITH STATUS")
PY
```
Expected: 6 lines + `ALL 6 KERNELS PRESENT WITH STATUS`.

- [ ] **Step 6: Commit**

Run:
```bash
cd /home/ubuntu/research/hls_reproduce
git add experiments/Stream-HLS/scripts/run_all.sh \
        experiments/Stream-HLS/scripts/README.md \
        experiments/Stream-HLS/summary.csv \
        experiments/Stream-HLS/*/reports
git commit -m "Add sweep runner + README; finalize Stream-HLS kernel QoR summary

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>"
```

---

## Notes for the implementer

- **Synthesis is slow (~10 min/design) and needs the AMPL academic license + Vitis 2025.2.** If `ampl` is missing or the license expired, generation/scheduling fails — fix the env (see `docs/Stream-HLS/how-to-run.md`) rather than the harness.
- **A non-`ok` status is often a real result, not a bug.** Only treat it as a harness bug if `bridge_check` passed but the failure is clearly in the runner's plumbing (wrong path, missing copy). Otherwise record it and read the relevant `generate.log` / `logs/syn.log`.
- **Re-runs are idempotent.** `run_kernel.sh` overwrites the pasted pymodel, regenerates the design (Stream-HLS reuses/overwrites its `designs/` dir), and `rsync --delete` keeps `builded_artifact/` clean. `collate.py` rebuilds `summary.csv` from scratch each time.
- **Toolchain drift (R8):** Vitis 2025.2 vs the paper's 2023.2 — QoR is in the same ballpark, not bit-identical. Report what was actually run.
```
