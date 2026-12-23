"""Report three equal-output global trials per runtime, never extrapolate a speedup."""
from __future__ import annotations

import csv
from pathlib import Path
from statistics import median

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
OUTPUT = HERE.parents[1] / "docs/media"
CPU = "MetOcean 7.14 OpenMP"
GPU = "Kokkos Hybrid"
MINT, BLUE, INK, TEXT = "#49dbbb", "#7cafd9", "#08121e", "#c8d9ea"


def plot() -> None:
    with (HERE / "global-heavy.tsv").open() as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    for field in ("wind_sha256", "grid_sha256", "namelist_sha256"):
        hashes = {row[field] for row in rows}
        if len(hashes) != 1 or len(hashes.pop()) != 64:
            raise ValueError(f"Unmatched {field}")
    times = {name: [float(row["wall_s"]) - float(row["cooling_s"]) for row in rows if row["runtime"] == name]
             for name in (CPU, GPU)}
    for name, values in times.items():
        trials = [int(r["trial"]) for r in rows if r["runtime"] == name]
        if sorted(trials) != list(range(1, len(values) + 1)) or len(values) > 3:
            raise ValueError(f"Unexpected trial IDs for {name}")
        if not all(0 < t < float("inf") for t in values):
            raise ValueError(f"Invalid timing for {name}")
    if any(r["threads"] != "32" for r in rows if r["runtime"] == CPU):
        raise ValueError("The CPU reference requires 32 threads")
    if len(times[GPU]) != 3:
        raise ValueError("Missing Hybrid repeats")
    complete = len(times[CPU]) == 3
    fig = plt.figure(figsize=(12, 5.4), facecolor=INK)
    def label(x: float, y: float, text: str, size: int = 11, color: str = TEXT,
              bold: bool = False) -> None:
        fig.text(x, y, text, fontsize=size, color=color, weight="bold" if bold else "normal")
    label(.045, .886, "Global 0.25°   /   one simulated hour", 21, "white", True)
    label(.045, .798, "562,519 sea points   ·   50 frequencies × 36 directions   ·   GFS winds   ·   native wave height")
    for x, name in zip([.045, .415, .55, .685, .82], ["Solver", "Trial 1", "Trial 2", "Trial 3", "Compute median"]):
        label(x, .683, name)
    for name, hw, y, color in [(CPU, "i9-14900   ·   32 threads", .565, BLUE),
                                (GPU, "RTX 4090   ·   256 threads per team", .375, MINT)]:
        values = times[name]
        label(.045, y, name, 15, color, True)
        label(.045, y-.06, hw, 10)
        for i, x in enumerate([.415, .55, .685]):
            label(x, y, f"{values[i]:.3f} s" if i < len(values) else "Pending", 12)
        label(.82, y, f"{median(values):.3f} s" if len(values) == 3 else "Pending", 13, color, True)
    if complete:
        ratio = median(times[CPU]) / median(times[GPU])
        label(.045, .185, f"{ratio:.2f}×   ·   MetOcean compute median / Hybrid compute median. All six native grids matched.", 13, MINT, True)
    else:
        label(.045, .185, "Hybrid outputs match the MetOcean reference. Waiting for the 32-thread timing series.", 12, "white")
    label(.045, .075, "XYP3 row partition   ·   propagation / source caps 8,192 / 1,024 MiB   ·   compute time excludes cooling   ·   regtest pending", 10)
    fig.savefig(OUTPUT / "global-heavy.png", dpi=160)
    plt.close(fig)
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.7), layout="constrained")
    for ax, title, subtract in zip(axes, ["Total wall time", "Compute time · cooling excluded"], [False, True]):
        for y, name in enumerate([CPU, GPU]):
            group = [r for r in rows if r["runtime"] == name]
            values = [float(r["wall_s"]) - (float(r["cooling_s"]) if subtract else 0) for r in group]
            if len(values) == 3:
                value = median(values)
                ax.barh(y, value, color=BLUE if name == CPU else MINT)
                ax.scatter(values, [y]*3, marker="|", color="black", zorder=3)
                ax.annotate(f" {value:.3f} s", (value, y), va="center")
            else:
                ax.text(.05, y, f"{len(values)}/3 valid samples", transform=ax.get_yaxis_transform())
        ax.set_yticks([0, 1], [CPU + " · 32 threads", GPU + " · RTX 4090"])
        ax.set_ylim(-.6, 1.6)
        ax.invert_yaxis()
        ax.set_title(title)
        ax.set_xlabel("Seconds · median of three trials")
        ax.margins(x=.3)
    fig.suptitle("Native global 0.25° · 50 × 36 spectrum · one simulated hour")
    fig.supxlabel("Hybrid output: byte-identical to MetOcean reference. CPU timing samples pending." if not complete else
                  "All six native outputs are byte-identical. Speedup uses compute medians only.", fontsize=10)
    fig.savefig(OUTPUT / "global-heavy-times.png", dpi=160)
    plt.close(fig)


if __name__ == "__main__":
    plot()
