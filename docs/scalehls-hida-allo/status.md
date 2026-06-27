# ScaleHLS / ScaleHLS-HIDA / Allo — Environment Status

**Date:** 2026-06-26
**Status:** ✅ COMPLETE — all three environments built and validated end-to-end through csim.
**Spec:** `docs/superpowers/specs/2026-06-25-scalehls-hida-allo-environment-design.md`
**Plan:** `docs/superpowers/plans/2026-06-25-scalehls-hida-allo-environment.md`

All three repos compile a `gemm` benchmark end-to-end and pass **csim** via the `vitis-run --mode hls`
flow (no `vitis_hls` binary on this machine). Part/clock: `xcvu47p-fsvh2892-2-e` @ 4.0 ns (250 MHz),
matching the Stream-HLS reproduction.

## Summary

| Repo | LLVM | Build path | Frontend pipeline | csim |
|---|---|---|---|---|
| scalehls | shared `~/install/hanchenye-llvm-project` (LLVM 16.0.0git, Debug+asserts) | out-of-tree (standalone) | `cgeist` → `-scalehls-dse-pipeline` → `-scalehls-emit-hlscpp -emit-vitis-directives` | ✅ csim+csynth+cosim |
| ScaleHLS-HIDA | **same shared LLVM** (no 2nd LLVM build) | out-of-tree (standalone) | `cgeist` → `-hida-cpp-pipeline` → `-scalehls-emit-hlscpp -emit-vitis-directives` | ✅ csim+csynth+cosim |
| allo | own `~/install/allo-llvm-project` (llvmorg-22-init, Release+asserts, MLIR py bindings) | `pip install -e .` | allo `s.build(target="vhls")` → native `run.tcl` | ✅ csim+csynth+cosim |

All `total_abs_err=0`, `CSim done with 0 errors`; csynth completes and C/RTL cosim PASS (XSIM) on all three.

### Flow target (why csynth/cosim work)
- scalehls/HIDA emit `s_axilite` interfaces with multiple bundles (`ctrl` + `control`). The shared
  `hls.tcl` therefore opens the solution with **`-flow_target vivado`** (classic HLS IP flow). Under
  the original `-flow_target vitis` (Vitis *kernel mode*), csynth aborts with
  `[HLS 214-219] all s_axilite ports must be bundled into one bundle`. allo's native `run.tcl`
  already uses `vivado`, which is why it synthesized. Override with `HLS_FLOW=vitis` if ever needed.
- `-emit-vitis-directives` is included so the emitted C++ carries Vitis interface/pragma directives
  (representative synthesis QoR; also consolidates the `s_axilite` control bundle).

## LLVM builds (under `~/install`, repo trees stay clean)

| Path | Source | Build type | Consumed by |
|---|---|---|---|
| `~/install/hanchenye-llvm-project` | `github.com/hanchenye/llvm-project` @ `cf0ff67a7b051ed44b7d689eec73b12990676013` (llvm-15/16-init lineage, hanchenye fork) | Debug + asserts, `mlir;clang`, lld, split-dwarf | scalehls + HIDA |
| `~/install/allo-llvm-project` | `github.com/llvm/llvm-project` @ `6b09f739c4d085dc39eb9ff220c786bc3aa8c7fb` (`llvmorg-22-init`) | Release + asserts, `clang;mlir;openmp`, MLIR python bindings | allo |
| `~/install/llvm-project` | `llvmorg-18.1.2` | Debug + asserts | Stream-HLS (prior spec; unrelated) |

The `scalehls/polygeist/llvm-project` and `allo/externals/llvm-project` submodules are left
**uninitialized** (empty pointers) — all LLVM lives in `~/install`, mirroring the Stream-HLS pattern.

## Per-repo details

### scalehls
- Conda env: `scalehls` (Python 3.11; numpy + pybind11).
- Tools: `scalehls/build/bin/{scalehls-opt,scalehls-translate}`, `scalehls/polygeist/build/bin/cgeist`.
- Built **out-of-tree** against the shared LLVM via `find_package(MLIR CONFIG)` — the standalone path
  worked first try; the in-tree `build-scalehls.sh` fallback was **not** needed.
- Validation: `samples/polybench/gemm/test_gemm.c` (N=32). Emitted top
  `void test_gemm(float alpha, float beta, float C[32][32], float A[32][32], float B[32][32])`.
- Re-run:
  ```bash
  source env/scalehls.sh
  HLS_TOP=test_gemm bash experiments/common/vitis/run_hls.sh experiments/scalehls/gemm/hls csim
  ```

### ScaleHLS-HIDA
- Conda env: `hida` (Python 3.11; numpy + pybind11). HIDA's pinned torch-mlir nightly wheels do not
  resolve via pip — **skipped** (the C-flow gemm validation does not need Torch-MLIR; only the
  optional PyTorch path would).
- Tools: `ScaleHLS-HIDA/build/bin/{scalehls-opt,scalehls-translate}`,
  `ScaleHLS-HIDA/polygeist/build/bin/cgeist`. Out-of-tree against the **same** shared LLVM.
- HIDA ships no `gemm` polybench sample → reuses scalehls's `test_gemm.c`.
- Uses HIDA's own **`-hida-cpp-pipeline`** (`loop-tile-size=8 loop-unroll-factor=4`), which emits a
  dataflow design (`test_gemm` + `test_gemm_node0`). Top signature identical to scalehls's.
- Re-run:
  ```bash
  source env/hida.sh
  HLS_TOP=test_gemm bash experiments/common/vitis/run_hls.sh experiments/hida/gemm/hls csim
  ```

### allo
- Conda env: `allo` (Python 3.12). Built via `pip install -e .` against `~/install/allo-llvm-project`
  (`LLVM_BUILD_DIR`). `gurobipy` 13.0.2 + WLS academic license at `~/secret/gurobi.lic` (license
  2838763) verified.
- Validation path is **Option B**: allo's native backend hard-asserts the `vitis_hls` binary in
  `HLSModule.__call__`, which is absent here. So allo *generates* its own project
  (`s.build(target="vhls", mode="csim", project=..., configs={device:u280, frequency:250, mode:csim},
  wrap_io=False)` writes `run.tcl` + `kernel.cpp` without asserting), we supply `host.cpp`, and drive
  **`vitis-run --mode hls --tcl run.tcl`** ourselves (never calling `mod()`). `frequency=250` →
  `create_clock -period 4.00`.
- **Part fix (required):** allo's default device `u280` → `xcu280-fsvh2892-2L-e` is **not installed**
  in this Vitis 2025.2 (installed: `xcu200`, `xcvc1902`, `xcvu9p/19p/37p/47p`). csim ignores the part,
  but `csynth` fails on it ("Part is not installed"). So `gen_gemm.py` rewrites the generated
  `run.tcl` to `set_part {xcvu47p-fsvh2892-2-e}` (+ `-name ap_clk`) — installed, and matching
  scalehls/HIDA/Stream-HLS. Verified: both **csim** and **csynth** pass with this part.
- Emitted top `void gemm(float A[32][32], float B[32][32], float C[32][32])` (`C = A·B`).
- Stages: `gen_gemm.py [mode]` selects which stages allo writes into `run.tcl` — `csim` (default),
  `"csim|csyn"`, or `"csim|csyn|cosim"`. All three verified: csim PASS, csynth completes, C/RTL
  cosim PASS (XSIM). (`csim` ignores the part; csynth/cosim need the installed `xcvu47p` part above.)
- Re-run:
  ```bash
  source env/allo.sh
  python experiments/allo/gemm/gen_gemm.py "csim|csyn|cosim"   # or just csim (default)
  cp experiments/allo/gemm/host.cpp experiments/allo/gemm/prj/host.cpp
  ( cd experiments/allo/gemm/prj && /opt/Xilinx/2025.2/Vitis/bin/vitis-run --mode hls --tcl run.tcl )
  ```

## Contingencies / notes hit during execution

- **scalehls/HIDA standalone build:** the capital-`Polygeist` source-path quirk did **not** trigger;
  no symlink workaround needed. Neither repo required the in-tree fallback.
- **Vitis flow:** this machine has **no `vitis_hls` binary** — everything goes through
  `vitis-run --mode hls`. scalehls/HIDA use the shared wrapper
  `experiments/common/vitis/{run_hls.sh,hls.tcl}`; allo uses its own `run.tcl` (Option B).
- **allo disk reclaim:** allo's `externals/llvm-project` source was relocated entirely to `~/install`
  and the submodule de-initialized — allo's `_mlir` symlinks now resolve into
  `~/install/allo-llvm-project`. No LLVM files remain in the repo tree.
- **allo import shadowing:** running `import allo` from the **repo root** is shadowed by the `./allo`
  submodule directory (implicit namespace package, `allo.__file__ == None`). Run allo scripts from
  outside the repo root (e.g. `experiments/allo/...`); `env/allo.sh` checks the import from a neutral
  cwd to avoid a misleading message.

## Out of scope (future specs)

- Kernel-bridging harness (the 6 PyTorch kernels through each framework) — separate spec.
- Full benchmark sweeps / paper-table reproduction.
- QoR beyond csim (syn/cosim/pnr are available via the same flows but not required for this milestone).
