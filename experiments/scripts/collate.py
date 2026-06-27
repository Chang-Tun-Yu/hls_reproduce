#!/usr/bin/env python3
"""Gather experiments/reports/<fw>/<kernel>/row.csv into experiments/summary.csv."""
import pathlib

EXP = pathlib.Path(__file__).resolve().parents[1]
HEADER = ("status,framework,kernel,part,clock_ns,csim,cosim,"
          "latency_cycles,II,LUT,FF,DSP,BRAM,URAM")
FRAMEWORKS = ["streamhls", "scalehls", "hida", "allo"]

def main():
    manifest = (EXP / "scripts" / "manifest.tsv").read_text().split()
    rows = []
    for fw in FRAMEWORKS:
        for k in manifest:
            f = EXP / "reports" / fw / k / "row.csv"
            if f.is_file():
                rows.append(f.read_text().strip())
    out = EXP / "summary.csv"
    out.write_text(HEADER + "\n" + "\n".join(rows) + ("\n" if rows else ""))
    print(f"[collate] wrote {out} ({len(rows)} rows)")

if __name__ == "__main__":
    main()
