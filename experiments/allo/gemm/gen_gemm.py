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


# The FPGA part used for synthesis. allo's PART_NUMBER has no xcvu47p, and its default
# device "u280" maps to xcu280-fsvh2892-2L-e which is NOT installed in this Vitis 2025.2
# (only xcu200/xcvc1902/xcvu9p/xcvu19p/xcvu37p/xcvu47p are). csim ignores the part, but
# csynth fails on an uninstalled one. So we generate with an allo-supported device and then
# rewrite run.tcl to the installed part used across all repos (matches scalehls/HIDA/Stream-HLS).
PART = "xcvu47p-fsvh2892-2-e"

s = allo.customize(gemm)
prj = os.path.join(os.path.dirname(os.path.abspath(__file__)), "prj")
# frequency=250 -> create_clock -period 4.00 ns (matches Stream-HLS). wrap_io=False keeps
# multi-dim array args (clean csim signature for a single top function).
configs = {"device": "u280", "frequency": 250, "mode": "csim"}
mod = s.build(target="vhls", mode="csim", project=prj, configs=configs, wrap_io=False)

# Rewrite the generated run.tcl to use an INSTALLED part (+ name the clock, for parity).
tcl_path = os.path.join(prj, "run.tcl")
with open(tcl_path) as f:
    tcl = f.read()
tcl = re.sub(r"set_part \{[^}]*\}", f"set_part {{{PART}}}", tcl)
tcl = re.sub(r"create_clock -period ([0-9.]+)(?! -name)",
             r"create_clock -period \1 -name ap_clk", tcl)
with open(tcl_path, "w") as f:
    f.write(tcl)

print("PROJECT:", prj)
print("TOP:", s.top_func_name)
print("PART:", PART)
with open(os.path.join(prj, "kernel.cpp")) as f:
    code = f.read()
for m in re.finditer(r"void\s+([A-Za-z0-9_]+)\s*\(([^;{]*)\)", code):
    print("SIG:", m.group(1), "(", " ".join(m.group(2).split()), ")")
