#!/usr/bin/env python3
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import sys
import os

CSV_PATH = "results/bench.csv"
SPEEDUP_PNG = "speedup_plot.png"
TIME_PNG = "time_plot.png"
THREAD_TICKS = [1, 2, 4, 8]

sns.set_theme(style="whitegrid")
plt.rcParams["figure.dpi"] = 150

def main():
    if not os.path.exists(CSV_PATH):
        print(f"Error: {CSV_PATH} not found", file=sys.stderr)
        sys.exit(1)
    
    df = pd.read_csv(CSV_PATH)
    print(f"Loaded {len(df)} rows from {CSV_PATH}")

    plt.figure(figsize=(9, 5))
    for strat in ["per_pixel", "by_rows", "by_cols", "tiles"]:
        subset = df[df["strategy"] == strat].sort_values("threads")
        if not subset.empty:
            plt.plot(subset["threads"], subset["speedup"], 
                    marker="o", label=strat, linewidth=2)
    
    plt.axhline(y=1.0, color="gray", linestyle="--", alpha=0.5, label="Baseline")
    plt.xlabel("Number of threads")
    plt.ylabel("Speedup")
    plt.title("Parallel Scalability")
    plt.xticks(THREAD_TICKS, [str(t) for t in THREAD_TICKS])
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(SPEEDUP_PNG)
    print(f"Saved: {SPEEDUP_PNG}")
    plt.close()
    
    plt.figure(figsize=(9, 5))
    for strat in ["sequential", "per_pixel", "by_rows", "by_cols", "tiles"]:
        subset = df[df["strategy"] == strat].sort_values("threads")
        if not subset.empty:
            plt.plot(subset["threads"], subset["mean_ms"], 
                    marker="s", label=strat, linewidth=2)
    
    plt.xlabel("Number of threads")
    plt.ylabel("Time (ms)")
    plt.title("Execution Time")
    plt.xticks(THREAD_TICKS, [str(t) for t in THREAD_TICKS])
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(TIME_PNG)
    print(f"Saved: {TIME_PNG}")
    plt.close()
    print("\nSummary (mean_ms from CSV):")
    pivot = df.pivot(index="strategy", columns="threads", values="mean_ms")
    print(pivot.round(1).to_markdown())

if __name__ == "__main__":
    main()
