"""Compare archived WW3 forecasts within a single horizon and CPU allocation."""
from pathlib import Path
from statistics import median
from math import isclose, isfinite

import polars as pl

METOCEAN = "MetOcean Fortran"
NOAA = "NOAA Fortran"
CUDA = "Kokkos CUDA resident"
OPENMP = "Kokkos OpenMP resident"
PATHS = {
    NOAA: "CPU / OpenMP",
    METOCEAN: "CPU / MPI",
    OPENMP: "CPU / OpenMP",
    CUDA: "CPU driver + GPU kernels",
    "Generated CUDA": "Boundary loop only",
    "GPU-resident solver": "Proposed numerical loop",
}


def compare_forecasts(folder: Path, repeats: int) -> pl.DataFrame:
    allocation = pl.read_csv(folder / "runtime-allocation.csv")
    full_host = allocation["affinity vCPUs"].min() == 32
    timing = checked_timings(folder / "summary.tsv", repeats)
    reference = min((timing[key] for key in (NOAA, METOCEAN) if key in timing), key=median)
    rows = []
    for name, execution in PATHS.items():
        values = timing.get(name)
        rows.append({
            "Runtime": name,
            "Execution": execution,
            "Runs": len(values) if values else None,
            "Min (s)": min(values) if values else None,
            "Median (s)": median(values) if values else None,
            "Max (s)": max(values) if values else None,
            "Speedup": round(median(reference) / median(values), 2) if values and full_host else None,
        })
    return (
        pl.DataFrame(rows)
        .join(allocation.select(pl.col("runtime").alias("Runtime"), "affinity vCPUs"),
              on="Runtime", how="left", maintain_order="left")
        .with_columns(pl.col(pl.Float64).round(3))
    )


def resource_peaks(folder: Path) -> pl.DataFrame:
    peaks = folder / "memory-peaks-by-runtime.csv"
    if not peaks.exists():
        peaks = folder / "timed-memory-and-temperature-peaks.csv"
    return pl.read_csv(peaks).group_by("runtime", maintain_order=True).agg(
        pl.col("cpu_package_c").max(),
        pl.col("gpu_c").max(),
        pl.col("job_summed_rss_mib").max(),
        pl.col("gpu_vram_used_mib").max().alias("device VRAM MiB"),
    )


def grid_comparisons(folder: Path) -> pl.DataFrame:
    return pl.read_csv(folder / "grid-validation.tsv", separator="\t")


def checked_timings(path: Path, repeats: int) -> dict[str, list[float]]:
    measured: dict[str, list[float]] = {}
    data = pl.read_csv(path, separator="\t", comment_prefix="#")
    if data["build"].n_unique() != data.height:
        raise ValueError("Expected one summary row per runtime")
    for row in data.iter_rows(named=True):
        times = [float(item) for item in row["runs s"].split()]
        if len(times) != repeats or not all(isfinite(t) and t > 0 for t in times):
            raise ValueError(f"Invalid timing samples in {path}")
        if not isclose(median(times), row["median s"], abs_tol=0.00051):
            raise ValueError(f"Median mismatch in {path}")
        measured[row["build"]] = times
    return measured


def speedup_table(path: Path, baseline: str, repeats: int) -> pl.DataFrame:
    """Compare wall times within one horizon and configuration."""
    measured = checked_timings(path, repeats)
    reference = median(measured[baseline])
    data = pl.DataFrame({
        "build": list(measured),
        "median s": [median(times) for times in measured.values()],
    })
    elapsed = pl.col("median s")
    return data.select(
        "build", "median s",
        (reference / elapsed).round(2).alias("speedup ×"),
        (reference - elapsed).round(3).alias("seconds saved"),
        ((1 - elapsed / reference) * 100).round(2).alias("time saved %"),
    )


def fortran_baselines(path: Path, repeats: int) -> pl.DataFrame:
    """Rank only Fortran builds timed against the same resident GPU member."""
    measured = checked_timings(path, repeats)
    names = sorted(
        (name for name in (NOAA, METOCEAN) if name in measured),
        key=lambda name: median(measured[name]),
    )
    ranks = ["Only timed baseline"]
    if len(names) == 2:
        ranks = ["Fastest", "Slowest"]
        if median(measured[names[0]]) == median(measured[names[1]]):
            ranks = ["Tie", "Tie"]
    gpu = median(measured[CUDA])
    return pl.DataFrame({
        "Fortran": names,
        "Rank": ranks,
        "CPU median (s)": [median(measured[name]) for name in names],
        "CUDA median (s)": [gpu] * len(names),
        "Speedup ×": [round(median(measured[name]) / gpu, 2) for name in names],
    })
