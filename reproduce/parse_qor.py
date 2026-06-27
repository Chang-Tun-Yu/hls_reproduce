#!/usr/bin/env python3
# Parse a Vitis HLS csynth .rpt into a single CSV fragment:
#   latency_cycles,II,LUT,FF,DSP,BRAM
# Prints NA for any field not found. stdlib only.
import re, sys

def main():
    if len(sys.argv) != 2:
        print("NA,NA,NA,NA,NA,NA"); return
    try:
        text = open(sys.argv[1]).read()
    except OSError:
        print("NA,NA,NA,NA,NA,NA"); return
    latency = ii = "NA"
    # Latency summary row, e.g. (unit may be ns/us/ms/s):
    # |     1300|     1300|  5.200 us|  5.200 us|  1303|  1303|  loop ...|
    m = re.search(r"\|\s*(\d+)\|\s*(\d+)\|\s*[\d.]+ \w+\|\s*[\d.]+ \w+\|\s*(\d+)\|\s*(\d+)\|", text)
    if m:
        latency, ii = m.group(2), m.group(4)   # use max latency, max interval
    bram = dsp = ff = lut = "NA"
    # Utilization "Total" row: |Total | BRAM_18K | DSP | FF | LUT | URAM |
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("|Total"):
            cols = [c.strip() for c in s.strip("|").split("|")]
            # cols = ['Total', BRAM, DSP, FF, LUT, URAM]
            if len(cols) >= 5:
                bram, dsp, ff, lut = cols[1], cols[2], cols[3], cols[4]
            break
    print(f"{latency},{ii},{lut},{ff},{dsp},{bram}")

if __name__ == "__main__":
    main()
