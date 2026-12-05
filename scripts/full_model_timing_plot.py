#!/usr/bin/env python3
"""Draw the full-case timing chart from the website's measured medians."""

import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
from matplotlib import pyplot as plt

ROOT = Path(__file__).resolve().parents[1]


def main():
    with (ROOT / "site/data/full-model-timing.tsv").open(encoding="utf-8") as source:
        rows = list(csv.DictReader(source, delimiter="\t"))

    labels = [row["build"] for row in rows]
    medians = [float(row["median_s"]) for row in rows]
    with plt.rc_context({
        "font.family": "DejaVu Sans",
        "font.size": 11,
        "text.color": "#E7F2EF",
        "axes.labelcolor": "#E7F2EF",
        "axes.edgecolor": "#1C2B38",
        "xtick.color": "#8FA3AD",
        "ytick.color": "#E7F2EF",
        "figure.facecolor": "#05090E",
        "axes.facecolor": "#05090E",
    }):
        figure, axes = plt.subplots(figsize=(8.8, 4.3), dpi=160)
        figure.subplots_adjust(left=0.33, right=0.96, top=0.75, bottom=0.24)
        figure.text(0.05, 0.88, "WAVEWATCH III 7.14  |  Full case", fontsize=18, weight="bold")
        figure.text(0.05, 0.81, "Intel Core i9-14900  ·  NVIDIA RTX 4090", color="#8FA3AD")

        bars = axes.barh(labels, medians, height=0.52,
                         color=["#FFB547" if name.startswith("ww3-gpu") else "#8FA3AD"
                                for name in labels])
        axes.bar_label(bars, labels=[f"{value:.2f} s" for value in medians], padding=6)
        axes.invert_yaxis()
        axes.set_xlim(0, max(medians) * 1.24)
        axes.set_xlabel("Median ww3_shel time (s), three runs per build")
        axes.tick_params(axis="y", length=0, pad=10)
        axes.spines[["left", "right", "top"]].set_visible(False)

        figure.text(0.05, 0.06, "Shorter is faster  ·  Regtest pending ⚠", color="#8FA3AD")
        figure.savefig(ROOT / "docs/media/full-model-timing.png")
        plt.close(figure)


if __name__ == "__main__":
    main()
