# Stream-HLS Reproduction — Design / Spec

**Date:** 2026-06-22
**Status:** First milestone COMPLETE — `gemm` validated end-to-end (2026-06-22)
**Scope (this spec):** Reproduce the Stream-HLS (FPGA'25) artifact on this machine, with an
isolation pattern that the other three repos (allo, scalehls, ScaleHLS-HIDA) can slot into later.

---

## 1. Goal & success criteria

- **End goal:** Full artifact evaluation of Stream-HLS — regenerate the paper's numbers, which
  requires both the AMPL+Gurobi global scheduler *and* Vitis HLS synthesis for QoR.
- **This pass (first milestone):** Build the full toolchain + Python env, then **validate one
  benchmark (`gemm`)** end-to-end (Torch-MLIR → Stream-HLS kernel/host pipeline → HLS C++ →
  csim compile & pass). The full benchmark sweep is deferred until the single-benchmark flow is proven.
- **Done when:** `gemm` runs through `run_streamhls.py -b polybench -k gemm -O5`, the scheduler
  solves via AMPL/Gurobi, HLS C++ is generated, and csim compiles and passes.

## 2. Decisions (locked)

| Topic | Decision |
|---|---|
| Reproduction depth | Full artifact eval (eventually); first milestone = setup + validate `gemm` |
| AMPL/Gurobi | **DONE** — installed, academic-licensed, verified (see §5) |
| Vitis HLS | Use installed **2025.2** (`/opt/Xilinx/2025.2`); accept QoR drift vs paper's 2023.2 |
| Python isolation | **conda env per repo**; Stream-HLS → env `streamhls`, Python 3.11 |
| LLVM build type | **Debug + assertions** (matches README) |
| LLVM location | **Manual external build** at `~/install/llvm-project` (NOT the in-tree submodule). Clone is checked out at `llvmorg-18.1.2`, built in `~/install/llvm-project/build`. The `Stream-HLS/extern/llvm-project` submodule stays uninitialized. |
| Frontend | Torch-MLIR (PyTorch). Polygeist/C++ frontend skipped (optional; `gemm` doesn't need it) |
| Build host | **32 cores / 247 GB RAM / 83 GB free**. Debug LLVM build runs full-parallel; RAM ample so link jobs are not capped. |

## 3. Isolation architecture (reusable pattern)

Nothing is installed system-wide, so repos cannot interfere:

- **Python** → one conda env per repo (`streamhls`, later `allo`, `scalehls`, `hida`).
- **C++/LLVM** → each repo links against a prebuilt LLVM *build directory* (no `make install`).
  For Stream-HLS this is a **manual external build** at `~/install/llvm-project/build`
  (cloned & checked out at `llvmorg-18.1.2` by the user), kept outside the repo tree. The
  `Stream-HLS/extern/llvm-project` submodule is deliberately left uninitialized.
- **"Don't install LLVM twice"** → only genuinely possible between **scalehls + ScaleHLS-HIDA**
  (same `hanchenye/llvm-project` commit, llvm-15-init). Stream-HLS (llvmorg-18.1.2) and allo
  (different commit) each require their own LLVM. For this spec there is exactly **one** LLVM build,
  at `~/install/llvm-project`. *(Future: build the hanchenye LLVM once and point both scalehls and
  HIDA at it; keep each external LLVM under `~/install/` for reuse.)*
- **Shared external tools** (not repo-specific): **AMPL+Gurobi** (dedicated `ampl` conda env) and
  **Vitis 2025.2** (`/opt/Xilinx`). Repo activation scripts add these to PATH as needed.
- **Per-repo `activate.sh`** → `conda activate <env>` + `source env.sh` + PATH wiring for ampl/Vitis.

## 4. Dependency stack (Stream-HLS)

| Layer | Detail |
|---|---|
| LLVM/MLIR | `~/install/llvm-project` @ `llvmorg-18.1.2` (manual external build in `build/`), Debug+asserts, `LLVM_ENABLE_PROJECTS=mlir`, `LLVM_TARGETS_TO_BUILD=host`, split-dwarf, lld |
| Python | conda env `streamhls`, Python 3.11, `requirements.txt` (numpy 1.26, torch 2.3 cpu cp311, torch-mlir cp311) |
| Scheduler | AMPL + Gurobi via the `ampl` binary on PATH (shelled out by Stream-HLS C++) |
| Synthesis | Vitis HLS 2025.2; `XILINX_HLS=/opt/Xilinx/2025.2/Vitis` → `${XILINX_HLS}/include` has `hls_stream.h`/`ap_int.h` (verified compiling+running under g++ for csim) |
| Activation | `env/streamhls.sh` (top-level repo, outside the submodule): conda `streamhls` + ampl PATH + Stream-HLS `build/bin` + `XILINX_HLS`. `source env/streamhls.sh` |

## 5. AMPL/Gurobi — COMPLETE

- Dedicated conda env `ampl`; AMPL base + Gurobi solver modules installed via `amplpy.modules`.
- `ampl` + `gurobi` exposed on PATH through a conda `activate.d` hook
  (`envs/ampl/etc/conda/activate.d/zz_ampl_path.sh`).
- License: **AMPL Academic License** (`tunyu@stanford.edu`), Gurobi 13.0.2. Verified by solving
  a 1000-var model (past demo cap).
- **Caveat:** temporary academic license **expires 2026-07-22** — renew in the AMPL portal if runs extend past then.

## 6. Execution steps (Stream-HLS)

1. **LLVM source (manual):** user cloned `~/install/llvm-project` and checked out `llvmorg-18.1.2`.
   No submodule init needed (`Stream-HLS/extern/llvm-project` stays uninitialized).
2. **Create `streamhls` conda env** (Python 3.11); `pip install -r requirements.txt`. **DONE** —
   numpy 1.26.0, torch 2.3.0.dev+cpu, torch-mlir 20240127.1096 import cleanly.
3. **Build LLVM-18 Debug (manual, by user)** in `~/install/llvm-project/build`:
   ```
   cmake -G Ninja ../llvm \
     -DLLVM_ENABLE_PROJECTS=mlir -DCMAKE_BUILD_TYPE=Debug -DLLVM_ENABLE_ASSERTIONS=ON \
     -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DLLVM_ENABLE_LLD=ON \
     -DLLVM_TARGETS_TO_BUILD=host -DLLVM_USE_SPLIT_DWARF=ON
   cmake --build . --target check-mlir   # README form; equivalent to `ninja check-mlir`
   ```
   Produces `~/install/llvm-project/build/lib/cmake/{mlir,llvm}`. 32 cores; RAM ample so links uncapped.
4. **Build Stream-HLS:** `./build-streamhls.sh ~/install/llvm-project` → `build/bin/streamhls-opt`,
   `streamhls-translate`.
5. **Wire env:** `source env/streamhls.sh`. **DONE (script written & verified)** — sets conda
   `streamhls`, ampl PATH, `XILINX_HLS=/opt/Xilinx/2025.2/Vitis`; only `streamhls-opt` still pending
   on the LLVM/Stream-HLS build.
6. **Validate `gemm`:** `python run_streamhls.py -b polybench -k gemm -O5` — confirm scheduler solves,
   HLS C++ generated, csim compiles + passes.

## 7. Risks / open items

- **Vitis 2025.2 ≠ 2023.2:** QoR numbers may drift from the paper; some designs may need minor tweaks
  for the newer toolchain. Accepted.
- **`XILINX_HLS` header location** in Vitis 2025.2 to be located at step 5 (confirm with user).
- **Debug build resources:** Debug LLVM artifacts are large (tens of GB; 83 GB free). Mitigated by
  `LLVM_TARGETS_TO_BUILD=host` + split-dwarf. 247 GB RAM removes any link-OOM concern.
- **AMPL license expiry 2026-07-22** (see §5).
- Checkpoint before the full benchmark sweep — only `gemm` is in-scope for this milestone.

## 8. Out of scope (this spec)

- allo, scalehls, ScaleHLS-HIDA builds (separate specs; reuse the isolation pattern).
- Full benchmark sweep / all paper tables (gated on `gemm` validation).
- Polygeist / C++ frontend.
