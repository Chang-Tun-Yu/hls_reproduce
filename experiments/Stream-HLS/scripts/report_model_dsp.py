"""Build summary_model_dsp.csv: summary.csv + an analytical-model DSP column.

The analytical DSP estimate is emitted by the streamhls kernel pipeline as a
'Total DSPs: <n>' line, captured per kernel in <kernel>/reports/generate.log.
This inserts that value as 'DSP_analytical' right after the synthesized 'DSP'.
"""
import csv
import pathlib
import re

EXP = pathlib.Path(__file__).resolve().parents[1]


def analytical_dsp(kernel):
    log = EXP / kernel / "reports" / "generate.log"
    if not log.is_file():
        return ""
    for line in log.read_text(errors="ignore").splitlines():
        if "Total DSPs:" in line:
            m = re.search(r"Total DSPs:\s*(\d+)", line)
            if m:
                return m.group(1)
    return ""


def main():
    src = EXP / "summary.csv"
    with src.open() as fh:
        rows = list(csv.reader(fh))
    header, data = rows[0], rows[1:]
    dsp_i = header.index("DSP")
    kern_i = header.index("kernel")

    out_header = header[: dsp_i + 1] + ["DSP_analytical"] + header[dsp_i + 1 :]
    out_rows = [out_header]
    for r in data:
        kernel = r[kern_i] if len(r) > kern_i else ""
        adsp = analytical_dsp(kernel)
        out_rows.append(r[: dsp_i + 1] + [adsp] + r[dsp_i + 1 :])

    out = EXP / "summary_model_dsp.csv"
    with out.open("w", newline="") as fh:
        csv.writer(fh).writerows(out_rows)
    print(f"[report] wrote {out} ({len(out_rows) - 1} kernel rows)")


if __name__ == "__main__":
    main()
