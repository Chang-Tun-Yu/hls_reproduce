#!/usr/bin/env python3
"""Drive allo.frontend.from_pytorch on a canonical kernel pymodel (vhls flow).
Usage: python allo_gen.py <kernel> <project_dir> <mode>
  mode e.g. "csim|csyn|cosim" or "csim|csyn". Writes the allo HLS project
  (kernel.cpp + run.tcl, weights baked as globals). Prints PROJECT_OK top=<name>,
  or IMPORT_FAIL with the exception (so the adapter records import-fail).
Run from a NEUTRAL cwd so ./allo doesn't shadow the installed package.
Constructs the module under seed 42 (matching gen_inputs.py) so baked-in global
weights match the golden data.
"""
import sys, importlib.util, pathlib, torch

EXP = pathlib.Path("/home/ubuntu/research/hls_reproduce/experiments")

def main():
    kernel, prj, mode = sys.argv[1], sys.argv[2], sys.argv[3]
    p = EXP / "kernels" / kernel / "src" / f"{kernel}.py"
    spec = importlib.util.spec_from_file_location(kernel, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    cls = getattr(m, kernel)
    cfg = m.CONFIG.get("config", {})
    input_shapes = [tuple(t.shape) for t in m.CONFIG["input"]]
    try:
        import allo, allo.frontend
        torch.manual_seed(42)
        model = (cls(**cfg) if cfg else cls()).eval()
        example_inputs = [torch.randn(*s) for s in input_shapes]
        mod = allo.frontend.from_pytorch(
            model, example_inputs=example_inputs,
            target="vhls", mode=mode, project=prj)
    except Exception as e:
        print(f"IMPORT_FAIL {type(e).__name__}: {e}")
        return 1
    print(f"PROJECT_OK top={mod.top_func_name}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
