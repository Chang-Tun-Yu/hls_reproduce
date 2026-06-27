#!/usr/bin/env python3
"""Emit LINALG_ON_TENSORS MLIR from a canonical kernel pymodel via torch-mlir.
Usage: python emit_mlir.py <kernel> <out_mlir>

Constructs the module under seed 42 (same as gen_inputs.py) so any constant
weights baked by torch-mlir match the golden data. Prints MLIR_OK on success;
on any failure prints IMPORT_FAIL with the exception (so the adapter records
import-fail). Used by the scalehls and hida adapters.
"""
import sys, importlib.util, pathlib, torch, torch_mlir

EXP = pathlib.Path(__file__).resolve().parents[1]

def main():
    kernel, outp = sys.argv[1], sys.argv[2]
    p = EXP / "kernels" / kernel / "src" / f"{kernel}.py"
    spec = importlib.util.spec_from_file_location(kernel, p)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    cls = getattr(m, kernel)
    cfg = m.CONFIG.get("config", {})
    input_shapes = [tuple(t.shape) for t in m.CONFIG["input"]]
    try:
        torch.manual_seed(42)
        mod = (cls(**cfg) if cfg else cls()).eval()
        example = [torch.randn(*s) for s in input_shapes]
        mlir = torch_mlir.compile(
            mod, example, output_type=torch_mlir.OutputType.LINALG_ON_TENSORS)
        open(outp, "w").write(str(mlir))
    except Exception as e:
        print(f"IMPORT_FAIL {type(e).__name__}: {e}")
        return 1
    print("MLIR_OK")
    return 0

if __name__ == "__main__":
    sys.exit(main())
