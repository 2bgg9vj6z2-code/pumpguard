#!/usr/bin/env python3
"""Host tool: summarise jitter_probe CSVs (QNX vs Linux) -> text table + optional PNG histogram.
usage: jitter_report.py label=file.csv [label=file.csv ...] [--png out.png]"""
import csv, sys, statistics as st

def load(p):
    with open(p) as f:
        r = csv.DictReader(f)
        return sorted(int(row["latency_ns"]) for row in r)

def pct(v, q):
    return v[min(len(v) - 1, int(len(v) * q / 100))]

def main(argv):
    png = None
    if "--png" in argv:
        i = argv.index("--png"); png = argv[i + 1]; del argv[i:i + 2]
    runs = {}
    for a in argv:
        label, path = a.split("=", 1)
        runs[label] = load(path)
    print(f"{'run':<16}{'n':>7}{'mean us':>10}{'p50':>9}{'p99':>9}{'p99.9':>9}{'max us':>10}")
    for k, v in runs.items():
        print(f"{k:<16}{len(v):>7}{st.mean(v)/1e3:>10.1f}{pct(v,50)/1e3:>9.1f}{pct(v,99)/1e3:>9.1f}{pct(v,99.9)/1e3:>9.1f}{v[-1]/1e3:>10.1f}")
    if png:
        import matplotlib; matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        for k, v in runs.items():
            plt.hist([x / 1e3 for x in v], bins=100, histtype="step", label=k, log=True)
        plt.xlabel("wake-up latency (us)"); plt.ylabel("count (log)"); plt.legend(); plt.savefig(png, dpi=120)

if __name__ == "__main__":
    main(sys.argv[1:])
