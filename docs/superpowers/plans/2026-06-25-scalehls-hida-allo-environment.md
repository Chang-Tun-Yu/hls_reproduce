# ScaleHLS / ScaleHLS-HIDA / Allo Environment Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Stand up isolated build/toolchain + Python environments for `scalehls`, `ScaleHLS-HIDA`, and `allo`, and validate one benchmark per repo end-to-end through csim using the `vitis-run` Vitis flow.

**Architecture:** scalehls and HIDA pin the *identical* hanchenye Polygeist/LLVM commit, so one shared standalone Debug+asserts LLVM (a clone of hanchenye's LLVM fork built by the user at `~/install/hanchenye-llvm-project/build`) serves both; each repo is then built **out-of-tree** against it (scalehls's CMake supports this via `find_package(MLIR CONFIG)`). allo carries its own bleeding-edge LLVM (`llvmorg-22-init`), built by the user via `pip install -e .`. Isolation mirrors the Stream-HLS reproduction: one conda env per repo + per-repo `env/<repo>.sh` activation scripts; Vitis is driven exclusively through `vitis-run --mode hls` (no `vitis_hls` binary).

**Tech Stack:** CMake/Ninja, Clang+LLD, MLIR (hanchenye llvm-15-init lineage + mainline llvmorg-22-init), conda (Python 3.11 for scalehls/HIDA, 3.12 for allo), Polygeist/cgeist, Vitis 2025.2 (`vitis-run`), Gurobi/gurobipy.

## Global Constraints

- **Build type:** `CMAKE_BUILD_TYPE=Debug` + `LLVM_ENABLE_ASSERTIONS=ON` for the shared hanchenye LLVM and scalehls/HIDA (faithful to their READMEs). **Exception — allo:** `Release` + `LLVM_ENABLE_ASSERTIONS=ON` per allo's official docs (faithful for allo = Release).
- **No system-wide installs.** Everything lives in conda envs, repo build dirs, `~/install/`, or `/opt/Xilinx`.
- **LLVM/heavy builds are USER-executed** (Phase 0): the shared hanchenye LLVM and allo's `pip install -e .`. The agent must NOT run these — only verify they exist, then build the lighter out-of-tree pieces.
- **Vitis = `vitis-run --mode hls --tcl hls.tcl`** only. Binary: `/opt/Xilinx/2025.2/Vitis/bin/vitis-run`. No `vitis_hls`. Params passed via `HLS_*` env vars.
- **Part/clock:** `xcvu47p-fsvh2892-2-e` @ `4.0` ns (250 MHz) — identical to Stream-HLS.
- **conda base:** `/home/ubuntu/miniconda3`; activate via `source /home/ubuntu/miniconda3/etc/profile.d/conda.sh`.
- **Repo root:** `/home/ubuntu/research/hls_reproduce` (referred to below as `$ROOT`).
- **Shared LLVM build dir** (produced in Phase 0): `~/install/hanchenye-llvm-project/build` — a standalone clone of hanchenye's LLVM fork (`github.com/hanchenye/llvm-project.git` @ `cf0ff67a7b051ed44b7d689eec73b12990676013`), mirroring the Stream-HLS `~/install/llvm-project` pattern. Its `lib/cmake/{mlir,clang,llvm}` are consumed by BOTH scalehls and HIDA. The repos' `polygeist/llvm-project` submodules stay uninitialized.
- **Validation bar:** each repo's benchmark must reach a **passing csim** (`HLS_TASK=csim`); allo additionally passes a `target="llvm"` numpy check.
- Commit after every task. Co-author trailer on commits:
  `Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>`

---

## Phase 0 — USER PREREQUISITES (run before agent execution)

These are **documented for the user to run**, then the agent verifies them. Do not let the agent perform the heavy builds.

### Task 0a: Increase disk
The user increases disk (Debug LLVMs are large; a fallback in-tree build adds a second full LLVM).

- [ ] **User action:** ensure ample free space (target ≥ 120 GB free on `/home`).
- [ ] **Agent verify:**

Run: `df -h /home | tail -1`
Expected: free column shows ≥ 120 G (or user-confirmed sufficient).

### Task 0b: Build the shared hanchenye LLVM (standalone clone in ~/install)
Both scalehls and HIDA pin Polygeist `737290e9...`, whose nested LLVM is hanchenye's fork
(`github.com/hanchenye/llvm-project.git` @ `cf0ff67a7b051ed44b7d689eec73b12990676013`). Clone it
standalone into `~/install` (mirroring the Stream-HLS `~/install/llvm-project` pattern) and build
once. The repos' `polygeist/llvm-project` submodules stay **uninitialized**; only the polygeist
*source* (for cgeist) is inited per-repo in Tasks 3/6.

- [ ] **User action:**

```bash
git clone https://github.com/hanchenye/llvm-project.git ~/install/hanchenye-llvm-project
cd ~/install/hanchenye-llvm-project
git checkout cf0ff67a7b051ed44b7d689eec73b12990676013

mkdir -p build && cd build
cmake -G Ninja ../llvm \
  -DLLVM_ENABLE_PROJECTS="mlir;clang" \
  -DLLVM_TARGETS_TO_BUILD=host \
  -DCMAKE_BUILD_TYPE=Debug \
  -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_ENABLE_LLD=ON \
  -DLLVM_USE_SPLIT_DWARF=ON \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja
```

- [ ] **Agent verify:**

Run: `ls ~/install/hanchenye-llvm-project/build/lib/cmake/mlir/MLIRConfig.cmake ~/install/hanchenye-llvm-project/build/lib/cmake/clang/ClangConfig.cmake`
Expected: both files exist.

Run: `~/install/hanchenye-llvm-project/build/bin/mlir-opt --version`
Expected: prints LLVM version (llvm-15-init era) with a DEBUG/assertions build banner.

### Task 0c: Build allo's LLVM (Release+asserts) then install allo
allo's `setup.py` requires a **pre-built LLVM** via `LLVM_BUILD_DIR` — it does NOT build LLVM
itself. Per allo's official docs the LLVM is **Release + assertions** with **MLIR Python bindings
ON** (Python 3.12). *Faithful for allo = Release+asserts* (this refines the blanket Debug
constraint for allo specifically — Debug would deviate from allo's own README). Two allo
troubleshooting rules apply on this box: **do not source Vitis** in the build shell (`libidn.so.11`
conflict) and run `ulimit -n 4096` (linker fd limit).

allo's `externals/llvm-project` is plain **upstream** (`github.com/llvm/llvm-project.git` @
`6b09f739c4d085dc39eb9ff220c786bc3aa8c7fb`). Build it as a **standalone clone in `~/install`**
(mirroring the hanchenye LLVM); the submodule stays uninitialized and `past` comes from the pip
wheel in `requirements.txt`.

- [ ] **User action:**

```bash
# conda env (Python 3.12 required)
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda create -y -n allo python=3.12
conda activate allo

# python build deps (nanobind/pybind11/numpy + past wheel) — submodules NOT needed
cd /home/ubuntu/research/hls_reproduce/allo
pip install -r requirements.txt

# build allo's LLVM (upstream @ pinned commit) in ~/install — allo's official flags
git clone https://github.com/llvm/llvm-project.git ~/install/allo-llvm-project
cd ~/install/allo-llvm-project
git checkout 6b09f739c4d085dc39eb9ff220c786bc3aa8c7fb
mkdir -p build && cd build
cmake -G Ninja ../llvm \
    -DLLVM_ENABLE_PROJECTS="clang;mlir;openmp" \
    -DLLVM_BUILD_EXAMPLES=ON \
    -DLLVM_TARGETS_TO_BUILD="host" \
    -DCMAKE_BUILD_TYPE=Release \
    -DLLVM_ENABLE_ASSERTIONS=ON \
    -DLLVM_INSTALL_UTILS=ON \
    -DMLIR_ENABLE_BINDINGS_PYTHON=ON \
    -DPython3_EXECUTABLE=$(which python3)
ninja
export LLVM_BUILD_DIR=$(pwd)
export PATH=$(pwd)/bin:$PATH

# build + install allo (Vitis NOT sourced here; raise fd limit)
ulimit -n 4096
cd /home/ubuntu/research/hls_reproduce/allo
pip install -v -e .
```

> `LLVM_BUILD_DIR` is `~/install/allo-llvm-project/build`; `env/allo.sh` (Task 9) exports it for runtime.

- [ ] **Agent verify:**

Run: `/home/ubuntu/miniconda3/envs/allo/bin/python -c "import allo, allo.ir as air; print(allo.__file__)"`
Expected: prints a path under `$ROOT/allo/allo/`.

### Task 0d: Provision Gurobi for allo
allo's `gurobipy` needs a standalone Gurobi license (separate from the AMPL-bundled Gurobi).

- [ ] **User action:** obtain a Gurobi academic `gurobi.lic` (Stanford email / WLS), place it, and `conda activate allo && pip install gurobipy`. **DONE — WLS license at `~/secret/gurobi.lic`** (`gurobipy` install + verify still pending on the allo env).
- [ ] **Agent verify:**

Run: `GRB_LICENSE_FILE=$HOME/secret/gurobi.lic /home/ubuntu/miniconda3/envs/allo/bin/python -c "import gurobipy as g; m=g.Model(); print('gurobi ok', g.gurobi.version())"`
Expected: prints `gurobi ok (13, 0, 2)` (or similar) with no license error.

> License path: `~/secret/gurobi.lic` (WLS). Wired into `env/allo.sh` in Task 9.

---

## Task 1: Shared `vitis-run` csim scripts

**Files:**
- Create: `$ROOT/experiments/common/vitis/hls.tcl`
- Create: `$ROOT/experiments/common/vitis/run_hls.sh`
- Create: `$ROOT/experiments/common/vitis/README.md`

**Interfaces:**
- Produces: `run_hls.sh <design_hls_dir> [task]` — expects `<design_hls_dir>/src/<kernel>.cpp` (and `<kernel>_tb.cpp` for csim), drives `vitis-run --mode hls`, honors env overrides `HLS_PART`, `HLS_PERIOD_NS`, `HLS_TOP`. `<kernel>` = basename of the dir containing `hls/`. Consumed by Tasks 4 and 7 (scalehls/HIDA only). **allo (Task 10) does NOT use this** — it drives `vitis-run` on allo's own generated `run.tcl`.

- [ ] **Step 1: Create `hls.tcl`** (env-var driven; adapted from `Stream-HLS/examples/scripts/hls.tcl`)

```tcl
# Generic vitis-run HLS driver. Params come from HLS_* env vars (vitis-run
# cannot pass Tcl argv). Driven by run_hls.sh.
#   HLS_KERNEL    -> src/<kernel>.cpp                 (required)
#   HLS_TASK      csim|syn|cosim|toCosim|all|pnr      (default: syn)
#   HLS_TOP       top function                         (default: forward)
#   HLS_PART      FPGA part                            (default: xcvu47p-fsvh2892-2-e)
#   HLS_PERIOD_NS clock period ns                      (default: 4.0)
#   HLS_SRC_DIR   dir holding src/                     (required)
proc env_req {name} {
    if {![info exists ::env($name)] || [string length $::env($name)] == 0} {
        puts "ERROR: missing env var $name"; exit 1
    }
    return $::env($name)
}
proc env_def {name default} {
    if {![info exists ::env($name)] || [string length $::env($name)] == 0} { return $default }
    return $::env($name)
}
set kernel  [env_req HLS_KERNEL]
set task    [env_def HLS_TASK      syn]
set top     [env_def HLS_TOP       forward]
set part    [env_def HLS_PART      xcvu47p-fsvh2892-2-e]
set period  [env_def HLS_PERIOD_NS 4.0]
set src_dir [env_req HLS_SRC_DIR]
cd $src_dir
puts "== HLS: kernel=$kernel task=$task top=$top part=$part period=${period}ns =="
open_project -reset hls_$kernel
set_top $top
add_files [file normalize $src_dir/src/$kernel.cpp] -cflags "-std=c++14 -I$src_dir/src"
if {$task in {csim cosim toCosim all}} {
    add_files -tb [file normalize $src_dir/src/${kernel}_tb.cpp] -cflags "-std=c++14 -I$src_dir/src"
}
open_solution -reset -flow_target vitis solution1
set_part $part
create_clock -period $period -name ap_clk
config_compile -unsafe_math_optimizations
if {$task eq "csim"} {
    csim_design
} elseif {$task eq "syn"} {
    csynth_design
} elseif {$task eq "cosim"} {
    csynth_design; cosim_design
} elseif {$task eq "toCosim"} {
    csim_design; csynth_design; cosim_design
} elseif {$task eq "all"} {
    csim_design; csynth_design; cosim_design; export_design -flow impl; get_clock_period -name ap_clk -ns
} elseif {$task eq "pnr"} {
    csynth_design; export_design -flow impl; get_clock_period -name ap_clk -ns
} else {
    puts "ERROR: invalid HLS_TASK '$task'"; exit 1
}
close_project
puts "== HLS done: $kernel ($task) =="
exit 0
```

- [ ] **Step 2: Create `run_hls.sh`** (adapted from `Stream-HLS/examples/scripts/run_hls.sh`)

```bash
#!/usr/bin/env bash
# Drive Vitis HLS on a generated design via `vitis-run --mode hls` (no vitis_hls).
# Usage: run_hls.sh <design_hls_dir> [task]
#   <design_hls_dir>  dir containing src/<kernel>.cpp ; <kernel>=basename(dirname(dir))
#   task              csim|syn|cosim|toCosim|all|pnr   (default: csim)
# Env overrides: HLS_PART, HLS_PERIOD_NS, HLS_TOP, VITIS_RUN
set -euo pipefail
HLS_DIR="${1:?usage: run_hls.sh <design_hls_dir> [task]}"
TASK="${2:-csim}"
HLS_DIR="$(cd "$HLS_DIR" && pwd)"
KERNEL="$(basename "$(dirname "$HLS_DIR")")"
TCL="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/hls.tcl"
HLS_PART="${HLS_PART:-xcvu47p-fsvh2892-2-e}"
HLS_PERIOD_NS="${HLS_PERIOD_NS:-4.0}"
HLS_TOP="${HLS_TOP:-forward}"
VITIS_RUN="${VITIS_RUN:-/opt/Xilinx/2025.2/Vitis/bin/vitis-run}"
[ -f "$HLS_DIR/src/$KERNEL.cpp" ] || { echo "ERROR: $HLS_DIR/src/$KERNEL.cpp not found"; exit 1; }
mkdir -p "$HLS_DIR/logs" "$HLS_DIR/reports"
echo "== run_hls: $KERNEL task=$TASK part=$HLS_PART period=${HLS_PERIOD_NS}ns =="
cd "$HLS_DIR"
HLS_KERNEL="$KERNEL" HLS_TASK="$TASK" HLS_TOP="$HLS_TOP" \
  HLS_PART="$HLS_PART" HLS_PERIOD_NS="$HLS_PERIOD_NS" HLS_SRC_DIR="$HLS_DIR" \
  "$VITIS_RUN" --mode hls --tcl "$TCL" 2>&1 | tee "$HLS_DIR/logs/$TASK.log"
RPT="$HLS_DIR/hls_$KERNEL/solution1/syn/report/${HLS_TOP}_csynth.rpt"
if [ -f "$RPT" ]; then cp -f "$RPT" "$HLS_DIR/reports/"; echo "report -> $HLS_DIR/reports/${HLS_TOP}_csynth.rpt"
elif [ "$TASK" != "csim" ]; then echo "WARN: csynth report not found at $RPT"; fi
```

- [ ] **Step 3: Create `README.md`** documenting usage (one paragraph: the vitis-run flow, `HLS_*` overrides, default part/clock, that csim needs a `<kernel>_tb.cpp`).

- [ ] **Step 4: Make executable + smoke-check the script parses**

Run: `chmod +x $ROOT/experiments/common/vitis/run_hls.sh && bash -n $ROOT/experiments/common/vitis/run_hls.sh && echo OK`
Expected: `OK` (no syntax errors).

- [ ] **Step 5: Commit**

```bash
cd $ROOT && git add experiments/common/vitis && \
git commit -m "Add shared vitis-run csim scripts for scalehls/HIDA

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 2: `scalehls` conda env

**Files:**
- Create: `$ROOT/env/requirements-scalehls.txt`

**Interfaces:**
- Produces: conda env `scalehls` (Python 3.11) with build deps. Consumed by Tasks 3, 4.

- [ ] **Step 1: Create `env/requirements-scalehls.txt`**

```
numpy
pybind11>=2.6
```
> The gemm validation is a pure C→cgeist→scalehls flow; PyTorch/torch-mlir is NOT needed for it. Keep this env lean.

- [ ] **Step 2: Create the env**

Run:
```bash
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda create -y -n scalehls python=3.11
conda activate scalehls
pip install -r $ROOT/env/requirements-scalehls.txt
```
Expected: env created; pip install succeeds.

- [ ] **Step 3: Verify**

Run: `/home/ubuntu/miniconda3/envs/scalehls/bin/python -c "import numpy, pybind11; print('scalehls env ok')"`
Expected: `scalehls env ok`

- [ ] **Step 4: Commit**

```bash
cd $ROOT && git add env/requirements-scalehls.txt && \
git commit -m "Add scalehls conda env requirements

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 3: Build scalehls out-of-tree + cgeist (against shared LLVM)

**Files:**
- Create (build output, gitignored): `$ROOT/scalehls/build/`, `$ROOT/scalehls/polygeist/build/`

**Interfaces:**
- Consumes: shared LLVM at `~/install/hanchenye-llvm-project/build/lib/cmake/{mlir,clang}` (Phase 0b).
- Produces: `$ROOT/scalehls/build/bin/{scalehls-opt,scalehls-translate}`, `$ROOT/scalehls/polygeist/build/bin/cgeist`. Consumed by Task 4.

- [ ] **Step 1: Configure scalehls standalone (out-of-tree) against shared LLVM**

Run:
```bash
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh && conda activate scalehls
cd $ROOT/scalehls
LLVM_BUILD=$HOME/install/hanchenye-llvm-project/build
mkdir -p build && cd build
cmake -G Ninja .. \
  -DMLIR_DIR=$LLVM_BUILD/lib/cmake/mlir \
  -DLLVM_DIR=$LLVM_BUILD/lib/cmake/llvm \
  -DLLVM_EXTERNAL_LIT=$LLVM_BUILD/bin/llvm-lit \
  -DCMAKE_BUILD_TYPE=Debug -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_USE_LINKER=lld \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
```
Expected: CMake prints `Using MLIRConfig.cmake in: .../lib/cmake/mlir` and configures without error.

> **Contingency (standalone path quirk):** scalehls's standalone branch references `${CMAKE_SOURCE_DIR}/Polygeist/llvm-project/llvm` (capital P). Since the nested LLVM is not in the repo (it lives in `~/install`), if configure fails on that path, point it at the clone: `mkdir -p $ROOT/scalehls/Polygeist && ln -sfn $HOME/install/hanchenye-llvm-project $ROOT/scalehls/Polygeist/llvm-project` and re-run. Building only `scalehls-opt`/`scalehls-translate` (not `check-scalehls`) avoids the lit/source dependency. If standalone configuration cannot be made to work, invoke the **fallback** (Step 1-FALLBACK) instead.

- [ ] **Step 1-FALLBACK (only if Step 1 fails irreparably): faithful in-tree unified build**

Run: `cd $ROOT/scalehls && ./build-scalehls.sh -j 8`
Expected: produces `build/bin/scalehls-opt`, `build/bin/scalehls-translate`. (This builds a second full Debug LLVM — disk cost accepted.) Record in summary that scalehls used the in-tree fallback, then skip Steps 2–3 (build-scalehls.sh also builds polygeist + runs checks).

- [ ] **Step 2: Build scalehls tools**

Run: `cd $ROOT/scalehls/build && ninja scalehls-opt scalehls-translate`
Expected: builds succeed; binaries present.

- [ ] **Step 3: Build cgeist (Polygeist) against shared LLVM**

Run:
```bash
LLVM_BUILD=$HOME/install/hanchenye-llvm-project/build
cd $ROOT/scalehls/polygeist
mkdir -p build && cd build
cmake -G Ninja .. \
  -DMLIR_DIR=$LLVM_BUILD/lib/cmake/mlir \
  -DCLANG_DIR=$LLVM_BUILD/lib/cmake/clang \
  -DLLVM_ENABLE_ASSERTIONS=ON -DCMAKE_BUILD_TYPE=Debug \
  -DLLVM_USE_LINKER=lld -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja cgeist
```
Expected: `polygeist/build/bin/cgeist` produced.

- [ ] **Step 4: Verify tools run**

Run: `$ROOT/scalehls/build/bin/scalehls-opt --version && $ROOT/scalehls/polygeist/build/bin/cgeist --version`
Expected: both print version banners.

- [ ] **Step 5: Commit** (build dirs are gitignored; commit any .gitignore additions only)

```bash
cd $ROOT
grep -q "scalehls/build" .gitignore || printf "scalehls/build/\nscalehls/polygeist/build/\n" >> .gitignore
git add .gitignore && git commit -m "Ignore scalehls/polygeist build dirs

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>" || echo "nothing to commit"
```

---

## Task 4: `env/scalehls.sh` + validate gemm through csim

**Files:**
- Create: `$ROOT/env/scalehls.sh`
- Create: `$ROOT/experiments/scalehls/gemm/hls/src/{gemm.cpp,gemm_tb.cpp}` (validation design)

**Interfaces:**
- Consumes: scalehls tools (Task 3), `run_hls.sh` (Task 1).
- Produces: a passing csim for scalehls gemm; `env/scalehls.sh` activation script.

- [ ] **Step 1: Create `env/scalehls.sh`** (mirrors `env/streamhls.sh`)

```bash
#!/usr/bin/env bash
# Activation for the scalehls reproduction env.  usage: source env/scalehls.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export SCALEHLS_ROOT="${HLS_REPRO_ROOT}/scalehls"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate scalehls
export PATH="${SCALEHLS_ROOT}/build/bin:${SCALEHLS_ROOT}/polygeist/build/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
echo "[scalehls] python=$(command -v python) scalehls-opt=$(command -v scalehls-opt) cgeist=$(command -v cgeist)"
echo "[scalehls] XILINX_HLS=${XILINX_HLS}"
```

- [ ] **Step 2: Generate optimized HLS C++ from the gemm sample**

Run:
```bash
source $ROOT/env/scalehls.sh
cd $ROOT/scalehls/samples/polybench/gemm
cgeist test_gemm.c -function=test_gemm -S -memref-fullrank -raise-scf-to-affine > test_gemm.mlir
scalehls-opt test_gemm.mlir \
  -scalehls-dse-pipeline="top-func=test_gemm target-spec=../config.json" \
  | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives > test_gemm_dse.cpp
```
Expected: `test_gemm_dse.cpp` produced, non-empty, containing a `void test_gemm(` definition.

> **Discovery:** confirm the emitted top-function name. Run `grep -nE "void [a-zA-Z0-9_]+\(" test_gemm_dse.cpp | head`. Use that name as `HLS_TOP` in Step 4 (expected: `test_gemm`).

- [ ] **Step 3: Stage the design + write a minimal testbench**

Run:
```bash
D=$ROOT/experiments/scalehls/gemm/hls
mkdir -p $D/src
cp $ROOT/scalehls/samples/polybench/gemm/test_gemm_dse.cpp $D/src/gemm.cpp
```
Create `$D/src/gemm_tb.cpp` (drives the emitted `test_gemm`; N=32 per `test_gemm.c`):

```cpp
#include <cstdio>
#include <cmath>
#define N 32
// Declaration must match the emitted top in gemm.cpp.
void test_gemm(float alpha, float beta, float C[N][N], float A[N][N], float B[N][N]);
int main() {
  static float A[N][N], B[N][N], C[N][N], Cref[N][N];
  float alpha = 1.5f, beta = 0.75f;
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ A[i][j]=0.01f*(i+j); B[i][j]=0.02f*(i-j); C[i][j]=Cref[i][j]=0.03f*i; }
  for (int i=0;i<N;i++) for (int j=0;j<N;j++){ Cref[i][j]*=beta; for(int k=0;k<N;k++) Cref[i][j]+=alpha*A[i][k]*B[k][j]; }
  test_gemm(alpha, beta, C, A, B);
  double err=0; for(int i=0;i<N;i++) for(int j=0;j<N;j++) err+=std::fabs(C[i][j]-Cref[i][j]);
  printf("total_abs_err=%g\n", err);
  if (err > 1e-2) { printf("FAIL\n"); return 1; }
  printf("PASS\n"); return 0;
}
```
> If Step 2's discovery showed a different top name or signature, adjust the declaration + call here to match the emitted code, and set `HLS_TOP` accordingly.

- [ ] **Step 4: Run csim via vitis-run**

Run:
```bash
source $ROOT/env/scalehls.sh
HLS_TOP=test_gemm bash $ROOT/experiments/common/vitis/run_hls.sh \
  $ROOT/experiments/scalehls/gemm/hls csim
```
Expected: log ends with csim PASS; testbench prints `PASS`; `vitis-run` exits 0.

- [ ] **Step 5: Commit**

```bash
cd $ROOT && git add env/scalehls.sh experiments/scalehls && \
git commit -m "scalehls: env script + gemm validated through vitis-run csim

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 5: `hida` conda env

**Files:**
- Create: `$ROOT/env/requirements-hida.txt` (copy of `ScaleHLS-HIDA/requirements.txt`)

**Interfaces:**
- Produces: conda env `hida` (Python 3.11). Consumed by Tasks 6, 7.

- [ ] **Step 1: Create env + install HIDA requirements**

Run:
```bash
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda create -y -n hida python=3.11
conda activate hida
cp $ROOT/ScaleHLS-HIDA/requirements.txt $ROOT/env/requirements-hida.txt
pip install numpy pybind11
pip install -r $ROOT/env/requirements-hida.txt || echo "WARN: torch-mlir nightly wheels may be unavailable for the pinned date; the C-flow gemm validation does not need them."
```
Expected: env created. (torch-mlir install is best-effort; the gemm C-flow validation does not depend on it.)

- [ ] **Step 2: Verify**

Run: `/home/ubuntu/miniconda3/envs/hida/bin/python -c "import numpy, pybind11; print('hida env ok')"`
Expected: `hida env ok`

- [ ] **Step 3: Commit**

```bash
cd $ROOT && git add env/requirements-hida.txt && \
git commit -m "Add hida conda env requirements

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 6: Build ScaleHLS-HIDA out-of-tree + cgeist (against shared LLVM)

**Files:**
- Create (gitignored build output): `$ROOT/ScaleHLS-HIDA/build/`, `$ROOT/ScaleHLS-HIDA/polygeist/build/`

**Interfaces:**
- Consumes: shared LLVM at `~/install/hanchenye-llvm-project/build` (Phase 0b).
- Produces: `$ROOT/ScaleHLS-HIDA/build/bin/{scalehls-opt,scalehls-translate}`, `$ROOT/ScaleHLS-HIDA/polygeist/build/bin/cgeist`. Consumed by Task 7.

- [ ] **Step 1: Get HIDA's polygeist source (without its nested LLVM — we reuse the shared one)**

Run:
```bash
cd $ROOT/ScaleHLS-HIDA
git submodule update --init polygeist        # non-recursive: polygeist source only, NOT polygeist/llvm-project
```
Expected: `ScaleHLS-HIDA/polygeist/CMakeLists.txt` exists; `polygeist/llvm-project` stays empty.

- [ ] **Step 2: Configure HIDA standalone against the shared LLVM**

Run:
```bash
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh && conda activate hida
LLVM_BUILD=$HOME/install/hanchenye-llvm-project/build
cd $ROOT/ScaleHLS-HIDA
mkdir -p build && cd build
cmake -G Ninja .. \
  -DMLIR_DIR=$LLVM_BUILD/lib/cmake/mlir \
  -DLLVM_DIR=$LLVM_BUILD/lib/cmake/llvm \
  -DLLVM_EXTERNAL_LIT=$LLVM_BUILD/bin/llvm-lit \
  -DCMAKE_BUILD_TYPE=Debug -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_USE_LINKER=lld -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
```
Expected: configures using the shared `MLIRConfig.cmake`.

> **Contingency:** same capital-`Polygeist` path quirk as Task 3 — if needed, `mkdir -p $ROOT/ScaleHLS-HIDA/Polygeist && ln -sfn $HOME/install/hanchenye-llvm-project $ROOT/ScaleHLS-HIDA/Polygeist/llvm-project`. If standalone is irreparable, run the fallback: `cd $ROOT/ScaleHLS-HIDA && ./build-scalehls.sh -j 8` (builds its own in-tree LLVM; record in summary) and skip Steps 3–4.

- [ ] **Step 3: Build HIDA tools**

Run: `cd $ROOT/ScaleHLS-HIDA/build && ninja scalehls-opt scalehls-translate`
Expected: binaries present.

- [ ] **Step 4: Build cgeist against shared LLVM**

Run:
```bash
LLVM_BUILD=$HOME/install/hanchenye-llvm-project/build
cd $ROOT/ScaleHLS-HIDA/polygeist && mkdir -p build && cd build
cmake -G Ninja .. \
  -DMLIR_DIR=$LLVM_BUILD/lib/cmake/mlir -DCLANG_DIR=$LLVM_BUILD/lib/cmake/clang \
  -DLLVM_ENABLE_ASSERTIONS=ON -DCMAKE_BUILD_TYPE=Debug \
  -DLLVM_USE_LINKER=lld -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja cgeist
```
Expected: `ScaleHLS-HIDA/polygeist/build/bin/cgeist` produced.

- [ ] **Step 5: Verify + commit gitignore**

Run: `$ROOT/ScaleHLS-HIDA/build/bin/scalehls-opt --version && $ROOT/ScaleHLS-HIDA/polygeist/build/bin/cgeist --version`
Expected: both print versions.

```bash
cd $ROOT
grep -q "ScaleHLS-HIDA/build" .gitignore || printf "ScaleHLS-HIDA/build/\nScaleHLS-HIDA/polygeist/build/\n" >> .gitignore
git add .gitignore && git commit -m "Ignore HIDA build dirs

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>" || echo "nothing to commit"
```

---

## Task 7: `env/hida.sh` + validate gemm through csim

**Files:**
- Create: `$ROOT/env/hida.sh`
- Create: `$ROOT/experiments/hida/gemm/hls/src/{gemm.cpp,gemm_tb.cpp}`

**Interfaces:**
- Consumes: HIDA tools (Task 6), `run_hls.sh` (Task 1). HIDA ships **no** `gemm` polybench sample, so reuse scalehls's `test_gemm.c`.
- Produces: a passing csim for HIDA gemm; `env/hida.sh`.

- [ ] **Step 1: Create `env/hida.sh`**

```bash
#!/usr/bin/env bash
# Activation for the ScaleHLS-HIDA reproduction env.  usage: source env/hida.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export HIDA_ROOT="${HLS_REPRO_ROOT}/ScaleHLS-HIDA"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate hida
export PATH="${HIDA_ROOT}/build/bin:${HIDA_ROOT}/polygeist/build/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
echo "[hida] python=$(command -v python) scalehls-opt=$(command -v scalehls-opt) cgeist=$(command -v cgeist)"
echo "[hida] XILINX_HLS=${XILINX_HLS}"
```

- [ ] **Step 2: Discover the HIDA C/polybench pipeline pass name**

HIDA's README shows the PyTorch pipeline (`-hida-pytorch-pipeline`). For the C gemm flow, confirm the available DSE/optimize pipeline:

Run: `source $ROOT/env/hida.sh && scalehls-opt --help 2>&1 | grep -iE "dse-pipeline|hida|emit-hlscpp|comp-pipeline|opt-pipeline" | head`
Expected: lists the available pipeline(s). Use `-scalehls-dse-pipeline` if present; otherwise use the listed C/optimize pipeline (e.g. `-hida-comp-pipeline` or equivalent). Record the exact flag used.

- [ ] **Step 3: Generate optimized HLS C++ from scalehls's gemm source through HIDA**

Run:
```bash
source $ROOT/env/hida.sh
W=$ROOT/experiments/hida/gemm; mkdir -p $W/hls/src; cd $W
cp $ROOT/scalehls/samples/polybench/gemm/test_gemm.c .
cp $ROOT/scalehls/samples/polybench/config.json .
cgeist test_gemm.c -function=test_gemm -S -memref-fullrank -raise-scf-to-affine > test_gemm.mlir
# Use the pipeline flag discovered in Step 2 (shown here with the scalehls DSE pipeline):
scalehls-opt test_gemm.mlir \
  -scalehls-dse-pipeline="top-func=test_gemm target-spec=config.json" \
  | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives > hls/src/gemm.cpp
grep -nE "void [a-zA-Z0-9_]+\(" hls/src/gemm.cpp | head
```
Expected: `hls/src/gemm.cpp` non-empty with a `void test_gemm(` definition. Note the top name for `HLS_TOP`.

- [ ] **Step 4: Reuse the gemm testbench**

Run: `cp $ROOT/experiments/scalehls/gemm/hls/src/gemm_tb.cpp $ROOT/experiments/hida/gemm/hls/src/gemm_tb.cpp`
Expected: testbench copied. (Adjust the declaration/call if Step 3's signature differs.)

- [ ] **Step 5: Run csim via vitis-run**

Run:
```bash
source $ROOT/env/hida.sh
HLS_TOP=test_gemm bash $ROOT/experiments/common/vitis/run_hls.sh \
  $ROOT/experiments/hida/gemm/hls csim
```
Expected: csim PASS, exit 0.

- [ ] **Step 6: Commit**

```bash
cd $ROOT && git add env/hida.sh experiments/hida && \
git commit -m "HIDA: env script + gemm validated through vitis-run csim

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 8: Finalize allo + wire gurobipy

**Files:**
- (none new; verification + recording)

**Interfaces:**
- Consumes: allo build (Phase 0c), gurobi license (Phase 0d).
- Produces: confirmed allo runtime (import + LLVM sim + gurobipy). Consumed by Tasks 9, 10.

- [ ] **Step 1: Confirm allo imports + LLVM backend works (software sim)**

Run:
```bash
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh && conda activate allo
python -c "
import allo, numpy as np
from allo.ir.types import float32
def mm(A: 'float32[16,16]', B: 'float32[16,16]') -> 'float32[16,16]':
    C: float32[16,16] = 0.0
    for i in range(16):
        for j in range(16):
            for k in range(16):
                C[i,j] += A[i,k]*B[k,j]
    return C
s = allo.customize(mm); mod = s.build(target='llvm')
A=np.random.rand(16,16).astype(np.float32); B=np.random.rand(16,16).astype(np.float32)
np.testing.assert_allclose(mod(A,B), A@B, rtol=1e-3, atol=1e-3); print('allo llvm sim PASS')
"
```
Expected: `allo llvm sim PASS`.
> If this minimal kernel hits a frontend syntax issue, fall back to running the repo's own gemm example: `python $ROOT/allo/examples/polybench/gemm.py` (or the gemm test under `allo/tests/`) and confirm it passes. Record which was used.

- [ ] **Step 2: Confirm gurobipy + license**

Run: `GRB_LICENSE_FILE=$HOME/secret/gurobi.lic python -c "import gurobipy as g; g.Model(); print('gurobipy ok')"`
Expected: `gurobipy ok` (no license error). License path: `~/secret/gurobi.lic`.

- [ ] **Step 3: Commit** (no files yet; recording happens in the final summary — skip if nothing to add)

---

## Task 9: `env/allo.sh`

**Files:**
- Create: `$ROOT/env/allo.sh`

**Interfaces:**
- Produces: `env/allo.sh` activation (conda allo + Vitis + Gurobi license).

- [ ] **Step 1: Create `env/allo.sh`**

```bash
#!/usr/bin/env bash
# Activation for the allo reproduction env.  usage: source env/allo.sh
HLS_REPRO_ROOT="$( cd "$( dirname "${BASH_SOURCE[0]:-$0}" )/.." && pwd )"
export ALLO_ROOT="${HLS_REPRO_ROOT}/allo"
source /home/ubuntu/miniconda3/etc/profile.d/conda.sh
conda activate allo
export LLVM_BUILD_DIR="${HOME}/install/allo-llvm-project/build"
export PATH="${LLVM_BUILD_DIR}/bin:${PATH}"
export XILINX_HLS=/opt/Xilinx/2025.2/Vitis
export GRB_LICENSE_FILE="${GRB_LICENSE_FILE:-$HOME/secret/gurobi.lic}"   # WLS license from Phase 0d
echo "[allo] python=$(command -v python)"
python -c "import allo; print('[allo] allo:', allo.__file__)"
echo "[allo] XILINX_HLS=${XILINX_HLS}  GRB_LICENSE_FILE=${GRB_LICENSE_FILE}"
```

- [ ] **Step 2: Verify the script activates cleanly**

Run: `bash -c "source $ROOT/env/allo.sh"`
Expected: prints allo path + Vitis + license path, no errors.

- [ ] **Step 3: Commit**

```bash
cd $ROOT && git add env/allo.sh && \
git commit -m "allo: env activation script (conda + Vitis + Gurobi)

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 10: Validate allo via its OWN run.tcl driven by vitis-run (Option B)

**Files:**
- Create: `$ROOT/experiments/allo/gemm/gen_gemm.py` (drives allo to generate the project)
- Create: `$ROOT/experiments/allo/gemm/host.cpp` (csim testbench template, copied into the project)
- Generated (gitignored): `$ROOT/experiments/allo/gemm/prj/{run.tcl,kernel.cpp,host.cpp,...}`

**Interfaces:**
- Consumes: allo (Task 8), allo's harness `run.tcl` codegen. Does NOT use the shared `run_hls.sh`.
- Rationale: allo's native backend hard-asserts the `vitis_hls` binary in `HLSModule.__call__`
  (`assert is_available("vitis_hls")`), which is absent here. But `HLSModule.__init__`
  (via `s.build(target="vhls", mode="csim", project=...)`) *writes the project* (run.tcl + kernel.cpp)
  WITHOUT asserting. So we let allo generate its own `run.tcl`, supply a csim `host.cpp`, and drive
  it ourselves with `vitis-run --mode hls --tcl run.tcl` (never calling `mod()`).
- Note: target `vhls` (= platform `vivado_hls`) is used because its `run.tcl` does
  `add_files -tb host.cpp` + `csim_design -O` (a plain HLS csim flow). The `vitis_hls` platform
  instead emits an XRT/OpenCL host (unusable for `csim_design`). `vivado_hls` generates no host.cpp,
  so we provide one.
- Produces: a passing csim for allo's generated gemm project.

- [ ] **Step 1: Write `gen_gemm.py` — generate allo's project (run.tcl + kernel.cpp), no execution**

```python
# Generate allo's own Vitis HLS project for a gemm kernel and STOP before execution
# (allo's __call__ would assert vitis_hls, which we don't have). We then drive
# vitis-run --mode hls on the generated run.tcl ourselves.
import os, allo
from allo.ir.types import float32

M, K, N = 32, 32, 32

def gemm(A: "float32[32,32]", B: "float32[32,32]") -> "float32[32,32]":
    C: float32[32,32] = 0.0
    for i in range(32):
        for j in range(32):
            for k in range(32):
                C[i, j] += A[i, k] * B[k, j]
    return C

s = allo.customize(gemm)
prj = os.path.join(os.path.dirname(__file__), "prj")
# frequency=250 -> create_clock -period 4.00 ns (matches Stream-HLS). wrap_io=False keeps
# multi-dim array args (clean csim signature for a single top function).
configs = {"device": "u280", "frequency": 250, "mode": "csim"}
mod = s.build(target="vhls", mode="csim", project=prj, configs=configs, wrap_io=False)
print("PROJECT:", prj)
print("TOP:", s.top_func_name)
# Show the emitted top signature so host.cpp can match it.
with open(os.path.join(prj, "kernel.cpp")) as f:
    code = f.read()
import re
for m in re.finditer(r"void\s+([A-Za-z0-9_]+)\s*\(([^;{]*)\)", code):
    print("SIG:", m.group(1), "(", " ".join(m.group(2).split()), ")")
```

- [ ] **Step 2: Run it**

Run: `source $ROOT/env/allo.sh && python $ROOT/experiments/allo/gemm/gen_gemm.py`
Expected: prints `PROJECT: .../prj`, `TOP: gemm`, and a `SIG: gemm ( ... )` line. The project dir now
contains `run.tcl` and `kernel.cpp`.
> If `wrap_io=False` errors (frontend limitation), re-run with `wrap_io=True` and note that the
> emitted top takes flattened pointer args — adjust `host.cpp` (Step 3) to the flattened signature.
> Record the exact emitted signature.

- [ ] **Step 3: Write `host.cpp` csim testbench matching the emitted signature, copy into prj**

Inspect the signature from Step 2, then create `$ROOT/experiments/allo/gemm/host.cpp` (template
assumes `void gemm(float A[32][32], float B[32][32], float C[32][32])` from `wrap_io=False`):

```cpp
#include <cstdio>
#include <cmath>
#define N 32
void gemm(float A[N][N], float B[N][N], float C[N][N]);   // MATCH emitted signature
int main(){
  static float A[N][N],B[N][N],C[N][N],R[N][N];
  for(int i=0;i<N;i++)for(int j=0;j<N;j++){A[i][j]=0.01f*(i+j);B[i][j]=0.02f*(i-j);}
  for(int i=0;i<N;i++)for(int j=0;j<N;j++){float s=0;for(int k=0;k<N;k++)s+=A[i][k]*B[k][j];R[i][j]=s;}
  gemm(A,B,C);
  double e=0;for(int i=0;i<N;i++)for(int j=0;j<N;j++)e+=std::fabs(C[i][j]-R[i][j]);
  printf("total_abs_err=%g\n",e);
  if(e>1e-2){printf("FAIL\n");return 1;} printf("PASS\n");return 0;
}
```
Then copy it in:
```bash
cp $ROOT/experiments/allo/gemm/host.cpp $ROOT/experiments/allo/gemm/prj/host.cpp
```
> **Part:** `gen_gemm.py` already rewrites the generated `run.tcl` to `set_part {xcvu47p-fsvh2892-2-e}`
> (+ `-name ap_clk`). This is REQUIRED, not cosmetic: allo's default device `u280` →
> `xcu280-fsvh2892-2L-e` is **not installed** in Vitis 2025.2, so while csim ignores the part,
> `csynth` would fail with "Part is not installed". `xcvu47p-fsvh2892-2-e` is installed and matches
> scalehls/HIDA/Stream-HLS. Do NOT hand-sed — the rewrite lives in `gen_gemm.py` so it survives
> regeneration.
> If the emitted signature is flattened/different, rewrite the declaration + call + indexing in
> `host.cpp` to match before copying.

- [ ] **Step 4: Drive allo's run.tcl with vitis-run --mode hls**

Run:
```bash
source $ROOT/env/allo.sh
cd $ROOT/experiments/allo/gemm/prj
/opt/Xilinx/2025.2/Vitis/bin/vitis-run --mode hls --tcl run.tcl 2>&1 | tee csim.log
```
Expected: `csim_design` runs, the testbench prints `PASS`, and vitis-run exits 0.
> allo's run.tcl uses project name `out.prj` and `set_top gemm`; the `.log` should show
> "C-simulation finished successfully" / the testbench `PASS`.

- [ ] **Step 5: Commit** (gitignore the generated prj)

```bash
cd $ROOT
grep -q "experiments/allo/gemm/prj" .gitignore || echo "experiments/allo/gemm/prj/" >> .gitignore
git add .gitignore experiments/allo/gemm/gen_gemm.py experiments/allo/gemm/host.cpp && \
git commit -m "allo: generate native run.tcl + validate csim via vitis-run --mode hls

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Task 11: Status summary doc

**Files:**
- Create: `$ROOT/docs/scalehls-hida-allo/status.md`

**Interfaces:**
- Produces: a per-repo record of what was built and validated (mirrors the Stream-HLS `how-to-run` docs).

- [ ] **Step 1: Write `status.md`** capturing, per repo: build path used (out-of-tree shared LLVM vs in-tree fallback), conda env name + Python version, tool paths, the exact pipeline flags + `HLS_TOP` used, the gemm csim result (PASS/FAIL), and any contingencies hit (capital-`Polygeist` symlink, torch-mlir wheel skip, allo `.hls_code` accessor, gurobi license path). Include the one-line "how to re-run" for each repo:
  - scalehls: `source env/scalehls.sh && HLS_TOP=test_gemm bash experiments/common/vitis/run_hls.sh experiments/scalehls/gemm/hls csim`
  - hida: `source env/hida.sh && HLS_TOP=test_gemm bash experiments/common/vitis/run_hls.sh experiments/hida/gemm/hls csim`
  - allo: `source env/allo.sh && python experiments/allo/gemm/gen_gemm.py && (cd experiments/allo/gemm/prj && vitis-run --mode hls --tcl run.tcl)`

- [ ] **Step 2: Commit**

```bash
cd $ROOT && git add docs/scalehls-hida-allo/status.md && \
git commit -m "Document scalehls/HIDA/allo environment status + re-run commands

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>"
```

---

## Self-Review (completed against the spec)

- **Spec coverage:** §1 done-criteria → Tasks 4 (scalehls), 7 (HIDA), 10 (allo). §2/§4 LLVM strategy → Phase 0b (shared build) + Tasks 3/6 (out-of-tree + fallbacks). §5 isolation → Tasks 2/5/8 (conda) + 4/7/9 (env scripts). §6 vitis-run flow → Task 1 + per-repo csim. §7 who-runs-what → Phase 0 (user) vs Tasks 1–11 (agent). §8 risks → contingencies inlined (capital-Polygeist symlink, torch-mlir wheel skip, allo accessor, fallback builds). allo Gurobi+Vitis → Phase 0d + Tasks 8/10.
- **Placeholders:** none — every code/testbench/command is concrete; "discovery" steps give the exact command + how to consume output.
- **Type consistency:** `run_hls.sh <design_hls_dir> [task]` signature + `HLS_TOP`/`HLS_PART`/`HLS_PERIOD_NS` env contract used identically in Tasks 4 and 7 (allo Task 10 uses its own run.tcl); shared LLVM path `~/install/hanchenye-llvm-project/build` referenced consistently in Phase 0b and Tasks 3/6.
