#!/usr/bin/env python3
"""Make a scalehls/hida-emitted top cosim-safe by merging a split accumulator port.

ScaleHLS lowers an in-place output accumulator (e.g. gemm/matmul C) into TWO top
ports -- a read port and a write port -- that must alias one memory. A C testbench
can alias them (csim passes), but Vitis cosim copies each top port independently,
so the aliasing is lost and cosim fails. This rewrite removes the read port from
the top signature and feeds the single write/output port in its place, so the top
has ONE in-out accumulator port (internal aliasing in the node call is not captured
by cosim).

Applies ONLY when there are exactly 2 "middle" params (positions n_in .. len-n_w),
which is the single-accumulator case (gemm, matmul). Kernels with 0/1 middle param
(vec_add, attention) or >2 (gated_mlp's multi-accumulator) are left unchanged.

Usage: python merge_accum_port.py <kernel_cpp> <datadir_with_meta.json>
Prints MERGED <read>-><out> on success, or NOCHANGE.
"""
import sys, re, json, pathlib

def parse_top(text):
    # The emitted top is the LAST void function in the file.
    matches = list(re.finditer(r"void\s+(\w+)\s*\(([^)]*)\)\s*\{", text, re.S))
    if not matches:
        return None
    m = matches[-1]
    params = []
    for raw in m.group(2).split(","):
        raw = raw.strip()
        if not raw:
            continue
        name = re.match(r"[A-Za-z_][\w:<> ]*?\s+(\w+)\s*(\[.*)?$", raw)
        params.append(name.group(1) if name else raw)
    return m.group(1), params

def main():
    cpp, datadir = sys.argv[1], pathlib.Path(sys.argv[2])
    meta = json.loads((datadir / "meta.json").read_text())
    n_in = len(meta["inputs"]); n_w = len(meta["weights"])
    text = pathlib.Path(cpp).read_text()
    top = parse_top(text)
    if not top:
        print("NOCHANGE (no top)"); return 0
    name, params = top
    mid = params[n_in:len(params) - n_w]
    if len(mid) != 2:
        print(f"NOCHANGE (mid={len(mid)})"); return 0
    read_acc, out = mid[0], mid[1]
    # 1. drop the read_acc parameter declaration line from the signature
    text = re.sub(rf"^\s*[\w:<> ]+\s+{re.escape(read_acc)}\s*(?:\[[0-9]+\])*\s*,\s*\n",
                  "", text, count=1, flags=re.M)
    # 2. drop pragma lines that reference the read_acc port
    text = re.sub(rf"^\s*#pragma HLS .*\b{re.escape(read_acc)}\b.*\n", "", text, flags=re.M)
    # 3. replace remaining whole-word uses of read_acc (the inner node call) with out
    text = re.sub(rf"\b{re.escape(read_acc)}\b", out, text)
    pathlib.Path(cpp).write_text(text)
    print(f"MERGED {read_acc}->{out}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
