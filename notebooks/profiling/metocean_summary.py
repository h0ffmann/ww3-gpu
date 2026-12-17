"""Compare saved forecasts with the MetOcean OpenMP runs. No solver launches."""
import csv
from pathlib import Path
from statistics import mean, median

import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
ARCHIVES = {24: ("local-24h-32vcpu", 3), 168: ("local-seven-day", 10)}
MOS = "MetOcean 7.14 OpenMP"
CUDA = "Kokkos CUDA resident"


def measurements(hours: int) -> list[dict[str, str]]:
    with (HERE / "metocean-openmp.tsv").open() as stream:
        rows = [r for r in csv.DictReader(stream, delimiter="\t") if int(r["hours"]) == hours]
    expected = ARCHIVES[hours][1]
    if [int(r["repeat"]) for r in rows] != list(range(1, expected + 1)):
        raise ValueError("Missing or unordered OpenMP repeats")
    if any(r["threads"] != "32" for r in rows) or len({r["mpi_sha256"] for r in rows}) != 1:
        raise ValueError("Thread count or archived reference changed")
    return rows


def series(hours: int) -> dict[str, list[float]]:
    archive, count = ARCHIVES[hours]
    with (HERE.parent / "executed" / archive / "summary.tsv").open() as stream:
        table = csv.DictReader((s for s in stream if not s.startswith("#")), delimiter="\t")
        saved = {r["build"]: list(map(float, r["runs s"].split())) for r in table
                 if r["build"] != "MetOcean Fortran"}
    results = {MOS: [float(r["wall_s"]) for r in measurements(hours)], **saved}
    if any(len(values) != count for values in results.values()):
        raise ValueError("Unexpected sample count")
    return results


def show_metocean(hours: int) -> None:
    runs = measurements(hours)
    matches = sum(r["identical"] == "True" and r["omp_sha256"] == r["mpi_sha256"] for r in runs)
    print(f"MetOcean 7.14 OpenMP | {hours} h | 241 × 41 | i9-14900 | 32 threads")
    print("Wall seconds:", ", ".join(r["wall_s"] for r in runs))
    print(f"Exact out_grd.ww3 matches against archived grid: {matches}/{len(runs)}")
    print("Reference SHA-256:", runs[0]["mpi_sha256"])
    print("Distinct OpenMP hashes:", len({r["omp_sha256"] for r in runs}))
    print("Peak sampled process RSS (MiB):", round(max(int(r["sampled_rss_KiB"]) for r in runs) / 1024, 1))
    print("Peak sampled CPU package (°C):", max(float(r["package_C"]) for r in runs))


def show_timings(hours: int) -> None:
    print("Runtime                     Runs   Mean (s)   Median (s)")
    for name, values in series(hours).items():
        print(f"{name:27} {len(values):4} {mean(values):10.3f} {median(values):12.3f}")


def plot_timings(hours: int) -> None:
    data = series(hours)
    fig, ax = plt.subplots(figsize=(8.4, 1.5 + 0.72 * len(data)), layout="constrained")
    for y, values in enumerate(data.values()):
        ax.vlines(values, y - 0.24, y + 0.24, color="0.58", linewidth=1)
        ax.vlines(mean(values), y - 0.32, y + 0.32, color="black", linewidth=3)
        ax.text(max(values) + 0.025 * max(map(max, data.values())), y,
                f"{mean(values):.2f} s", va="center")
    ax.set_yticks(range(len(data)), list(data))
    ax.invert_yaxis()
    ax.set_xlim(0, max(map(max, data.values())) * 1.22)
    ax.set_xlabel("Elapsed seconds per forecast   •   gray = repeat, black = mean")
    ax.set_title(f"{hours} h forecast   |   32 host vCPUs   |   CUDA uses one RTX 4090")
    ax.spines[["top", "right", "left"]].set_visible(False)
    ax.grid(axis="x", alpha=0.2)
    plt.show()
    plt.close(fig)


def show_gpu_memory(hours: int) -> None:
    archive, count = ARCHIVES[hours]
    path = HERE.parent / "executed" / archive / "cuda-telemetry-peaks.csv"
    with path.open() as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != count:
        raise ValueError("Incomplete CUDA telemetry")
    print(f"Archived RTX 4090 peaks across {count} Kokkos CUDA runs")
    for key in ("GPU peak (°C)", "device VRAM peak (MiB)", "model VRAM peak (MiB)",
                "model host RSS peak (MiB)"):
        print(f"{key}: {max(float(row[key]) for row in rows):.1f}")
