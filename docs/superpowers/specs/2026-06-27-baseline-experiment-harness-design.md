# Baseline Experiment Harness — Six Kernels × Four Frameworks

**Date:** 2026-06-27
**Status:** Approved (design)
**Topic:** Extend `experiments/` so all six local kernels run through all four HLS
frameworks (Stream-HLS, ScaleHLS, HIDA, Allo) from a single PyTorch source, with a
unified harness, a combined results table, and a systematic how-to doc.

---

## 1. Background & motivation

`reproduce/` already reproduces each of the four frameworks end-to-end on a single
kernel (`gemm`) through that framework's **native** frontend (PyTorch for Stream-HLS,
C + `cgeist` for ScaleHLS/HIDA, hand-written Allo DSL for Allo). It is a "does the
toolchain work" check, one example per framework.

`experiments/` is the six-kernel study. Today only `experiments/Stream-HLS/` is built
out: six kernels (`vec_add, matmul, gemm, attention, gated_mlp, moe`), each as a
PyTorch `nn.Module` bridged from a canonical original, driven by a per-framework
`scripts/` harness that records a landing status + QoR per kernel. The other three
frameworks have only a manually-run `gemm/`.

**Goal:** run all six kernels through all four frameworks and collect a combined
results table, plus one systematic doc.

**Key enabling fact (verified against the repos):** all four frameworks accept a
**PyTorch frontend**, so a single canonical `nn.Module` per kernel can feed all four:

| Framework | PyTorch frontend | Mechanism |
|---|---|---|
| Stream-HLS | yes (already used) | torch-mlir → MLIR → AMPL/Gurobi scheduler → HLS C++ |
| ScaleHLS | yes | torch-mlir → `scalehls-opt -scaleflow-pytorch-pipeline` → `scalehls-translate` |
| HIDA | yes | torch-mlir → `scalehls-opt -hida-pytorch-pipeline` → `scalehls-translate` |
| Allo | yes | `allo.frontend.from_pytorch` (torch.fx → Allo DSL), `target="vhls"` |

This makes the existing Stream-HLS pymodels the **single source of truth** for every
framework. Note this is **new work**: the ScaleHLS/HIDA/Allo torch paths were not
exercised by `reproduce/` (which used their C/DSL frontends).

## 2. Goals / non-goals

**Goals**
- One canonical PyTorch module per kernel, shared by all four frameworks.
- A unified harness: `run.sh <framework> <kernel>` + `run_all.sh`, with per-framework
  adapters and one combined `summary.csv`.
- Run the full 6×4 matrix; commit curated reports + the combined summary.
- One systematic doc: `docs/how-to-run-baseline-experiment.md`, covering all four,
  superseding the current `experiments/Stream-HLS/scripts/README.md`.

**Non-goals**
- Matching the papers' published QoR numbers (same stance as `docs/how-to-reproduce.md`).
- Replacing or modifying `reproduce/` (the single-example reproductions stay).
- Making every matrix cell succeed. Non-`ok` cells (e.g. `moe`) are recorded results,
  not blockers.
- Retaining the richer per-SLR / util% columns from today's Stream-HLS `summary.csv`.

## 3. Directory layout

Canonical source is shared; outputs are grouped framework-then-kernel at the top level
of `experiments/`.

```
experiments/
  kernels/<kernel>/src/{<kernel>.py, origin.py}   # single source of truth (moved from Stream-HLS)
  scripts/                                          # unified harness (NEW)
    run.sh <framework> <kernel> [--no-cosim]
    run_all.sh [--no-cosim]
    adapters/{streamhls,scalehls,hida,allo}.sh
    bridge_check.py        # moved from Stream-HLS/scripts
    gen_tb.py              # NEW: golden data + testbench for scalehls/hida
    collate.py             # writes combined summary.csv
    manifest.tsv           # kernel list (vec_add, matmul, gemm, attention, gated_mlp, moe)
  common/vitis/{run_hls.sh, hls.tcl, README.md}   # existing shared Vitis driver
  reports/<framework>/<kernel>/                    # curated reports (committed)
  builded_artifact/<framework>/<kernel>/           # copied design (gitignored)
  summary.csv                                       # ONE combined table (committed)
```

- **Framework keys are lowercase** everywhere: `streamhls, scalehls, hida, allo`
  (matching `reproduce/summary.csv`). The current `experiments/Stream-HLS/` directory
  dissolves into `experiments/kernels/` (source) + `experiments/reports/streamhls/` +
  `experiments/builded_artifact/streamhls/`.
- `reports/<fw>/<kernel>/` holds: `forward_csynth.rpt`, the emitted `.cpp`,
  `generate.log` / `gen.log`, `qor_row.csv`.
- `builded_artifact/` is gitignored; the multi-GB Vitis workdir and `.bin` files are
  excluded from what gets copied there.

## 4. Data flow (per framework × kernel)

1. **bridge check** — `bridge_check.py <kernel>`: load
   `kernels/<kernel>/src/<kernel>.py`, run at `DIMS`, assert `allclose` against
   `origin.py`'s reference. Failure → status `bridge-fail`.
2. **adapter** — ingest the *same* pymodel via the framework's torch frontend, emit
   HLS C++ into an `hls/` work dir:
   - `streamhls` — `run_streamhls.py -b kernels -k <kernel> -O5` (existing path:
     torch-mlir → AMPL/Gurobi scheduler → HLS C++ + native g++ csim).
   - `scalehls` — torch-mlir → `scalehls-opt -scaleflow-pytorch-pipeline` →
     `scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives`.
   - `hida` — same as scalehls but `-hida-pytorch-pipeline`.
   - `allo` — `allo.frontend.from_pytorch(model, example_inputs, target="vhls",
     mode=...)`, which generates an Allo project (kernel + host/testbench + tcl).
3. **Vitis HLS**:
   - `scalehls`, `hida`, `allo` → `common/vitis/run_hls.sh <hls_dir> toCosim`
     (csim + csynth + cosim), `-flow_target vivado`, top `forward`.
     *(Allo: if its own generated tcl is preferred over the shared driver, the adapter
     may use it; decided during implementation — see open question O3.)*
   - `streamhls` → Stream-HLS's own `examples/scripts/run_hls.sh` (its emitted design
     differs and ships its own cosim testbench reading golden data via `PRJ_PATH`).
4. **status + collate** — adapter emits a landing status; `collate.py` appends one row
   to the combined `summary.csv` and writes `reports/<fw>/<kernel>/qor_row.csv`.

## 5. Testbench + golden data

csim/cosim need a testbench feeding golden inputs and checking golden outputs. Two
frameworks already self-generate this:

- **streamhls** — generates its own testbench + golden data (native g++ csim; cosim
  testbench reads golden via `PRJ_PATH`). Used as-is.
- **allo** — `from_pytorch(..., mode="csim"/"cosim")` generates its own host/testbench
  + data. Used as-is.

**scalehls / hida** emit a bare HLS top (`forward(...)`) with no testbench, so the
harness must supply one:

- **`scripts/gen_tb.py`** (shared by the scalehls + hida adapters):
  1. Load the canonical pymodel, run at `DIMS` with a fixed seed → dump golden inputs
     and expected output (flattened row-major float32) to data files.
  2. Emit `<kernel>_tb.cpp` that calls the emitted top with those inputs and compares
     against golden within tolerance (`atol/rtol` matching `bridge_check.py`), printing
     a csim PASS/FAIL line the harness greps. The same tb + data drive cosim.

**Risk — emitted top signature is unverified for the torch path.** The argument order,
which tensors become args vs. inlined constants, and how `nn.Linear` weights are
handled are determined by the torch-mlir → scalehls lowering. `reproduce/` used the C
frontend for scalehls/hida, so the torch-path signature is not yet known.
`gen_tb.py` must **introspect the emitted signature**, not assume it.

**Mitigation — `gemm` signature spike is the first implementation task** (§7 step 4):
emit `gemm` through the scalehls + hida torch pipelines, inspect the actual `forward(...)`
signature, build `gen_tb.py` to match, then generalize. If signatures vary awkwardly
per kernel (e.g. weights-as-constants), adapt `gen_tb.py` then.

## 6. Status taxonomy + summary schema

**Landing status** (first failing stage wins):

| status | meaning |
|---|---|
| `bridge-fail` | pymodel output ≠ `origin.py` reference |
| `import-fail` | torch frontend can't ingest/lower (torch-mlir for shls/scalehls/hida; torch.fx for allo) |
| `opt-fail` | pipeline/scheduler/emit failed (`scalehls-opt`/`-translate`, Stream-HLS AMPL-Gurobi, allo `customize`) |
| `csim-fail` | functional mismatch vs golden |
| `syn-fail` | Vitis csynth failed |
| `cosim-fail` | RTL co-sim failed/mismatch |
| `ok` | csim + csynth + cosim all passed, QoR collected |

**Combined `experiments/summary.csv`** — one row per (framework, kernel), up to 24 rows:

```
status,framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM,URAM
```

- `csim`/`cosim` ∈ {PASS, FAIL, NA}.
- QoR fields (`latency_cycles, II, LUT, FF, DSP, BRAM, URAM`) empty when the kernel
  didn't reach synthesis.
- Richer per-SLR / util% columns are intentionally dropped.

## 7. Implementation plan (high level)

1. **Migrate layout** — move `experiments/Stream-HLS/<kernel>/src/` →
   `experiments/kernels/<kernel>/src/`; relocate existing streamhls reports/artifacts
   to `reports/streamhls/` + `builded_artifact/streamhls/`; preserve the existing gemm
   results for allo/scalehls/hida if reusable, then remove the old per-framework
   `<kernel>/` trees. Update `.gitignore` for the new `builded_artifact/` path.
2. **Allo env** — install a torch compatible with `allo.frontend` (torch.fx) into the
   allo conda env; record the version in the doc and env notes.
3. **Shared harness** — `scripts/run.sh`, `run_all.sh`, moved `bridge_check.py`,
   `collate.py`, `manifest.tsv`, combined `summary.csv` writer.
4. **gemm signature spike** (scalehls + hida torch path) → finalize `gen_tb.py`.
5. **Four adapters** — `adapters/{streamhls,scalehls,hida,allo}.sh`, each:
   pymodel → framework → HLS dir → Vitis (`toCosim`, cosim ON) → status.
6. **Run the full 6×4 matrix**; commit `reports/` + combined `summary.csv`.
7. **Write `docs/how-to-run-baseline-experiment.md`** — layout map, one-command run,
   per-framework env/prereqs, status taxonomy, summary schema, per-framework flow
   notes, known failures. Delete `experiments/Stream-HLS/scripts/README.md` (its dir
   dissolves).

## 8. Synthesis configuration

- Part: `xcvu47p-fsvh2892-2-e`, clock `4.0 ns` (250 MHz).
- Flow target: `vivado` (already the default in `common/vitis/hls.tcl`).
- Task: `toCosim` (csim + csynth + cosim) — **cosim ON by default**; `--no-cosim`
  drops to csim + csynth.
- Driver: `common/vitis/run_hls.sh` for scalehls/hida/allo; Stream-HLS uses its own.
- Vitis HLS 2025.2 via `vitis-run --mode hls` (no `vitis_hls` binary on this machine).

## 9. Expectations (recorded, not blockers)

- `moe` likely `import-fail` across all four (data-dependent top-k routing / `aten.where`).
- Some `attention` / `gated_mlp` cells may hit `import-fail` or `opt-fail` depending on
  per-framework op coverage — Allo's torch.fx op set is narrower (`matmul, softmax,
  gelu, linear, layernorm, ...`; no `where`/top-k).
- A matrix with non-`ok` cells is a valid, complete result.

## 10. Open questions (resolve during implementation)

- **O1** — exact torch version for the allo env and whether the shared pymodels trace
  cleanly through `allo.frontend` (torch.fx). Reconcile against what streamhls /
  scalehls / hida torch-mlir builds expect if the same interpreter is shared.
- **O2** — whether `gen_tb.py` can produce one tb shape for all scalehls/hida kernels,
  or needs per-kernel handling for weight-bearing modules (`nn.Linear`).
- **O3** — for Allo, prefer its own generated tcl/testbench vs. routing the emitted
  kernel through the shared `common/vitis/run_hls.sh`. Decide after seeing what
  `from_pytorch(target="vhls")` produces.
