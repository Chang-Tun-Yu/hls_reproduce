# HLS Reproduction — Workflow Requirements

Requirements for reproducing the HLS papers (Stream-HLS first; allo, scalehls,
ScaleHLS-HIDA later) on a single shared machine. These are the constraints the
workflow must satisfy; implementation details live in each tool's `how-to-run`.

## R1. Multi-project isolation on one machine

- All four repos (allo, scalehls, Stream-HLS, ScaleHLS-HIDA) must coexist on the
  same machine **without interfering** with each other.
- Isolation does not need to be a VM — lightweight is fine — but must be real:
  - **One conda env per repo** for Python deps.
  - **No system-wide installs.** Tools link against in-place build directories;
    nothing goes into `/usr/local` or the base env.
- **Do not build/install LLVM twice when it can be shared.** Only repos pinning
  the *same* LLVM may share a build (scalehls + ScaleHLS-HIDA share the
  `hanchenye/llvm-project` commit). Repos on different LLVM versions
  (Stream-HLS = 18.1.2, allo = its own) each get their own build, kept under
  `~/install/` for reuse.

## R2. HLS synthesis must use `vitis-run`, not `vitis_hls`

- Drive Vitis HLS through **`vitis-run --mode hls --tcl <script>`**.
  Do **not** depend on a `vitis_hls` binary or the compatibility shim — Vitis
  2025.2 ships no `vitis_hls`.
- Parameters (part, clock, task, top, sources) are passed by **environment
  variables**, not Tcl positional `argv` (which `vitis-run` cannot forward).
- Pattern of reference: `~/research/vitis_template/` (env-driven `*.tcl` +
  Makefile/driver that sets the env and surfaces reports).

## R3. Correct target part and clock

- Default FPGA part: **`xcvu47p-fsvh2892-2-e`**.
- Default clock: **4.0 ns (250 MHz)**.
- These defaults must be **overridable per run** (e.g. a different part/period on
  the command line) without editing source.
- Defaults must match across the generator and the synthesis script so a design
  is synthesized for the part it was generated for.

## R4. Reports and result collection

- Every synthesis run must **write/surface a report** to a predictable location
  (a `reports/` dir under the design).
- There must be a way to **collect results across all designs into one table**
  (CSV) with: target/estimated clock, Fmax, latency (cycles/interval), pipeline
  type, resource totals (BRAM/DSP/FF/LUT/URAM), utilization %, and **per-SLR %**
  (the per-SLR numbers matter because designs can overflow a single SLR even when
  whole-device utilization looks low).

## R5. A systematic runner

- A single, repeatable interface to run any HLS task — **csim, syn, cosim,
  tocosim, full, pnr** — across **one or many** designs.
- Must support selecting designs by name/pattern and an "all" mode for sweeps.
- Must include `list`, `report`, `summary`, and `clean` operations.
- Built so that growing the design set (the full benchmark sweep) needs no
  per-design wiring: generate → `run all` → `summarize`.

## R6. Where code lives

- HLS workflow scripts live **inside each repo** (for Stream-HLS:
  `Stream-HLS/examples/` and `examples/scripts/`).
- **No workflow scripts at the top level** of the reproduction repo
  (`hls_reproduce/`). The top level holds only submodules, `env/`, and `docs/`.

## R7. Git layout

- Each repo's local changes go on a dedicated **`reproduce` branch** in that
  repo's fork (`Chang-Tun-Yu/<repo>`), not on `main`/`master`.
- The top-level repo tracks each submodule on its `reproduce` branch
  (`.gitmodules` `branch = reproduce`) and records the pointer.
- **Generated build output is git-ignored** (`examples/designs/`, build dirs,
  logs) — it is large (1 GB+/design) and fully regenerable.
- **Remotes use SSH** (`git@github.com:Chang-Tun-Yu/<repo>.git`).

## R8. Fidelity expectations

- Reproduce the artifact **end-to-end**: front-end → global scheduler
  (AMPL/Gurobi) → HLS C++ → synthesis QoR.
- Toolchain drift is **acknowledged, not hidden**: the paper used Vitis HLS
  2023.2; this machine uses 2025.2, so QoR is close but not bit-identical.
  Report what was actually run.

---

## Status (Stream-HLS)

| Requirement | State |
|---|---|
| R1 isolation (conda per repo, shared external LLVM) | ✅ Stream-HLS done |
| R2 vitis-run flow | ✅ |
| R3 part/clock (xcvu47p @ 4.0 ns, overridable) | ✅ |
| R4 reports + CSV summary (incl. per-SLR %) | ✅ |
| R5 systematic runner (`examples/Makefile`) | ✅ |
| R6 scripts inside repo, none at top level | ✅ |
| R7 reproduce branch + ignore designs + SSH remotes | ✅ |
| R8 end-to-end + drift noted | ✅ gemm validated |

Other three repos: not started — reuse R1–R7 as the template.

See: `docs/Stream-HLS/how-to-run.md`,
`docs/superpowers/specs/2026-06-22-streamhls-reproduction-design.md`.
