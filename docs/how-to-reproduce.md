# How to Reproduce — Stream-HLS / allo / scalehls / HIDA

One command per framework reproduces that framework's **gemm** end-to-end through its **own** flow
(generate → csim → csynth → cosim) on Vitis HLS, and captures the log + QoR. This reproduces each
framework's native pipeline on gemm — it is **not** an attempt to match the papers' exact published
numbers.

All synthesis targets **`xcvu47p-fsvh2892-2-e` @ 4.0 ns (250 MHz)** and uses
`vitis-run --mode hls` (this machine has no `vitis_hls` binary).

## Run it

```bash
cd /home/ubuntu/research/hls_reproduce
bash reproduce/streamhls.sh
bash reproduce/allo.sh
bash reproduce/scalehls.sh
bash reproduce/hida.sh
```

Each script is self-contained: it activates the framework's env (`env/<fw>.sh`), generates the
design into `reproduce/work/<fw>/`, drives Vitis HLS, then writes the outputs below.

## Prerequisites (already set up on this machine)

- Per-framework conda envs + LLVM builds — see
  `docs/superpowers/specs/2026-06-22-streamhls-reproduction-design.md` and
  `docs/superpowers/specs/2026-06-25-scalehls-hida-allo-environment-design.md`.
- Vitis HLS 2025.2 at `/opt/Xilinx/2025.2`.
- A valid AMPL/Gurobi academic license for `streamhls.sh` (the Stream-HLS scheduler) and a Gurobi
  WLS license at `~/secret/gurobi.lic` used by allo's env.

## Outputs

| Path | What |
|---|---|
| `reproduce/logs/<fw>.log` | full run log (gitignored) |
| `reproduce/results/<fw>_gemm_csynth.rpt` | raw csynth QoR report (committed) |
| `reproduce/results/summary.csv` | one row per framework (committed) |

`summary.csv` columns: `framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM`.
Example (your numbers will match if the toolchain is unchanged):

```
framework,kernel,part,clock_ns,csim,cosim,latency_cycles,II,LUT,FF,DSP,BRAM
allo,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,PASS,17627,17628,3270,4643,10,0
scalehls,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,PASS,1300,1303,27382,51751,211,0
hida,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,PASS,180232,180224,4768,4194,11,3
streamhls,gemm,xcvu47p-fsvh2892-2-e,4.0,PASS,PASS,7129,7130,504278,967843,8642,480
```

> The `streamhls` row above shows `cosim=PASS` from a verified `COSIM=1` run. A **default**
> `bash reproduce/streamhls.sh` runs csim+csynth only and records `cosim=NA` (see below).

## Per-framework flow notes

- **scalehls / hida** — `cgeist test_gemm.c` → `scalehls-opt` (`-scalehls-dse-pipeline` /
  `-hida-cpp-pipeline`) → `scalehls-translate -scalehls-emit-hlscpp -emit-vitis-directives`, then the
  shared `experiments/common/vitis/run_hls.sh` (`-flow_target vivado`). HIDA ships no gemm sample, so
  it borrows scalehls's `test_gemm.c` (32×32). Full csim + csynth + cosim.
- **allo** — `reproduce/src/allo_gen_gemm.py` generates allo's own `run.tcl` + `kernel.cpp`
  (part rewritten to `xcvu47p`), then `vitis-run --mode hls --tcl run.tcl` runs csim + csynth + cosim.
- **streamhls** — `run_streamhls.py -b polybench -k gemm -O5` (PyTorch → MLIR → AMPL/Gurobi
  scheduler → HLS C++ → **native g++ csim**), then Stream-HLS's own `examples/scripts/run_hls.sh`.
  - **Default = csim + csynth** (fast; csynth always runs).
  - **cosim is opt-in:** `COSIM=1 bash reproduce/streamhls.sh` runs the full csim+csynth+cosim
    (`toCosim`). cosim is the slow part — XSIM RTL co-simulation of this large design takes ~20 min,
    so it is off by default. The script exports `PRJ_PATH=<abs design dir>` so the testbench (which
    reads golden data via `getenv("PRJ_PATH")`) loads real data; verified `cosim=PASS`.
  - Stream-HLS's gemm is a much larger design (full 9024-DSP budget) than the 32×32 gemm used by the
    other three, so its QoR is not directly comparable.

## Notes

- `reproduce/work/` and `reproduce/logs/` are gitignored; `reproduce/results/` is committed.
- Scripts wipe their own `reproduce/work/<fw>/` subtree on each run, so reruns are clean.
- `experiments/` is reserved for the six local kernels (`experiments/Stream-HLS/`) and the shared
  `experiments/common/vitis/` HLS driver — not these single-example reproductions.
