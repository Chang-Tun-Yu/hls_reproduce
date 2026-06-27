# `reproduce/` — One-Command Per-Framework gemm Reproduction — Design / Spec

**Date:** 2026-06-27
**Status:** Design approved — ready for implementation plan
**Scope (this spec):** A single top-level `reproduce/` folder with one bash script per framework
(`streamhls.sh`, `allo.sh`, `scalehls.sh`, `hida.sh`) that each reproduce that framework's **gemm**
example end-to-end (generate → csim → csynth → cosim) and capture the log + QoR. Plus a unified
`docs/how-to-reproduce.md`. Implemented **allo first** as the template, then scalehls, HIDA, streamhls.

---

## 1. Goal & success criteria

- **Goal:** Make it trivial to reproduce each framework's HLS result for a representative kernel:
  `bash reproduce/<framework>.sh` runs the framework's **native** flow on **gemm**, drives Vitis HLS
  through csim/csynth/cosim, and drops the log + QoR into `reproduce/`. This is a runnable
  reproduction harness over each framework's own flow — **not** an attempt to match the papers'
  exact published numbers.
- **Done when:** each of the four scripts runs clean end-to-end and produces:
  - `reproduce/logs/<fw>.log` (full run log, showing csim + cosim PASS and the synth summary),
  - `reproduce/results/<fw>_gemm_csynth.rpt` (raw csynth QoR report),
  - one appended row in `reproduce/results/summary.csv`.
  And `docs/how-to-reproduce.md` documents all four; `docs/Stream-HLS/how-to-run.md` is deleted.

## 2. Decisions (locked)

| Topic | Decision |
|---|---|
| Reproduce meaning | Run each framework's OWN flow on one example + collect QoR. NOT matching paper tables. |
| Example | **gemm** for all four (already verified end-to-end on allo/scalehls/HIDA; csim verified on Stream-HLS). |
| Layout | **One top-level `reproduce/`** with 4 scripts: `streamhls.sh`, `allo.sh`, `scalehls.sh`, `hida.sh`. |
| Stages | **gen → csim → csynth → cosim** per script. |
| Result | `results/<fw>_gemm_csynth.rpt` + one-line row in `results/summary.csv`; full `logs/<fw>.log`. |
| HLS flow driver | `experiments/common/vitis/{run_hls.sh,hls.tcl}` **stays in experiments/** and is called by `scalehls.sh`/`hida.sh`. |
| Migration | Move gemm-specific inputs (allo `gen_gemm.py`+`host.cpp`, testbenches) into `reproduce/src/`; **delete `experiments/{scalehls,hida,allo}`**. `experiments/` keeps only `Stream-HLS` (six kernels) and `common/`. |
| Doc | New `docs/how-to-reproduce.md` (all four); **delete `docs/Stream-HLS/how-to-run.md`**. |
| Spec structure | One spec (this); implement **allo first**, then scalehls, HIDA, streamhls. |
| Part / clock | `xcvu47p-fsvh2892-2-e` @ 4.0 ns (250 MHz) — consistent with the env-validation milestone. |

## 3. Folder layout

```
reproduce/
  streamhls.sh        # bash reproduce/streamhls.sh -> reproduce Stream-HLS gemm
  allo.sh
  scalehls.sh
  hida.sh
  src/                                  # gemm-specific inputs (committed)
    allo_gen_gemm.py                    #   moved from experiments/allo/gemm/gen_gemm.py
    allo_host.cpp                       #   moved from experiments/allo/gemm/host.cpp (C = A·B)
    scalehls_hida_gemm_tb.cpp           #   shared scalehls/HIDA testbench (alpha,beta,C,A,B)
  work/                                 # generated designs + Vitis work dirs (GITIGNORED)
    <fw>/...
  logs/                                 # <fw>.log (committed or gitignored — see §7)
    <fw>.log
  results/
    <fw>_gemm_csynth.rpt                # raw QoR report (committed)
    summary.csv                         # one row per framework (committed)
```

- `experiments/common/vitis/{run_hls.sh,hls.tcl}` is unchanged and referenced by `scalehls.sh`/`hida.sh`.
- `experiments/{scalehls,hida,allo}` are removed; `experiments/Stream-HLS` (six-kernel harness) is untouched.

## 4. Per-script behavior

Each script: `set -euo pipefail`, resolve repo root, activate the framework env, run the framework's
native generate flow into `reproduce/work/<fw>/`, drive Vitis HLS (csim+csynth+cosim), then write the
log, copy the csynth report, and append a row to `summary.csv`. All four take no arguments.

### 4.1 `scalehls.sh` / `hida.sh`
1. `source env/scalehls.sh` (resp. `env/hida.sh`).
2. `cgeist samples/polybench/gemm/test_gemm.c -function=test_gemm -S -memref-fullrank -raise-scf-to-affine`
   → `work/<fw>/gemm/hls/src/` ; then
   `scalehls-opt <pipeline> | scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives`
   → `work/<fw>/gemm/hls/src/gemm.cpp`.
   - scalehls pipeline: `-scalehls-dse-pipeline="top-func=test_gemm target-spec=<config.json>"`.
   - HIDA pipeline: `-hida-cpp-pipeline="top-func=test_gemm loop-tile-size=8 loop-unroll-factor=4"`.
3. `cp reproduce/src/scalehls_hida_gemm_tb.cpp work/<fw>/gemm/hls/src/gemm_tb.cpp`.
4. `HLS_TOP=test_gemm bash experiments/common/vitis/run_hls.sh work/<fw>/gemm/hls toCosim`
   (flow_target `vivado`; runs csim+csynth+cosim).
5. Copy `.../hls_gemm/solution1/syn/report/test_gemm_csynth.rpt` → `results/<fw>_gemm_csynth.rpt`;
   parse + append `summary.csv`; tee everything to `logs/<fw>.log`.

### 4.2 `allo.sh`
1. `source env/allo.sh`.
2. Run `reproduce/src/allo_gen_gemm.py "csim|csyn|cosim"` (run from a non-repo-root cwd to avoid the
   `./allo` namespace shadow; the script writes `work/allo/gemm/prj/` and rewrites `run.tcl` to the
   installed `xcvu47p` part). Output dir is parameterized to `reproduce/work/allo/gemm/prj`.
3. `cp reproduce/src/allo_host.cpp work/allo/gemm/prj/host.cpp`.
4. `cd work/allo/gemm/prj && vitis-run --mode hls --tcl run.tcl` (csim+csynth+cosim).
5. Copy `out.prj/solution1/syn/report/gemm_csynth.rpt` → `results/allo_gemm_csynth.rpt`; parse +
   append `summary.csv`; tee to `logs/allo.log`.

> `allo_gen_gemm.py` is the migrated `gen_gemm.py`, generalized to take an output project dir
> (default `reproduce/work/allo/gemm/prj`) so nothing lands in `experiments/`.

### 4.3 `streamhls.sh`
1. `source env/streamhls.sh` (conda `streamhls` + ampl/Gurobi + Vitis).
2. `cd Stream-HLS/examples && python run_streamhls.py -b polybench -k gemm -O5` (PyTorch→MLIR→
   AMPL/Gurobi scheduler→HLS C++→g++ csim). Design lands under
   `Stream-HLS/examples/designs/polybench/opt5/gemm_*/gemm/hls/`.
3. Synthesis+cosim via Stream-HLS's **own** `examples/scripts/run_hls.sh <design_hls_dir> toCosim`.
4. Copy the csynth report → `results/streamhls_gemm_csynth.rpt`; parse + append `summary.csv`;
   tee to `logs/streamhls.log`.

> Stream-HLS generates into its own `examples/designs/` tree (its native behavior); the script
> copies only the log + report back into `reproduce/`. The Stream-HLS design tree stays gitignored
> as today.

## 5. Result / QoR format

`reproduce/results/summary.csv` — header + one row per framework:

```
framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM
```

- `csim`/`cosim` ∈ {PASS, FAIL, NA}; numeric QoR parsed from each `*_csynth.rpt`
  (latency / initiation interval / resource totals). A small parser (shared awk/python helper in
  `reproduce/`) extracts these from the report. Raw `.rpt` files are kept for full detail.

## 6. Documentation

`docs/how-to-reproduce.md`:
- one-liner per framework (`bash reproduce/<fw>.sh`), prerequisites (envs already built; see the
  env-setup specs), where logs/results land, and how to read `summary.csv`.
- Note the part/clock and that this reproduces each framework's own flow on gemm (not paper numbers).
- Delete `docs/Stream-HLS/how-to-run.md` (superseded).

## 7. Risks / open items

- **Stream-HLS csynth/cosim:** only **csim** was verified previously. Its native `run_hls.sh` uses
  `-flow_target vitis`; the polybench gemm design must be confirmed to pass csynth+cosim during
  implementation. This is the primary unknown (allo/scalehls/HIDA full flow already passes).
- **AMPL/Gurobi license** must be valid for `streamhls.sh` generation (academic license; see env
  spec — note expiry).
- **allo import shadowing:** `allo_gen_gemm.py` must run from a non-repo-root cwd.
- **`logs/` commit policy:** logs can be large; decide at impl whether to commit `logs/` or gitignore
  it (results/ + summary.csv are committed regardless). Default: gitignore `reproduce/work/` and
  `reproduce/logs/`, commit `reproduce/results/`.
- **Idempotency:** scripts wipe/recreate their `work/<fw>/` subtree on each run so reruns are clean.

## 8. Out of scope (this spec)

- Bridging the six local kernels into scalehls/HIDA/allo (that's `experiments/`, a future spec).
- Full native benchmark sweeps / multiple kernels per framework.
- Matching the papers' exact published QoR numbers.
- Changes to the env-setup (already complete) beyond what the scripts source.
