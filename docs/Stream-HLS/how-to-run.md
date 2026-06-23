# Stream-HLS — How to Run

End-to-end guide for the Stream-HLS reproduction on this machine: generate an
optimized HLS design from a PyTorch model, then synthesize it with Vitis HLS and
collect QoR (timing / latency / resource) numbers.

Everything below is already built and verified on this machine. If you are
setting up from scratch, see [setup notes](#appendix-setup-notes) at the end.

---

## 0. Prerequisites (already done on this machine)

| Component | Where | Notes |
|---|---|---|
| LLVM/MLIR 18.1.2 (Debug) | `~/install/llvm-project/build` | External manual build; not the submodule |
| Stream-HLS tools | `Stream-HLS/build/bin` | `streamhls-opt`, `streamhls-translate` |
| conda env `streamhls` | Python 3.11 | torch + torch-mlir (front-end) |
| conda env `ampl` | AMPL + Gurobi | scheduler solver; academic license |
| Vitis HLS 2025.2 | `/opt/Xilinx/2025.2` | synthesis via `vitis-run` |
| Activation script | `env/streamhls.sh` | wires all of the above onto PATH |

---

## 1. Activate the environment (once per shell)

```bash
cd /home/ubuntu/research/hls_reproduce
source env/streamhls.sh
```

This activates the `streamhls` conda env and puts `streamhls-opt`,
`streamhls-translate`, and `ampl` on PATH, and sets `XILINX_HLS` to the Vitis
2025.2 headers. It prints an `[streamhls] env ready:` summary.

---

## 2. Generate a design (PyTorch → MLIR → HLS C++ → csim)

Run from the `examples/` directory (the script uses relative paths):

```bash
cd Stream-HLS/examples
python run_streamhls.py -b polybench -k gemm -O5
```

- `-b <benchmark>` — benchmark group (`polybench`, `cnns`, `transformers`, `mlps`, `synthetic`, …)
- `-k <kernel>` — kernel/model name (run `python run_streamhls.py -h` for options)
- `-O<n>` — optimization level: `1`..`5` (5 = permutation + parallelization + combined scheduling)

This runs Torch-MLIR → the AMPL/Gurobi global scheduler → HLS C++ emission →
g++ csim (functional check). Output lands in:

```
designs/<benchmark>/opt<n>/<kernel>_<dsps>/<kernel>/
├── hls/
│   ├── src/<kernel>.cpp        # synthesizable kernel
│   ├── src/<kernel>_tb.cpp     # testbench (host)
│   ├── data/                   # golden I/O
│   └── hls.tcl                 # synth script (copied from examples/scripts/)
└── mlir/                       # input/kernel/host MLIR, graphs, solver models
```

`<dsps>` is the DSP budget, set near the top of `run_streamhls.py`
(`dsps = 9024`, the full xcvu47p device). **There is no part auto-detection** —
if you target a different board, set this manually to match.

Expected tail of a good run:

```
Combined solver: Combined Latency: <cycles>
Total DSPs: <n>
Generated HLS for gemm
Running csim for gemm...
Success!
```

---

## 3. Synthesize + collect QoR (Vitis HLS via `vitis-run`)

Synthesis is driven by `vitis-run --mode hls` (no `vitis_hls` binary). Use the
Makefile orchestrator in `examples/`:

```bash
cd Stream-HLS/examples

make list                     # show all generated designs
make syn      DESIGN=gemm     # C-synthesis on designs matching regex 'gemm'
make report   DESIGN=gemm     # print the csynth report
make summary                  # all reports -> designs/hls_summary.csv
```

### Targets

| Target | Action |
|---|---|
| `csim` | C simulation |
| `syn` | C synthesis (timing + resources) |
| `cosim` | csynth → C/RTL co-simulation |
| `tocosim` | csim → csynth → cosim |
| `full` | csim → csynth → cosim → export → pnr |
| `pnr` | csynth → export_design (impl) |
| `report` | cat the surfaced csynth report(s) |
| `summary` | parse all reports → `designs/hls_summary.csv` |
| `clean` | remove a design's HLS project / logs / reports |
| `list` | list discovered designs |

### Selection & overrides

- `DESIGN=<regex|all>` — regex matched against each design's `hls/` path
  (`gemm`, `polybench`, `opt5`, `all`). Default `all`.
- Part / clock default to `xcvu47p-fsvh2892-2-e` / `4.0` ns (250 MHz), overridable:
  ```bash
  make syn DESIGN=gemm PART=xcu280-fsvh2892-2L-e PERIOD=3.33
  ```

A csynth run takes roughly 10 min/design here. The report is surfaced to
`<design>/hls/reports/forward_csynth.rpt`, and `make summary` tabulates timing,
latency, resource totals, utilization %, and **per-SLR %** for every design.

### Run one design without the Makefile

```bash
bash scripts/run_hls.sh designs/polybench/opt5/gemm_9024/gemm/hls syn
```

---

## 4. Typical end-to-end session

```bash
cd /home/ubuntu/research/hls_reproduce && source env/streamhls.sh
cd Stream-HLS/examples
python run_streamhls.py -b polybench -k gemm -O5    # generate + csim
make syn DESIGN=gemm                                # synthesize
make summary                                        # collect QoR -> CSV
column -t -s, designs/hls_summary.csv               # view
```

---

## 5. The pieces (where to edit)

| File | Role |
|---|---|
| `examples/run_streamhls.py` | front-end driver; DSP budget, opt level, tiling, time limit |
| `examples/scripts/hls.tcl` | env-driven Vitis HLS script for `vitis-run` (part/clock/task) |
| `examples/scripts/run_hls.sh` | per-design synth driver + report surfacing |
| `examples/scripts/parse_report.py` | csynth report → CSV |
| `examples/Makefile` | orchestrator over all generated designs |

Part / clock live in **two** consistent places: defaults in `examples/Makefile`
(`PART`, `PERIOD`) and in `examples/scripts/hls.tcl`. The Makefile passes its
values through, so overriding on the `make` command line is enough for one-offs.

---

## Caveats

- **Vitis version drift:** the paper used Vitis HLS **2023.2**; this machine uses
  **2025.2**. QoR numbers are in the same ballpark but not bit-identical to the paper.
- **Part is manual:** `run_streamhls.py`'s `dsps` is not derived from the part.
  Match it to your target board, and remember the scheduler models *only* DSPs
  (and tiling) — not LUT/FF/BRAM — so a design can fit the DSP budget yet still
  overflow LUTs/SLR.
- **AMPL license** is a temporary academic license; renew in the AMPL portal if
  it expires.

---

## Appendix: setup notes

- LLVM built per `Stream-HLS/README.md` (Debug + asserts, mlir, lld) plus
  `-DLLVM_TARGETS_TO_BUILD=host -DLLVM_USE_SPLIT_DWARF=ON`, in
  `~/install/llvm-project/build`.
- Stream-HLS built with `./build-streamhls.sh ~/install/llvm-project`.
- AMPL+Gurobi installed in the `ampl` conda env via `amplpy.modules`; exposed on
  PATH by a conda `activate.d` hook.
- Full design rationale: `docs/superpowers/specs/2026-06-22-streamhls-reproduction-design.md`.
