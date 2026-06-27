# How to Run the Baseline Experiments — Six Kernels × Four Frameworks

Runs all six local kernels (`vec_add, matmul, gemm, attention, gated_mlp, moe`)
through all four HLS frameworks (`streamhls, scalehls, hida, allo`) from a **single
PyTorch source per kernel**, recording a landing status + QoR per cell.

This complements `docs/how-to-reproduce.md` (which reproduces each framework on `gemm`
through its *native* frontend). Here, every framework ingests the **same** PyTorch
`nn.Module` via its PyTorch frontend:

| Framework | PyTorch frontend | Mechanism |
|---|---|---|
| streamhls | yes | torch-mlir → AMPL/Gurobi scheduler → HLS C++ (native g++ csim) |
| scalehls  | yes | torch-mlir (LINALG_ON_TENSORS) → `scalehls-opt -scaleflow-pytorch-pipeline` → `scalehls-translate` |
| hida      | yes | torch-mlir → `scalehls-opt -hida-pytorch-pipeline -emit-vitis-directives` |
| allo      | yes | `allo.frontend.from_pytorch(target="vhls")` (torch.fx → Allo IR) |

## Run it

```bash
cd /home/ubuntu/research/hls_reproduce
bash experiments/scripts/run_all.sh                 # full 6×4 matrix, cosim ON
bash experiments/scripts/run_all.sh --no-cosim      # faster: csim + csynth only
bash experiments/scripts/run.sh scalehls gemm       # one cell (cosim ON)
bash experiments/scripts/run.sh allo vec_add --no-cosim
```

`run_all.sh` runs every (framework, kernel) cell and writes the combined
`experiments/summary.csv`. Failures are recorded as a status, never fatal.

## Layout

- `experiments/kernels/<kernel>/src/{<kernel>.py,origin.py}` — canonical source of truth
  (one PyTorch module per kernel; `origin.py` is the untouched reference).
- `experiments/scripts/` — unified harness:
  - `run.sh <fw> <kernel> [--no-cosim]`, `run_all.sh`, `lib.sh`, `manifest.tsv`
  - `bridge_check.py` (module == origin), `gen_inputs.py` (golden data),
    `emit_mlir.py` (torch-mlir for scalehls/hida), `gen_tb.py` (scalehls/hida testbench),
    `allo_gen.py` (allo from_pytorch), `parse_qor.py`, `collate.py`
  - `adapters/{streamhls,scalehls,hida,allo}.sh` — per-framework flow
- `experiments/common/vitis/` — shared Vitis driver (`run_hls.sh` + `hls.tcl`), used by
  scalehls/hida/allo. Tasks: `csim`, `syn`, `csimsyn`, `cosim`, `toCosim`.
- `experiments/reports/<fw>/<kernel>/` — curated outputs: `row.csv`, `run.log`,
  `forward_csynth.rpt`, emitted `.cpp` (committed).
- `experiments/builded_artifact/<fw>/<kernel>/` — full design / Vitis workdir (gitignored).
- `experiments/summary.csv` — combined table (committed).

## Per-framework flow

- **streamhls** — pymodel pasted into `Stream-HLS/examples/pymodels/kernels/`, then
  `run_streamhls.py -b kernels -k <kernel> -O5` lowers + runs native g++ csim; csynth/cosim
  via Stream-HLS's own `examples/scripts/run_hls.sh` (its cosim testbench reads golden data
  via `PRJ_PATH`). Top `forward`.
- **scalehls / hida** — `emit_mlir.py` emits LINALG_ON_TENSORS MLIR (module built under
  seed 42), `scalehls-opt` runs the pytorch pipeline, `scalehls-translate` emits HLS C++.
  `gen_tb.py` builds a testbench from golden data; Vitis via `common/vitis/run_hls.sh`.
- **allo** — `allo_gen.py` calls `from_pytorch(target="vhls")` (weights baked as globals),
  `gen_tb.py` writes `host.cpp`, the part/clock in `run.tcl` are rewritten to the common
  target, and `vitis-run --mode hls` drives it.

## Golden data & testbenches

`gen_inputs.py` builds the module under seed 42 (matching `bridge_check_io`), runs one
forward pass, and dumps inputs, weights, and the expected output as `.dat` files so they
are mutually consistent. For scalehls/hida, `gen_tb.py` maps the emitted top signature
positionally — `[inputs | output (+accumulator aliases) | externalized weights]` — and
compares the output to golden within `atol=rtol=1e-2`. streamhls and allo carry their own
golden/testbench mechanisms (allo via the generated `host.cpp`).

## Synthesis target

`xcvu47p-fsvh2892-2-e @ 4.0 ns` (250 MHz), `-flow_target vivado`, task `toCosim`
(csim + csynth + cosim — **cosim ON by default**; `--no-cosim` → csim + csynth via the
`csimsyn` task). Vitis HLS 2025.2 via `vitis-run --mode hls` (no `vitis_hls` binary).

## Status values

`bridge-fail` · `import-fail` · `opt-fail` · `csim-fail` · `syn-fail` · `cosim-fail` · `ok`
(first failing stage wins).

Known/expected non-`ok` outcomes (observed — see the table below):
- `moe` — `import-fail` everywhere (data-dependent top-k / `where`; torch.fx `len` in allo).
- `allo` has the narrowest frontend (torch.fx): `attention` (uses `exp`) and `gated_mlp`
  (uses `silu`) `import-fail`; it cleanly covers the elementwise/matmul kernels (`ok`).
- scalehls/hida `gemm` & `matmul` — **csim PASS but cosim FAIL**. ScaleHLS splits the
  output accumulator into separate read/write ports that must alias one memory; the
  auto-testbench aliases them (so csim passes), but Vitis cosim treats the two ports as
  distinct and replays them independently, so the C-TB step fails. This is a
  harness/testbench limitation, not a framework synthesis limitation — csynth QoR is
  still collected.
- scalehls/hida `attention` — `csim-fail`, numerically *borderline*: the HLS softmax/exp
  output differs from the PyTorch golden by ~`1e-2` on a handful of elements (the
  mismatch count is build-nondeterministic right at the tolerance).
- scalehls/hida `gated_mlp` — `csim-fail` with QoR: the auto-testbench cannot reliably map
  ScaleHLS's externalized-weight + multi-accumulator signature (QoR via csynth-only
  fallback).
- streamhls — `ok` on all five expressible kernels (csim+cosim PASS); only `moe` fails.

## summary.csv schema

`status,framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM,URAM`
(`csim`/`cosim` ∈ {PASS, FAIL, NA}; QoR fields empty when synthesis wasn't reached.)

Latest run (cosim ON; `xcvu47p-fsvh2892-2-e @ 4.0 ns`):

| status | framework | kernel | csim | cosim | latency_cycles | II | LUT | FF | DSP | BRAM | URAM |
|---|---|---|---|---|---|---|---|---|---|---|---|
| ok | streamhls | vec_add | PASS | PASS | 202 | 192 | 2690 | 3594 | 16 | 8 | 0 |
| ok | streamhls | matmul | PASS | PASS | 3101 | 3072 | 11423 | 21024 | 160 | 16 | 0 |
| ok | streamhls | gemm | PASS | PASS | 3101 | 3072 | 11423 | 21024 | 160 | 16 | 0 |
| ok | streamhls | attention | PASS | PASS | 179 | 128 | 4096 | 2682 | 19 | 0 | 0 |
| ok | streamhls | gated_mlp | PASS | PASS | 1201 | 1154 | 20000 | 25295 | 212 | 48 | 0 |
| import-fail | streamhls | moe | PASS | NA | | | | | | | |
| ok | scalehls | vec_add | PASS | PASS | 5022 | 4992 | 1424 | 865 | 3 | 6 | 0 |
| cosim-fail | scalehls | matmul | PASS | FAIL | 233482 | 233472 | 2060 | 1071 | 5 | 8 | 0 |
| cosim-fail | scalehls | gemm | PASS | FAIL | 233482 | 233472 | 2060 | 1071 | 5 | 8 | 0 |
| csim-fail | scalehls | attention | FAIL | NA | 1269 | 1248 | 4456 | 2201 | 19 | 21 | 0 |
| csim-fail | scalehls | gated_mlp | FAIL | NA | 59212 | 59213 | 6519 | 4604 | 40 | 17 | 0 |
| import-fail | scalehls | moe | NA | NA | | | | | | | |
| ok | hida | vec_add | PASS | PASS | 1968 | 1872 | 7988 | 8096 | 16 | 2 | 0 |
| cosim-fail | hida | matmul | PASS | FAIL | 15129 | 14976 | 10004 | 10597 | 40 | 3 | 0 |
| cosim-fail | hida | gemm | PASS | FAIL | 15129 | 14976 | 10004 | 10597 | 40 | 3 | 0 |
| csim-fail | hida | attention | FAIL | NA | 568 | 560 | 8099 | 6811 | 64 | 0 | 0 |
| csim-fail | hida | gated_mlp | FAIL | NA | 10684 | 10685 | 31621 | 26677 | 304 | 3 | 0 |
| import-fail | hida | moe | NA | NA | | | | | | | |
| ok | allo | vec_add | PASS | PASS | 1544 | 1536 | 438 | 434 | 2 | 0 | 0 |
| ok | allo | matmul | PASS | PASS | 51523 | 51524 | 4935 | 6102 | 10 | 0 | 0 |
| ok | allo | gemm | PASS | PASS | 51523 | 51524 | 4935 | 6102 | 10 | 0 | 0 |
| import-fail | allo | attention | NA | NA | | | | | | | |
| import-fail | allo | gated_mlp | NA | NA | | | | | | | |
| import-fail | allo | moe | NA | NA | | | | | | | |

(Regenerate anytime with `bash experiments/scripts/run_all.sh`; numbers match if the toolchain is unchanged. `streamhls` gemm/matmul use Stream-HLS's full design and aren't directly comparable to the 32×48×64 used by the others.)

## Prerequisites

Per-framework conda envs + LLVM builds (see `env/<fw>.sh` and the specs under
`docs/superpowers/specs/`). Vitis HLS 2025.2 at `/opt/Xilinx/2025.2`. AMPL/Gurobi license
for streamhls; Gurobi WLS license for allo. PyTorch frontends require, per env:
- `scalehls`, `hida`: `torch==2.2.0.dev20231204+cpu` + `torch-mlir==20231229.1067` + `numpy<2`
  (from the torch-mlir package index; matches `ScaleHLS-HIDA/requirements.txt`, minus the
  conflicting `torchvision`).
- `allo`: `torch==2.3.1+cpu` (CPU wheel).
