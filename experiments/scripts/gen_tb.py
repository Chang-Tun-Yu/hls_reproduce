#!/usr/bin/env python3
"""Generate a Vitis-HLS C++ testbench for a scalehls/hida-emitted top.
Usage: python gen_tb.py <kernel> <emitted_cpp> <datadir> <out_tb>

Parses the top function signature from <emitted_cpp> (the LAST void function
defined, which scalehls/hida emit as the top), matches each parameter to golden
data in <datadir> by shape (inputs+weights, in positional order), treats the
LAST parameter as the output, and writes <out_tb> that calls the top and prints
CSIM_PASS / CSIM_FAIL. Does NOT #include the kernel .cpp (hls.tcl compiles it
separately); emits a forward declaration instead.

Convention relied upon: scalehls/hida place the function's input args first and
the returned tensor last, so the last positional parameter is the output and the
leading parameters correspond to the torch forward() inputs (then registered
parameters, if any, appear as args). Non-input, non-output params are scratch
buffers; `static` arrays are zero-initialized, which matches their use.
"""
import sys, re, json, pathlib

def parse_tops(cpp_text):
    """Return list of (name, [params]) for every 'void name(...)' definition."""
    tops = []
    for m in re.finditer(r"void\s+(\w+)\s*\(([^)]*)\)\s*\{", cpp_text, re.S):
        name, arglist = m.group(1), m.group(2)
        params = []
        for raw in arglist.split(","):
            raw = raw.strip()
            if not raw:
                continue
            dims = [int(d) for d in re.findall(r"\[(\d+)\]", raw)]
            am = re.match(r"([A-Za-z_][\w:<> ]*?)\s+(\w+)\s*(\[.*)?$", raw)
            ctype = am.group(1).strip() if am else "float"
            pname = am.group(2) if am else raw
            params.append({"ctype": ctype, "name": pname, "dims": dims})
        tops.append((name, params))
    return tops

def main():
    kernel, cpp, datadir, out_tb = sys.argv[1:5]
    # Optional: argv[5] = explicit top function name (else use the last void func).
    # Optional: argv[6] = "globals" if weights are baked as globals (allo) rather
    #           than passed as function args (scalehls/hida), so no weight ports.
    top_name = sys.argv[5] if len(sys.argv) > 5 else None
    weights_as_globals = len(sys.argv) > 6 and sys.argv[6] == "globals"
    datadir = pathlib.Path(datadir)
    meta = json.loads((datadir / "meta.json").read_text())
    tops = parse_tops(pathlib.Path(cpp).read_text())
    if not tops:
        raise SystemExit("gen_tb: no top function found")
    if top_name:
        cand = [t for t in tops if t[0] == top_name]
        top, params = (cand[-1] if cand else tops[-1])
    else:
        top, params = tops[-1]
    inputs = meta["inputs"]; weights = [] if weights_as_globals else meta["weights"]
    n_in, n_w = len(inputs), len(weights)
    if len(params) < n_in + n_w + 1:
        raise SystemExit(f"gen_tb: top has {len(params)} params, expected >= "
                         f"{n_in + n_w + 1} (n_in={n_in}, n_w={n_w}, +output)")
    # Positional convention (verified against scalehls/hida torch path):
    #   [ inputs (n_in) ][ output + accumulator aliases ][ externalized weights (n_w) ]
    # - first n_in params  -> forward() inputs, in order
    # - last  n_w params   -> registered weights, in order (transposed: emitted shape
    #                         is the reverse of the PyTorch weight shape)
    # - middle params      -> the output and its read/write accumulator splits; they
    #                         all alias ONE output buffer (the first middle param).
    in_params  = params[:n_in]
    w_params   = params[len(params) - n_w:] if n_w else []
    mid_params = params[n_in:len(params) - n_w]
    if not mid_params:
        raise SystemExit("gen_tb: no output/accumulator param found")
    out_name = mid_params[0]["name"]  # canonical output buffer; others alias it

    def reads(param, dat, shape):
        """Emit C reading <dat> (row-major, PyTorch shape) into param. If the
        param dims are the reverse of the data shape, read transposed."""
        pdims = tuple(param["dims"]); sh = tuple(shape)
        lines = [f'  fin.open("{datadir}/{dat}");']
        if pdims == sh or len(sh) <= 1:
            n = " * ".join(str(d) for d in pdims) or "1"
            lines.append(f'  for (int i = 0; i < {n}; ++i) fin >> ((float*){param["name"]})[i];')
        elif pdims == sh[::-1] and len(sh) == 2:
            a, b = sh  # data is [a][b] row-major; param is [b][a]
            lines.append(f'  for (int i = 0; i < {a}; ++i) for (int j = 0; j < {b}; ++j) '
                         f'fin >> {param["name"]}[j][i];')
        else:
            raise SystemExit(f"gen_tb: shape mismatch param {param['name']}{pdims} vs data{sh}")
        lines.append('  fin.close();')
        return lines

    L = []
    L.append('#include <cmath>')
    L.append('#include <cstdio>')
    L.append('#include <fstream>')
    L.append('')
    proto = ", ".join(p["ctype"] + " " + p["name"] + "".join(f"[{d}]" for d in p["dims"])
                      for p in params)
    L.append(f'void {top}({proto});')
    L.append('')
    L.append('int main() {')
    # declare inputs, weights, and the single output buffer (mid_params[0]);
    # other middle params alias the output buffer.
    for p in in_params + w_params + [mid_params[0]]:
        L.append(f'  static {p["ctype"]} {p["name"]}' + "".join(f"[{d}]" for d in p["dims"]) + ";")
    L.append('  std::ifstream fin;')
    for p, d in zip(in_params, inputs):
        L += reads(p, d["file"], d["shape"])
    for p, d in zip(w_params, weights):
        L += reads(p, d["file"], d["shape"])
    callnames = ([p["name"] for p in in_params]
                 + [out_name for _ in mid_params]
                 + [p["name"] for p in w_params])
    L.append(f'  {top}(' + ", ".join(callnames) + ");")
    outp = {"name": out_name, "dims": mid_params[0]["dims"]}
    n = " * ".join(str(d) for d in outp["dims"]) or "1"
    L.append(f'  static float gold[{n}];')
    L.append(f'  fin.open("{datadir}/golden.dat");')
    L.append(f'  for (int i = 0; i < {n}; ++i) fin >> gold[i];')
    L.append('  fin.close();')
    L.append(f'  double atol = {meta["tol"]["atol"]}, rtol = {meta["tol"]["rtol"]};')
    L.append('  int bad = 0;')
    L.append(f'  for (int i = 0; i < {n}; ++i) {{')
    L.append(f'    double a = ((float*){outp["name"]})[i], g = gold[i];')
    L.append('    if (std::fabs(a - g) > atol + rtol * std::fabs(g)) bad++;')
    L.append('  }')
    L.append('  if (bad == 0) { printf("CSIM_PASS\\n"); return 0; }')
    L.append('  printf("CSIM_FAIL %d mismatches\\n", bad); return 1;')
    L.append('}')
    pathlib.Path(out_tb).write_text("\n".join(L) + "\n")
    print(f"[gen_tb] {kernel}: top={top}, {len(params)} params "
          f"(n_in={n_in}, mid={len(mid_params)}, n_w={n_w}) -> {out_tb}")

if __name__ == "__main__":
    main()
