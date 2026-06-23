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

`moe` is expected at `lower-fail` (data-dependent top-k routing — `aten.where`).
