# Baseline Experiment — Error Analysis

Root-cause analysis of every non-`ok` cell in the six-kernel × four-framework matrix
(`experiments/summary.csv`), produced by `experiments/scripts/run_all.sh`. See
`docs/how-to-run-baseline-experiment.md` for how the harness works.

All four frameworks ingest the **same** PyTorch `nn.Module` per kernel via their PyTorch
frontends. A cell can therefore fail at three distinct stages — **frontend import**,
**C simulation (csim)**, or **RTL co-simulation (cosim)** — and the same kernel lands
differently across frameworks. Failures group by *mechanism*, not by kernel.

## Status snapshot

| | vec_add | matmul | gemm | attention | gated_mlp | moe |
|---|---|---|---|---|---|---|
| **streamhls** | ok | ok | ok | ok | ok | import-fail |
| **scalehls**  | ok | ok | ok | csim-fail | csim-fail | import-fail |
| **hida**      | ok | ok | ok | csim-fail | csim-fail | import-fail |
| **allo**      | ok | ok | ok | import-fail | import-fail | import-fail |

14 `ok`, 4 `csim-fail`, 6 `import-fail`. Two failure classes are **genuine framework /
frontend limitations** (import-fail, and the attention numerical case); the rest are
**harness testbench-fidelity limitations** — the design synthesizes, but the
auto-generated testbench can't validate it functionally. QoR (`csynth`) is collected
wherever synthesis is reached, including for `csim-fail` cells.

---

## 1. import-fail — the frontend cannot ingest the model

`import-fail` means the framework's PyTorch frontend rejected the module before any HLS
was produced. This is a real expressivity limit of the frontend.

### 1a. `moe` — every framework

`moe` does **data-dependent routing**: `torch.topk` → `torch.where` → a Python `for`
loop over experts with `len(rows)` and dynamic indexing (`moe.py:31-42`). No static-shape
frontend can lower this:

- **streamhls / scalehls / hida** (torch-mlir):
  `RuntimeError: ... ModuleList/Sequential indexing is only supported with integer
  literals` — the `ParameterList`/expert loop indexes with a runtime value, and the
  top-k/`where` control flow has data-dependent shapes that torch-mlir cannot convert to
  static MLIR.
- **allo** (torch.fx):
  `RuntimeError: 'len' is not supported in symbolic tracing by default` — `len(rows)` on a
  trace-time-unknown tensor breaks symbolic tracing.

This is expected and was flagged in the design: `moe` is the data-dependent kernel.

### 1b. `attention` and `gated_mlp` — allo only

allo's frontend (`allo/allo/frontend/pytorch.py`) translates a `torch.fx` graph via a
`TorchBuilder` that has a fixed set of `build_<op>` handlers:

```
add sub mul div matmul  softmax log_softmax gelu relu  linear layernorm conv
batchnorm maxpool avgpool  transpose permute view reshape concat repeat tril
zeros ones identity getitem getattr ...
```

There is **no `build_exp` and no `build_silu`**. When an unsupported op is hit, the fx
node's target resolves to a missing handler:

- `attention` uses `torch.exp` (exp-normalize softmax, `attention.py:25`) →
  `AttributeError: 'TorchBuilder' object has no attribute 'build_None'`.
- `gated_mlp` uses `F.silu` (SwiGLU, `gated_mlp.py:24`) → same `build_None` error.

So allo cleanly handles the elementwise/matmul kernels (`vec_add`, `matmul`, `gemm`) and
rejects the transcendental/activation ones. scalehls/hida/streamhls accept these via
torch-mlir (they synthesize), so this is specifically allo's narrower frontend.

---

## 2. cosim-fail — RESOLVED (split accumulator port)

> Status: **fixed**. scalehls/hida `gemm` and `matmul` were initially `cosim-fail`
> (csim PASS, cosim FAIL). They are now `ok` (csim+cosim PASS) after a targeted rewrite.

**Symptom.** scalehls/hida `gemm`/`matmul`: csim passed, but cosim aborted with the C-TB
re-run producing 2044 mismatches (`co-simulation finished: FAIL`).

**Root cause.** These kernels accumulate over K (`C += A·B`). ScaleHLS's torch pipeline
bufferizes the in-place output accumulator `C` into **two separate top-level ports** — a
read port and a write port — meant to alias one memory so partial sums persist across
K-tiles. Confirmed in the emitted code: the top is
`void forward(A, B, v58, v59)`, where `node5` reads `v58`, `node1` writes `v59`, and
`node2` re-seeds the accumulator from the read port at each K-tile boundary
(`v18 = ((k)==0) ? 0.0 : v_read`).

- In **csim** the testbench passes the same C array for both ports → one buffer, read +
  write works → PASS.
- In **cosim** Vitis re-runs the C testbench to capture per-port transactions for the RTL
  and treats the two ports as **physically distinct memory interfaces**; the C-level
  aliasing does not exist in hardware, so the replay mismatches and cosim fails.

This was a *harness/testbench* limitation, not a synthesis bug — the design is functionally
correct (csim passes), and the QoR is real.

**Fix** (`experiments/scripts/merge_accum_port.py`, invoked by the scalehls/hida adapters
after `scalehls-translate`). When the emitted top has exactly **two** "middle"
(output-shaped) params — the single-accumulator case, i.e. gemm/matmul — the read port is
removed from the top signature and the inner node call is fed the single write/output port
in its place:

```
void forward(A, B, v58, v59) { ... forward_node0(B, A, v58, v59); }   // before
void forward(A, B, v59)      { ... forward_node0(B, A, v59, v59); }   // after
```

The top now has one in-out accumulator port; the aliasing is *internal* to the kernel
(passing `v59` twice to `node0`), which cosim does not capture. Result: scalehls and hida
`gemm`/`matmul` now pass **csim and cosim**. (The transform is a no-op for kernels with 0,
1, or >2 middle params, so it never touches `vec_add`, `attention`, or `gated_mlp`.)

Note the QoR shifts slightly versus the pre-fix design (the merged in-out port changes
memory architecture; ScaleHLS scheduling is also not bit-reproducible run-to-run).

---

## 3. csim-fail — testbench can't validate (design still synthesizes)

`csim-fail` means the design synthesized and QoR was collected (via a csynth-only
fallback), but the auto-generated testbench's output did not match the PyTorch golden.
These are the two remaining hard cases for the harness's automatic testbench.

### 3a. `gated_mlp` — scalehls / hida (testbench mapping limitation)

torch-mlir bakes the `nn.Linear` weights as constants, then ScaleHLS **externalizes** them
as trailing top ports (transposed) and also splits **multiple** output-shaped accumulators.
The emitted top is, e.g.:

```
void forward(x, v139, v140, v141, gateᵀ[32][48], upᵀ[32][48], downᵀ[48][32])
```

and crucially the middle params are **not one accumulator**: `node9` uses `v139` for the
gate-projection accumulator while `node0` uses `v140`/`v141` as the output pair
(distinct from the §2 single-accumulator case). `gen_tb.py`'s positional heuristic
(alias all middle params to one output buffer, feed weights in order) cannot reproduce
this multi-accumulator topology → ~8/128 elements mismatch → `csim-fail`. The
`merge_accum_port.py` fix does **not** apply (it only handles exactly 2 middle params).

This is a harness limitation, not a framework limitation: the design synthesizes and the
QoR is valid. A correct testbench would require per-node read/write analysis of the
emitted dataflow to assign each port — out of scope for the current auto-testbench.

### 3b. `attention` — scalehls / hida (genuine numerical tolerance)

`attention` has no weights and no accumulator split (a single output port), so the
testbench mapping is clean — yet ~13/32 outputs exceed the `atol=rtol=1e-2` tolerance, and
**the mismatch count varies build-to-build (13 vs 14)**. The values sit right at the
tolerance boundary. The cause is numerical: ScaleHLS/HIDA lower the exp-normalize softmax
(`exp`, reduction, divide) with different floating-point op ordering and a hardware `exp`
under `-unsafe_math_optimizations`, and the per-build scheduling is not bit-reproducible,
so a handful of borderline elements flip across the threshold.

This is the one `csim-fail` that reflects a real C-vs-golden numerical difference rather
than a testbench-mapping bug. Options if exact agreement is wanted: raise the tolerance for
transcendental-heavy kernels, or compare against an HLS-math reference instead of the
PyTorch golden. The QoR is unaffected and is collected.

---

## Summary of causes

| cell(s) | status | class | cause |
|---|---|---|---|
| `*/moe` | import-fail | frontend limit | data-dependent topk/where/`len` — not statically lowerable |
| `allo/attention`, `allo/gated_mlp` | import-fail | frontend limit | allo torch.fx has no `exp` / `silu` handler |
| `scalehls,hida / gemm,matmul` | ok (was cosim-fail) | harness, fixed | split accumulator port merged to one in-out port (`merge_accum_port.py`) |
| `scalehls,hida / gated_mlp` | csim-fail | harness limit | externalized weights + multi-accumulator signature not auto-mappable |
| `scalehls,hida / attention` | csim-fail | numerical | softmax/`exp` float-order diff vs PyTorch golden at `1e-2` tolerance |
