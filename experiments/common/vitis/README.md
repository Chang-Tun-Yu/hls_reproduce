# Shared `vitis-run` HLS driver (scalehls / HIDA)

Drives AMD Vitis HLS through **`vitis-run --mode hls`** (this machine has no `vitis_hls`
binary). Used by the **scalehls** and **HIDA** environment validations to compile and run a
generated HLS C++ design through **csim** (and optionally syn/cosim/pnr). scalehls and HIDA ship
no HLS scripts of their own, so this wrapper provides one.

> **allo is different:** it generates its *own* `run.tcl` (via `s.build(target="vhls", ...)`),
> which is driven directly with `vitis-run --mode hls --tcl run.tcl` — it does NOT use this
> wrapper. See `experiments/allo/`.

## Usage

```bash
run_hls.sh <design_hls_dir> [task]
```

- `<design_hls_dir>` — a directory containing `src/<kernel>.cpp`. The `<kernel>` name is the
  basename of the directory *containing* the `hls` dir, e.g. for
  `experiments/scalehls/gemm/hls` the kernel is `gemm` and the source is
  `experiments/scalehls/gemm/hls/src/gemm.cpp`.
- `[task]` — one of `csim | syn | cosim | toCosim | all | pnr` (default: `csim`).
- For `csim`/`cosim`/`toCosim`/`all` a testbench `src/<kernel>_tb.cpp` must exist (with a `main()`
  that returns non-zero on mismatch).

## Parameters (env overrides)

| Var | Default | Meaning |
|---|---|---|
| `HLS_TOP` | `forward` | top function name (set to the emitted top, e.g. `test_gemm`, `gemm`) |
| `HLS_PART` | `xcvu47p-fsvh2892-2-e` | FPGA part (same as Stream-HLS) |
| `HLS_PERIOD_NS` | `4.0` | clock period in ns (250 MHz) |
| `VITIS_RUN` | `/opt/Xilinx/2025.2/Vitis/bin/vitis-run` | vitis-run binary |

Parameters are passed to `hls.tcl` via `HLS_*` environment variables because `vitis-run` cannot
pass Tcl argv.

## Example

```bash
HLS_TOP=test_gemm run_hls.sh experiments/scalehls/gemm/hls csim
```

Logs land in `<design_hls_dir>/logs/<task>.log`; the csynth report (for syn/cosim/all/pnr) is
copied to `<design_hls_dir>/reports/<top>_csynth.rpt`.
