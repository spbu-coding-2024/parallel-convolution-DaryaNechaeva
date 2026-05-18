#!/usr/bin/env python3

import sys
import os
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker
import seaborn as sns

CONV_CSV     = sys.argv[1] if len(sys.argv) > 1 else "results/bench.csv"
PIPELINE_CSV = sys.argv[2] if len(sys.argv) > 2 else "results/bench_pipeline.csv"
OUT_DIR      = "results"
CONV_TICKS = [1, 2, 4, 8]

sns.set_theme(style="whitegrid")
plt.rcParams["figure.dpi"] = 150

os.makedirs(OUT_DIR, exist_ok=True)


def save(fig, name):
    path = os.path.join(OUT_DIR, name)
    fig.savefig(path, bbox_inches="tight")
    print(f"Saved: {path}")
    plt.close(fig)


def plot_conv(csv_path):
    if not os.path.exists(csv_path):
        print(f"[conv] {csv_path} not found, skipping", file=sys.stderr)
        return

    df = pd.read_csv(csv_path)
    print(f"[conv] Loaded {len(df)} rows from {csv_path}")

    parallel = df[df["strategy"] != "sequential"]

    fig, ax = plt.subplots(figsize=(9, 5))
    for strat, grp in parallel.groupby("strategy"):
        grp = grp.sort_values("threads")
        ax.plot(grp["threads"], grp["speedup"], marker="o", linewidth=2, label=strat)
    ax.axhline(1.0, color="gray", linestyle="--", alpha=0.5, label="baseline")
    ax.set_xlabel("Threads")
    ax.set_ylabel("Speedup  (baseline = sequential 1-thread)")
    ax.set_title("Parallel Speedup per Strategy")
    ax.xaxis.set_major_locator(ticker.FixedLocator(CONV_TICKS))
    ax.legend()
    save(fig, "conv_speedup.png")

    fig, ax = plt.subplots(figsize=(9, 5))
    for strat, grp in df.groupby("strategy"):
        grp = grp.sort_values("threads")
        ax.plot(grp["threads"], grp["mean_ms"], marker="s", linewidth=2, label=strat)
    ax.set_xlabel("Threads")
    ax.set_ylabel("Mean time (ms)")
    ax.set_title("Execution Time per Strategy")
    ax.xaxis.set_major_locator(ticker.FixedLocator(CONV_TICKS))
    ax.legend()
    save(fig, "conv_time.png")

    print("\n[conv] Summary (mean_ms):")
    pivot = df.pivot_table(index="strategy", columns="threads",
                           values="mean_ms", aggfunc="mean")
    print(pivot.round(2).to_string())


def plot_pipeline(csv_path):
    if not os.path.exists(csv_path):
        print(f"[pipeline] {csv_path} not found, skipping", file=sys.stderr)
        return

    df = pd.read_csv(csv_path)
    print(f"\n[pipeline] Loaded {len(df)} rows from {csv_path}")

    if df.empty:
        print("[pipeline] CSV is empty, skipping", file=sys.stderr)
        return

    n_images_vals = sorted(df["n_images"].unique())

    for n_images in n_images_vals:
        sub = df[df["n_images"] == n_images].copy()

        baseline_rows = sub.loc[sub["mode"] == "sequential", "mean_ms"]
        baseline_ms   = float(baseline_rows.values[0]) if not baseline_rows.empty else None

        pipeline_df = sub[sub["mode"] == "pipeline"].copy()
        if pipeline_df.empty:
            continue

        worker_ticks = sorted(pipeline_df["n_workers"].unique().tolist())

        fig, ax = plt.subplots(figsize=(9, 5))
        for strat, grp in pipeline_df.groupby("conv_strategy"):
            grp = grp.sort_values("n_workers")
            ax.plot(grp["n_workers"], grp["speedup"], marker="o", linewidth=2, label=strat)
        ax.axhline(1.0, color="gray", linestyle="--", alpha=0.5, label="sequential baseline")
        ax.set_xlabel("Workers")
        ax.set_ylabel("Speedup  (vs sequential one-by-one)")
        ax.set_title(f"Pipeline Speedup  ({n_images} images)")
        ax.xaxis.set_major_locator(ticker.FixedLocator(worker_ticks))
        ax.legend()
        save(fig, f"pipeline_speedup_{n_images}img.png")

        fig, ax = plt.subplots(figsize=(9, 5))
        if baseline_ms is not None:
            ax.axhline(baseline_ms, color="gray", linestyle="--",
                       linewidth=1.5, label="sequential")
        for strat, grp in pipeline_df.groupby("conv_strategy"):
            grp = grp.sort_values("n_workers")
            ax.plot(grp["n_workers"], grp["mean_ms"], marker="s", linewidth=2, label=strat)
        ax.set_xlabel("Workers")
        ax.set_ylabel("Mean time (ms)")
        ax.set_title(f"Pipeline Time  ({n_images} images)")
        ax.xaxis.set_major_locator(ticker.FixedLocator(worker_ticks))
        ax.legend()
        save(fig, f"pipeline_time_{n_images}img.png")

    pipeline_all = df[df["mode"] == "pipeline"].copy()
    seq_all      = df[df["mode"] == "sequential"].copy()

    if not pipeline_all.empty and len(n_images_vals) > 1:
        fig, ax = plt.subplots(figsize=(9, 5))
        if not seq_all.empty:
            seq_pts = seq_all.groupby("n_images")["mean_ms"].mean().reset_index()
            ax.plot(seq_pts["n_images"], seq_pts["mean_ms"], marker="D",
                    linestyle="--", color="gray", linewidth=1.5, label="sequential")
        for nw, grp in pipeline_all.groupby("n_workers"):
            pts = grp.groupby("n_images")["mean_ms"].mean().reset_index()
            ax.plot(pts["n_images"], pts["mean_ms"], marker="o", linewidth=2,
                    label=f"{nw} workers")
        ax.set_xlabel("Number of images in batch")
        ax.set_ylabel("Mean time (ms)")
        ax.set_title("Pipeline Time vs Batch Size")
        ax.legend()
        save(fig, "pipeline_batch_size.png")

    print("\n[pipeline] Summary (mean_ms, averaged over conv_strategy):")
    summary = df[df["mode"] == "pipeline"].pivot_table(
        index="n_workers", columns="n_images", values="mean_ms", aggfunc="mean")
    print(summary.round(1).to_string())


if __name__ == "__main__":
    plot_conv(CONV_CSV)
    plot_pipeline(PIPELINE_CSV)
