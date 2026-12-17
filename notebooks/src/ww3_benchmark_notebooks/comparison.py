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
    timing = pl.read_csv(folder / "summary.tsv", separator="\t", comment_prefix="#")
    allocation = pl.read_csv(folder / "runtime-allocation.csv")
    measured: dict[str, list[float]] = {}
    for row in timing.iter_rows(named=True):
        samples = [float(value) for value in row["runs s"].split()]
        if len(samples) != repeats or not all(isfinite(x) and x > 0 for x in samples):
            raise ValueError(f"Invalid repeats for {row['build']}")
        if not isclose(median(samples), row["median s"], abs_tol=0.00051):
            raise ValueError(f"Median disagrees with summary for {row['build']}")
        measured[row["build"]] = samples

    full_host = allocation["affinity vCPUs"].min() == 32
    reference = min(median(measured[name]) for name in (NOAA, METOCEAN) if name in measured)
    rows = []
    for name, execution in PATHS.items():
        values = measured.get(name)
        rows.append({
            "Runtime": name,
            "Execution": execution,
            "Runs": len(values) if values else None,
            "Min (s)": min(values) if values else None,
            "Median (s)": median(values) if values else None,
            "Max (s)": max(values) if values else None,
            "Speedup": reference / median(values) if values and full_host else None,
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
