#!/usr/bin/env python3
"""Draw dark runtime bar charts from the recorded measurements."""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
from matplotlib import pyplot as plt

ROOT = Path(__file__).resolve().parents[1]


def draw(labels, medians, *, title, subtitle, xlabel, footer, output,
         colors, annotations, credit=""):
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
        figure.subplots_adjust(left=0.33, right=0.96, top=0.70 if credit else 0.75, bottom=0.24)
        figure.text(0.05, 0.88, title, fontsize=18, weight="bold")
        figure.text(0.05, 0.81, subtitle, color="#8FA3AD")
        if credit:
            figure.text(0.05, 0.75, credit, fontsize=9.5, color="#8FA3AD")

        bars = axes.barh(labels, medians, height=0.52, color=colors)
        axes.bar_label(bars, labels=annotations, padding=6)
        axes.invert_yaxis()
        axes.set_xlim(0, max(medians) * (1.40 if credit else 1.24))
        axes.set_xlabel(xlabel)
        axes.tick_params(axis="y", length=0, pad=10)
        axes.spines[["left", "right", "top"]].set_visible(False)

        figure.text(0.05, 0.06, footer, color="#8FA3AD")
        figure.savefig(ROOT / "docs/media" / output)
        plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--quarter-degree", action="store_true")
    mode.add_argument("--heavy-quarter-degree", action="store_true")
    mode.add_argument("--heavy-quarter-degree-spot", action="store_true")
    args = parser.parse_args()
    hardware = "Intel Core i9-14900  ·  NVIDIA RTX 4090"
    if not (args.quarter_degree or args.heavy_quarter_degree or args.heavy_quarter_degree_spot):
        with (ROOT / "site/data/full-model-timing.tsv").open(encoding="utf-8") as source:
            rows = list(csv.DictReader(source, delimiter="\t"))
        labels = [row["build"] for row in rows]
        medians = [float(row["median_s"]) for row in rows]
        draw(labels, medians, title="WAVEWATCH III 7.14  |  12 h constant wind", subtitle=hardware,
             xlabel="Median process wall time (s), three runs per build",
             footer="Shorter is faster  ·  Regtest pending ⚠", output="full-model-timing.png",
             colors=["#44D4B0" if name.startswith("100% GPU") else
                     "#FFB547" if name.startswith(("ww3-gpu", "Kokkos Hybrid")) else "#8FA3AD" for name in labels],
             annotations=[f"{value:.2f} s" for value in medians])
        with (ROOT / "notebooks/profiling/gfs-timing.tsv").open(encoding="utf-8") as source:
            rows = [r for r in csv.DictReader(source, delimiter="\t") if r["hours"] == "12"]
        labels = [row["build"] for row in rows]
        medians = [float(row["median_s"]) for row in rows]
        draw(labels, medians, title="12 h forecast   |   South Atlantic GFS wind",
             subtitle=hardware + "  ·  120 × 80 grid at 0.25°  ·  15 Jan 2025",
             xlabel="Median solver wall time (s), three runs per build",
             footer="Diagnostic timings  ·  MetOcean output mismatch  ·  Regtest pending ⚠",
             credit="MetOcean 7b9081da (7.14.mos-92e2cf6 base)  ·  NOAA 03adda91  ·  WW3 cd057c92  ·  GPU 2dab5702",
             output="gfs-model-timing.png", colors=["#8FA3AD"] * 3 + ["#FFB547", "#44D4B0"],
             annotations=[f"{value:.2f} s" for value in medians])
        return

    dataset = ("ww3_quarter_degree_24h_20261206.tsv" if args.heavy_quarter_degree
               else "ww3_quarter_degree_6h_20261206.tsv")
    if args.heavy_quarter_degree_spot:
        dataset = "ww3_quarter_degree_24h_spot_20261206.tsv"
    with (ROOT / "docs/data" / dataset).open(encoding="utf-8") as source:
        rows = list(csv.DictReader((line for line in source if not line.startswith("#")), delimiter="\t"))
    medians = [float(row["median s"]) for row in rows]
    for portuguese in (False, True):
        labels = (
            ["Fortran NOAA", "Fortran MetOcean", "Kokkos OpenMP", "Kokkos Hybrid"]
            if portuguese else [row["build"] for row in rows]
        )
        labels = ["Kokkos Hybrid" if "CUDA" in label else label for label in labels]
        annotations = [
            f"{value:.3f} s · {value / medians[-1]:.2f}×" if i < len(medians) - 1 else f"{value:.3f} s"
            for i, value in enumerate(medians)
        ]
        if portuguese:
            annotations = [label.replace(".", ",") for label in annotations]
        title = "WAVEWATCH III  |  6 h em grade de 0,25°" if portuguese else "WAVEWATCH III  |  6 h at 0.25°"
        subtitle = hardware
        xlabel = ("Tempo mediano do ww3_shel (s), três execuções" if portuguese
                  else "Median ww3_shel time (s), three runs per build")
        output = "quarter-degree-runtime"
        if args.heavy_quarter_degree:
            title = "WAVEWATCH III  |  Ensemble de 24 h" if portuguese else "WAVEWATCH III  |  24-hour ensemble"
            grid = "241 × 41 a 0,25°  ·  5 membros" if portuguese else "241 × 41 at 0.25°  ·  5 members"
            subtitle = f"{grid}  ·  {hardware}"
            xlabel = ("Mediana do tempo total do ensemble (s), três execuções" if portuguese
                      else "Median total ensemble time (s), three runs")
            output = "quarter-degree-24h-runtime"
            labels[:2] = (["Fortran NOAA · OpenMP", "Fortran MetOcean · MPI"] if portuguese
                          else ["NOAA Fortran · OpenMP", "MetOcean Fortran · MPI"])
        colors = ["#8FA3AD", "#8FA3AD", "#2DB9FF", "#FFB547"]
        if args.heavy_quarter_degree_spot:
            title = ("WAVEWATCH III  |  24 h, primeiro membro" if portuguese
                     else "WAVEWATCH III  |  24 h, first member")
            grid = "241 × 41 a 0,25°  ·  8 m/s" if portuguese else "241 × 41 at 0.25°  ·  8 m/s"
            subtitle = f"{grid}  ·  {hardware}"
            labels = (["Fortran NOAA · OpenMP", "Kokkos Hybrid"] if portuguese
                      else ["NOAA Fortran · OpenMP", "Kokkos Hybrid"])
            colors = ["#8FA3AD", "#FFB547"]
            output = "quarter-degree-24h-first-member-runtime"
        draw(
            labels, medians, title=title, subtitle=subtitle, xlabel=xlabel,
            footer="Base: Kokkos Hybrid  ·  Regtest pendente ⚠" if portuguese
                   else "Ratios relative to Kokkos Hybrid  ·  Regtest pending ⚠",
            output=f"{output}{'-pt' if portuguese else ''}.png",
            colors=colors,
            annotations=annotations,
            credit="Matheus Hoffmann  ·  Orientação: Pedro Veras Guimarães, PhD" if portuguese
                   else "Matheus Hoffmann  ·  Advised by Pedro Veras Guimarães, PhD",
        )


if __name__ == "__main__":
    main()
