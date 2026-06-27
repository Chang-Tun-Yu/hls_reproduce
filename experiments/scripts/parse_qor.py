#!/usr/bin/env python3
# Parse a Vitis HLS csynth .rpt into: latency_cycles,II,LUT,FF,DSP,BRAM,URAM
# Prints NA for any field not found. stdlib only.
import re, sys

NA = "NA,NA,NA,NA,NA,NA,NA"

def main():
    if len(sys.argv) != 2:
        print(NA); return
    try:
        text = open(sys.argv[1]).read()
    except OSError:
        print(NA); return
    latency = ii = "NA"
    m = re.search(r"\|\s*(\d+)\|\s*(\d+)\|\s*[\d.]+ \w+\|\s*[\d.]+ \w+\|\s*(\d+)\|\s*(\d+)\|", text)
    if m:
        latency, ii = m.group(2), m.group(4)  # max latency, max interval
    bram = dsp = ff = lut = uram = "NA"
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("|Total"):
            cols = [c.strip() for c in s.strip("|").split("|")]
            # cols = ['Total', BRAM_18K, DSP, FF, LUT, URAM]
            if len(cols) >= 6:
                bram, dsp, ff, lut, uram = cols[1], cols[2], cols[3], cols[4], cols[5]
            elif len(cols) >= 5:
                bram, dsp, ff, lut = cols[1], cols[2], cols[3], cols[4]
            break
    print(f"{latency},{ii},{lut},{ff},{dsp},{bram},{uram}")

if __name__ == "__main__":
    main()
