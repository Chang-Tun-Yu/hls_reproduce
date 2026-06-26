# Generate allo's own Vitis HLS project for a gemm kernel and STOP before execution
# (allo's HLSModule.__call__ would assert vitis_hls, which we don't have). We then drive
# `vitis-run --mode hls` on the generated run.tcl ourselves.
import os, re, allo
from allo.ir.types import float32


def gemm(A: "float32[32,32]", B: "float32[32,32]") -> "float32[32,32]":
    C: float32[32, 32] = 0.0
    for i in range(32):
        for j in range(32):
            for k in range(32):
                C[i, j] += A[i, k] * B[k, j]
    return C


s = allo.customize(gemm)
prj = os.path.join(os.path.dirname(os.path.abspath(__file__)), "prj")
# frequency=250 -> create_clock -period 4.00 ns (matches Stream-HLS). wrap_io=False keeps
# multi-dim array args (clean csim signature for a single top function).
configs = {"device": "u280", "frequency": 250, "mode": "csim"}
mod = s.build(target="vhls", mode="csim", project=prj, configs=configs, wrap_io=False)
print("PROJECT:", prj)
print("TOP:", s.top_func_name)
with open(os.path.join(prj, "kernel.cpp")) as f:
    code = f.read()
for m in re.finditer(r"void\s+([A-Za-z0-9_]+)\s*\(([^;{]*)\)", code):
    print("SIG:", m.group(1), "(", " ".join(m.group(2).split()), ")")
