# ScaleHLS / ScaleHLS-HIDA / Allo — Environment Reproduction Design / Spec

**Date:** 2026-06-25
**Status:** Design approved — ready for implementation plan
**Scope (this spec):** Reproduce the **build/toolchain + isolation** for three repos —
`scalehls`, `ScaleHLS-HIDA`, `allo` — so each can run **one benchmark end-to-end through
csim**. Reuses the isolation pattern proven in the Stream-HLS reproduction
(`docs/superpowers/specs/2026-06-22-streamhls-reproduction-design.md`). Kernel-bridging
harness and full benchmark sweeps are **out of scope** (separate specs later).

---

## 1. Goal & success criteria

- **End goal (future):** Full reproduction of each framework's results. This spec is only the
  **environment milestone**, mirroring how Stream-HLS was split into env-setup then harness.
- **This pass:** Build each toolchain + per-repo Python env under strict isolation, then validate
  **one benchmark per repo end-to-end through csim** using the `vitis-run` Vitis flow.
- **Done when:**
  - **scalehls:** `samples/polybench/gemm` C kernel → `cgeist` → `scalehls-opt` DSE pipeline →
    `scalehls-translate -scalehls-emit-hlscpp` produces HLS C++ → `vitis-run --mode hls`
    `HLS_TASK=csim` **compiles & passes**.
  - **ScaleHLS-HIDA:** same gemm C flow through the HIDA pipeline → HLS C++ → csim passes.
  - **allo:** `pip install -e .` builds; one gemm/matmul example runs on `target="llvm"` with a
    numpy correctness check; allo **emits HLS for the Vitis backend** and that csim passes via
    `vitis-run`; `gurobipy` DSE path is enabled (license in place).

## 2. Decisions (locked)

| Topic | Decision |
|---|---|
| Reproduction depth | **Environment only** — build + isolation + validate 1 benchmark/repo through csim. No kernel harness, no full sweep. |
| Spec structure | **One combined spec** (this doc). scalehls + HIDA as siblings; allo as its own section. |
| scalehls/HIDA LLVM | **Shared standalone LLVM** (they pin the *identical* polygeist commit). Build hanchenye LLVM once, build each repo **out-of-tree** against it. **Fallback:** faithful in-tree `build-scalehls.sh` per repo if out-of-tree breaks. |
| allo LLVM | Its **own** LLVM (`llvmorg-22-init`), built via native `pip install -e .`. Not shareable. |
| Existing 18.1.2 | **Not reusable** by any of the three (wrong lineage for all). Stays for Stream-HLS only. |
| Build type | **Debug + assertions** everywhere (faithful to upstream READMEs / Stream-HLS spec). |
| Disk | **User increases disk** before execution (Debug LLVMs are large). |
| LLVM build executor | **User builds the heavy LLVM/MLIR** (standalone hanchenye LLVM; allo's `externals/llvm-project` via the whole `pip install -e .`). This spec/plan provides exact commands. Agent does NOT run these. |
| Gurobi | **User provisions** a standalone `gurobi.lic` (Gurobi academic / Stanford email) + installs `gurobipy` before execution. Agent wires `GRB_LICENSE_FILE` into `env/allo.sh`. |
| Python isolation | **conda env per repo**: `scalehls`, `hida`, `allo`. allo = Python **3.12** (`past` wheel is cp312); scalehls/HIDA = torch-mlir era (3.10/3.11, pinned at impl to match their wheels). |
| Frontend | Polygeist/`cgeist` **built** for scalehls/HIDA (C frontend; gemm sample needs it). |
| Vitis | **`vitis-run --mode hls`** flow only (no `vitis_hls` binary). Reuse `/opt/Xilinx/2025.2`. |
| Part / clock | **`xcvu47p-fsvh2892-2-e` @ 4.0 ns (250 MHz)** — same as Stream-HLS, apples-to-apples. |

## 3. LLVM landscape (verified 2026-06-25)

| Repo | LLVM pin | Resolves to | Build style (upstream) | Shareable |
|---|---|---|---|---|
| Stream-HLS (done) | `llvmorg-18.1.2` | — | external, Debug | at `~/install/llvm-project` (31 GB) |
| **scalehls** | hanchenye Polygeist `737290e9c8fc87473a101472ea66b2e0e33634d2` → nested LLVM (llvm-15-init era) | (resolve exact nested commit when polygeist is cloned) | in-tree *unified* (`mlir;clang` + external scalehls) | **identical to HIDA** |
| **ScaleHLS-HIDA** | hanchenye Polygeist `737290e9...` — **same commit** | same as scalehls | in-tree *unified* | **identical to scalehls** |
| **allo** | mainline `6b09f739c4d085dc39eb9ff220c786bc3aa8c7fb` | `llvmorg-22-init-18561-g6b09f739c4d0` (Dec 2025) | built by `pip install -e .` | unique, bleeding edge |

**Conclusions:**
1. scalehls and HIDA pin the *exact same* polygeist/LLVM commit → one shared LLVM build serves both.
2. Nothing reuses the existing 18.1.2: scalehls/HIDA need the older hanchenye LLVM; allo needs a
   *newer* one. Three distinct LLVMs total, collapsing to **two builds** (shared hanchenye + allo).

## 4. LLVM strategy detail

### 4.1 Shared hanchenye LLVM for scalehls + HIDA (primary path)
`build-scalehls.sh` is a *unified* build — `LLVM_EXTERNAL_PROJECTS=scalehls` compiles scalehls
*inside* the LLVM tree, so two repos cannot literally share one build dir as-is. Decoupling:

1. **User** clones the hanchenye Polygeist's nested `llvm-project` at the pinned commit into
   `~/install/<hanchenye-llvm>` and builds it **standalone** (`mlir;clang`), Debug+asserts. (Exact
   commands provided in the plan — modeled on the Stream-HLS LLVM build.)
2. **Agent** builds scalehls and HIDA each **out-of-tree** against that prebuilt LLVM by passing
   `-DMLIR_DIR=.../lib/cmake/mlir -DCLANG_DIR=.../lib/cmake/clang -DLLVM_DIR=.../lib/cmake/llvm`
   to a cmake invocation that configures *only* the scalehls external project (not a fresh LLVM).
   Polygeist's second build stage already builds out-of-tree against `MLIR_DIR`/`CLANG_DIR`, so the
   pattern is proven within these repos.
3. **Agent** builds Polygeist/`cgeist` for each repo against the same LLVM.

### 4.2 Fallback (reproduction-first)
If the out-of-tree scalehls/HIDA build misbehaves, drop to the **faithful in-tree unified build**
(`./build-scalehls.sh`) for the affected repo. This produces a second full Debug LLVM (disk cost),
accepted because the user is increasing disk. Document which path each repo ended up using.

### 4.3 allo
Built via its native `pip install -v -e .`, which configures and compiles
`externals/llvm-project` (`llvmorg-22-init`) + the allo MLIR backend together. **User** runs this
heavy command (cannot be cleanly split from the LLVM build); agent does the lighter wiring,
`gurobipy` setup, and validation afterward.

## 5. Isolation architecture (reuses Stream-HLS pattern)

Nothing installed system-wide; repos cannot interfere.

- **Python** → one conda env per repo: `scalehls`, `hida`, `allo`.
- **C++/LLVM** → shared hanchenye LLVM build kept under `~/install/` (outside repo trees); allo's
  LLVM lives in its own `externals/llvm-project`. No `make install`.
- **Shared external tools** → Vitis 2025.2 (`/opt/Xilinx/2025.2`, already present), and Gurobi for
  allo. AMPL is **not** needed here (that was Stream-HLS's scheduler).
- **Per-repo `env/<repo>.sh`** (top-level repo, mirroring `env/streamhls.sh`):
  - `env/scalehls.sh`: `conda activate scalehls` + PATH `scalehls/build/bin` + `scalehls/polygeist/build/bin` + `XILINX_HLS=/opt/Xilinx/2025.2/Vitis`.
  - `env/hida.sh`: same shape for `ScaleHLS-HIDA`.
  - `env/allo.sh`: `conda activate allo` + allo on `PYTHONPATH`/installed editable + `XILINX_HLS` + `GRB_LICENSE_FILE=<user path>`.

## 6. Vitis flow (vitis-run; no vitis_hls binary)

Replicate the Stream-HLS flow (`Stream-HLS/examples/scripts/{run_hls.sh,hls.tcl}`, commit
`dbb55f3`) adapted per repo:

- Invoke **`vitis-run --mode hls --tcl hls.tcl`** (`/opt/Xilinx/2025.2/Vitis/bin/vitis-run`).
- Parameters via **`HLS_*` env vars** (vitis-run cannot pass Tcl argv): `HLS_KERNEL`, `HLS_TASK`,
  `HLS_TOP`, `HLS_PART`, `HLS_PERIOD_NS`, `HLS_SRC_DIR`.
- Defaults: part `xcvu47p-fsvh2892-2-e`, period `4.0` ns, top adapted per repo (scalehls/HIDA emit a
  `top-func`-named top, e.g. `test_gemm`/`forward`; allo's emitted top per its backend). Confirm the
  emitted top-function name at impl and set `HLS_TOP` accordingly.
- `HLS_TASK=csim` for the validation bar. Tasks `syn/cosim/toCosim/all/pnr` available for later QoR.
- Place per-repo copies/adaptations of `run_hls.sh` + `hls.tcl` under each repo's experiment/scripts
  area (exact location decided at impl; do not pollute upstream sample dirs).

## 7. Execution outline

**User prerequisites (after plan written, before agent execution):**
1. Increase disk.
2. Build the standalone hanchenye LLVM at `~/install/<hanchenye-llvm>` (commands from plan).
3. Run allo's `pip install -v -e .` heavy build (commands from plan).
4. Obtain `gurobi.lic` (Gurobi academic) + `pip install gurobipy`; note the license path.

**Agent execution:**
1. Create conda envs `scalehls`, `hida`, `allo` with pinned Python + requirements.
2. Build scalehls out-of-tree against shared LLVM + build its Polygeist/`cgeist`. Fallback to
   in-tree if needed.
3. Build ScaleHLS-HIDA out-of-tree against shared LLVM + Polygeist/`cgeist`. Fallback if needed.
4. Finalize allo: wire `gurobipy` + `GRB_LICENSE_FILE`; confirm `import allo`.
5. Write `env/{scalehls,hida,allo}.sh`.
6. Add per-repo `vitis-run` scripts (`run_hls.sh`/`hls.tcl` adaptations).
7. **Validate** each repo's gemm/example end-to-end through csim (§1 done-criteria).
8. Record per-repo: build path used (out-of-tree vs in-tree fallback), versions, validation result.

## 8. Risks / open items

- **Out-of-tree scalehls/HIDA build:** deviates from upstream unified script; may need cmake
  cache/target tweaks. Mitigated by the in-tree fallback (§4.2).
- **Emitted HLS top-function name** per repo must be confirmed to set `HLS_TOP` correctly (§6).
- **allo on `llvmorg-22-init`:** bleeding-edge LLVM; allo's pinned commit should build cleanly via
  its own flow, but the very recent LLVM is a fragility point.
- **Python/torch-mlir wheel availability** for scalehls/HIDA's pinned versions (3.10/3.11) — confirm
  at env-creation time.
- **Gurobi license** must be a *standalone* `gurobipy` license (the AMPL-env Gurobi is bundled and
  separate). User-provisioned.
- **Vitis 2025.2 ≠ each paper's toolchain:** QoR will drift; out of scope here (csim-only milestone).
- **Disk:** Debug LLVMs are large; if a fallback in-tree build is triggered, a second full Debug LLVM
  is produced. Accepted (user increasing disk).

## 9. Out of scope (this spec)

- Kernel-bridging harness (bridging the 6 PyTorch kernels into each framework) — separate spec.
- Full benchmark sweeps / paper-table reproduction.
- QoR collection beyond the csim validation (syn/cosim/pnr available but not required here).
- Stream-HLS (already done).
