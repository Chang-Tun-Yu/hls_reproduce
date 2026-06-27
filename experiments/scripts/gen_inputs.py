#!/usr/bin/env python3
"""Dump golden inputs, weights, and expected output for a kernel.
Usage: python gen_inputs.py <kernel> <outdir>

Reconstructs the module + inputs under the kernel's documented RNG order
(seed 42 -> module construction -> inputs, matching bridge_check_io), runs
forward once, and dumps every input tensor, every weight, and the output as
whitespace-separated float32 .dat files (row-major) plus meta.json. Because
inputs, weights, and golden output all come from the SAME forward pass, they
are mutually consistent. The adapter must construct its module under the same
seed (42) so torch-mlir-baked constant weights match this golden.
"""
import sys, json, pathlib, importlib.util, torch

EXP = pathlib.Path(__file__).resolve().parents[1]

def _load(kernel):
    p = EXP / "kernels" / kernel / "src" / f"{kernel}.py"
    spec = importlib.util.spec_from_file_location(kernel, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    return m

def _dump(path, t):
    flat = t.detach().contiguous().view(-1).float().tolist()
    path.write_text(" ".join(repr(x) for x in flat))

def main():
    kernel, outdir = sys.argv[1], pathlib.Path(sys.argv[2])
    outdir.mkdir(parents=True, exist_ok=True)
    m = _load(kernel)
    cls = getattr(m, kernel)
    cfg = m.CONFIG.get("config", {})
    input_shapes = [tuple(t.shape) for t in m.CONFIG["input"]]
    torch.manual_seed(42)
    module = cls(**cfg) if cfg else cls()
    module.eval()
    inputs = [torch.randn(*s) for s in input_shapes]
    with torch.no_grad():
        out = module(*inputs)
    meta = {"out_shape": list(out.shape), "tol": {"atol": 1e-2, "rtol": 1e-2},
            "inputs": [], "weights": []}
    for i, t in enumerate(inputs):
        fn = f"input_{i}.dat"; _dump(outdir / fn, t)
        meta["inputs"].append({"name": f"in{i}", "file": fn, "shape": list(t.shape)})
    for pname, p in module.named_parameters():
        fn = f"weight_{pname.replace('.', '_')}.dat"; _dump(outdir / fn, p)
        meta["weights"].append({"name": pname, "file": fn, "shape": list(p.shape)})
    _dump(outdir / "golden.dat", out)
    (outdir / "meta.json").write_text(json.dumps(meta, indent=2))
    print(f"[gen_inputs] {kernel}: {len(meta['inputs'])} inputs, "
          f"{len(meta['weights'])} weights, out{meta['out_shape']}")

if __name__ == "__main__":
    main()
