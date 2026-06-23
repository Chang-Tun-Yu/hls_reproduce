"""Aggregate per-kernel qor_row.csv files into experiments/Stream-HLS/summary.csv."""
import pathlib

EXP = pathlib.Path(__file__).resolve().parents[1]
HEADER = ["status", "design", "kernel", "top", "part", "target_ns", "estimated_ns",
          "fmax_mhz", "latency_cycles_max", "interval_max", "pipeline_type",
          "BRAM_18K", "DSP", "FF", "LUT", "URAM",
          "BRAM_pct", "DSP_pct", "FF_pct", "LUT_pct", "URAM_pct",
          "BRAM_slr_pct", "DSP_slr_pct", "FF_slr_pct", "LUT_slr_pct", "URAM_slr_pct"]


def main():
    order = []
    manifest = EXP / "scripts" / "manifest.tsv"
    if manifest.is_file():
        order = [ln.strip() for ln in manifest.read_text().splitlines() if ln.strip()]
    rows = []
    seen = set()
    for k in order + sorted(d.name for d in EXP.iterdir() if d.is_dir() and d.name != "scripts"):
        if k in seen:
            continue
        seen.add(k)
        f = EXP / k / "reports" / "qor_row.csv"
        if f.is_file():
            rows.append(f.read_text().strip())
    out = EXP / "summary.csv"
    with out.open("w") as fh:
        fh.write(",".join(HEADER) + "\n")
        for r in rows:
            fh.write(r + "\n")
    print(f"[collate] wrote {out} ({len(rows)} kernel rows)")


if __name__ == "__main__":
    main()
