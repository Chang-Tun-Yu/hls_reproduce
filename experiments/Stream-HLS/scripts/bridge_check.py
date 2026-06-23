"""Bridge faithfulness check: bridged nn.Module output == original pytorch_reference.

Usage: python bridge_check.py <kernel>
Loads experiments/Stream-HLS/<kernel>/src/<kernel>.py (the module Stream-HLS uses)
and origin.py (the untouched original), runs both at DIMS, and asserts allclose.
Pure PyTorch — independent of the STeP evaluator and of torch-mlir.
"""
import sys
import pathlib
import importlib.util
import torch

EXP_ROOT = pathlib.Path(__file__).resolve().parents[1]


def _load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    if len(sys.argv) != 2:
        print("usage: python bridge_check.py <kernel>", file=sys.stderr)
        return 2
    kernel = sys.argv[1]
    ksrc = EXP_ROOT / kernel / "src"

    mod = _load(ksrc / f"{kernel}.py", kernel)
    dims = mod.DIMS
    out = mod.bridge_check_io(dims)

    # origin.py has no `import torch` (it relied on an injected scaffold); supply it.
    ns = {"torch": torch}
    exec((ksrc / "origin.py").read_text(), ns)
    ref = ns["pytorch_reference"](dims)

    ok = bool(torch.allclose(out, ref, atol=1e-6, rtol=1e-5))
    err = (out - ref).abs().max().item()
    print(f"[bridge_check] {kernel}: allclose={ok} max_abs_err={err:.3e} shape={tuple(out.shape)}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
