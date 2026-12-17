"""Run and analyse the four-runtime 24-hour forecast notebook."""

from dataclasses import dataclass
from filecmp import cmp
from hashlib import sha256
from importlib.metadata import version
from itertools import combinations
from pathlib import Path
import json
import os
import platform
import shutil
import subprocess
import sys
import tempfile
from unittest.mock import patch

import matplotlib as mpl
import matplotlib.pyplot as plt
from matplotlib.axes import Axes
from matplotlib.figure import Figure
import numpy as np
from numpy.typing import NDArray
import polars as pl

from .common import (
    CUDA, GRID_SHAPE, HOST, MEMBERS, METOCEAN, NOAA, OPENMP, RunFiles, call_benchmark,
    display, model_workers, prepare_results, prepare_source, read_timings, repeat_samples,
    repository_root, runtime_labels, save_host, save_run_log,
)

ARCHIVE = Path("docs/data/ww3_quarter_degree_24h_spot_20261206.tsv")
ARCHIVE_LOG = Path("docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md")
EXPORT_ROOT = Path("build/notebooks/24h-quarter-degree")
BYTE_VERDICT = "out_grd.ww3 bytes"


@dataclass(frozen=True)
class Forecast24Config:
    execute: bool = False
    smoke: bool = False
    cuda: bool = False
    compare: bool = False
    members: int = 1
    threads: int | None = None
    build_jobs: int | None = None
    noaa_ref: str | None = None
    repeats: int = 3
    existing_run: str | None = None


@dataclass(frozen=True)
class TimingAnalysis:
    table: pl.DataFrame
    samples: list[NDArray[np.float64]]


def run_forecast(config: Forecast24Config, root: Path | None = None) -> RunFiles:
    root = root if root is not None else repository_root()
    run_dir = Path(config.existing_run).resolve() if config.existing_run is not None else None
    if config.execute and run_dir is not None:
        raise ValueError("Choose a fresh benchmark or an existing result directory.")
    if config.execute or config.smoke:
        run_dir = launch_forecast(config, root) if config.execute else smoke_forecast(config, root, run_dir)
    result = prepare_results(root, run_dir, root / ARCHIVE, root / EXPORT_ROOT)
    print("Reading:", result.timing_path)
    return result


def smoke_forecast(config: Forecast24Config, root: Path, run_dir: Path | None) -> Path | None:
    from ww3_gpu import ModelRuntime, WaveRunner

    workers = model_workers(config.threads)
    backend = ModelRuntime.KOKKOS_CUDA if config.cuda else ModelRuntime.KOKKOS_OPENMP
    if config.cuda and WaveRunner.detect_model_runtime() is not backend:
        raise RuntimeError("CUDA was requested but an NVIDIA device was not detected.")
    prepare_source(root)
    run_smoke(root, workers, config.cuda)
    return run_dir


def run_smoke(root: Path, workers: int, use_cuda: bool) -> None:
    from ww3_gpu import BuiltInCase, KokkosPreset, ModelRuntime, WaveRunner

    export = root / EXPORT_ROOT
    export.mkdir(parents=True, exist_ok=True)
    smoke_output = Path(tempfile.mkdtemp(prefix="smoke-", dir=export))
    limits = {"JOBS": str(workers), "OMP_NUM_THREADS": str(workers), "WW3GPU_MPI_RANKS": ""}
    backend = ModelRuntime.KOKKOS_CUDA if use_cuda else ModelRuntime.KOKKOS_OPENMP
    with patch.dict(os.environ, limits):
        os.environ.pop("KOKKOS_NUM_THREADS", None)
        WaveRunner(root, source=True).run_ocean_wave_forecast(
            backend, case=BuiltInCase.SMOKE, kokkos=KokkosPreset.RESIDENT,
            output_dir=smoke_output,
        )


def launch_forecast(config: Forecast24Config, root: Path) -> Path:
    from ww3_gpu import BenchmarkRuntime, ForecastDuration, ModelRuntime, WaveRunner

    workers = model_workers(config.threads)
    jobs = min(4, workers) if config.build_jobs is None else config.build_jobs
    if not isinstance(jobs, int) or not 1 <= jobs <= workers:
        raise ValueError("BUILD_JOBS must be between one and the allocated model workers.")
    if platform.system() != "Linux":
        raise OSError("Live WW3 runs require Linux.")
    if config.cuda and WaveRunner.detect_model_runtime() is not ModelRuntime.KOKKOS_CUDA:
        raise RuntimeError("CUDA was requested but an NVIDIA device was not detected.")
    selected = BenchmarkRuntime.KOKKOS_CUDA_RESIDENT if config.cuda else BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT
    runtimes = [selected]
    if config.compare:
        runtimes = [BenchmarkRuntime.NOAA_FORTRAN, BenchmarkRuntime.METOCEAN_FORTRAN,
                    BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT]
        if config.cuda:
            runtimes.append(selected)
    print("Benchmark runtime selection:", ", ".join(runtime.name for runtime in runtimes))
    prepare_source(root)
    if config.smoke:
        run_smoke(root, workers, config.cuda)
    command = [
        sys.executable, "scripts/quarter_degree_benchmark.py", "--hours",
        str(ForecastDuration.TWENTY_FOUR_HOURS.value), "--grid", *GRID_SHAPE,
        "--members", str(config.members), "--threads", str(workers), "--runs",
        str(config.repeats), "--parallel", "--jobs", str(jobs),
    ]
    if config.noaa_ref is not None:
        command.extend(("--noaa-ref", config.noaa_ref))
    for runtime in runtimes:
        command.extend(("--runtime", runtime.value))
    run_dir = save_run_log(call_benchmark(command, root))
    gpu = None
    if shutil.which("nvidia-smi"):
        try:
            gpu = subprocess.run(
                ["nvidia-smi", "--query-gpu=name,driver_version", "--format=csv,noheader"],
                capture_output=True, text=True, timeout=10, check=True,
            ).stdout.strip()
        except (OSError, subprocess.SubprocessError):
            print("GPU inventory unavailable. Record the device and driver from the run logs.")
    save_host(run_dir, {
        "source_commit": WaveRunner(root, source=True).source_commit,
        "platform": platform.platform(),
        "cpu_model": next((line.partition(":")[2].strip()
                           for line in Path("/proc/cpuinfo").read_text().splitlines()
                           if line.startswith("model name")), platform.machine()),
        "build_jobs": jobs,
        "threads_requested": workers,
        "nvidia_devices": gpu,
        "cuda_visible_devices": os.environ.get("CUDA_VISIBLE_DEVICES"),
        "runtimes": [runtime.name for runtime in runtimes],
        "members": config.members,
        "repeats": config.repeats,
        "ww3_gpu_python": version("ww3-gpu"),
    })
    return run_dir


def analyse_timings(run: RunFiles) -> TimingAnalysis:
    timings = read_timings(run.timing_path)
    samples = repeat_samples(timings, minimum=3)
    timings = timings.with_columns(
        pl.Series("median", [np.median(row) for row in samples]),
        pl.Series("min", [row.min() for row in samples]),
        pl.Series("max", [row.max() for row in samples]),
        pl.Series("repeats", [len(row) for row in samples]),
    )
    np.testing.assert_allclose(timings["median"].to_numpy(), timings["median s"].to_numpy(),
                               atol=0.00051, rtol=0)
    columns = ["build", "source revision", "repeats", "median", "min", "max"]
    baseline_threads = "# NOAA: switch_lab_ompg, 32 threads"
    full_baseline = run.run_dir is None or baseline_threads in run.timing_path.read_text().splitlines()
    if NOAA in timings["build"] and full_baseline:
        baseline = timings.filter(pl.col("build") == NOAA)["median"].item()
        timings = timings.with_columns((baseline / pl.col("median")).alias("speedup_vs_noaa"))
        columns.append("speedup_vs_noaa")
    display(timings.select(columns).with_columns(pl.col(pl.Float64).round(3)))
    timings.drop("median s").write_csv(run.output_dir / "timing-table.csv")
    if run.run_dir is not None and (run.run_dir / MEMBERS).exists():
        members = read_timings(run.run_dir / MEMBERS)
        display(members.pivot(index=["member", "wind m/s"], on="build", values="median s"))
    return TimingAnalysis(timings, samples)


def completed_grid(directory: Path) -> Path | None:
    for name in ("shel.log", "ww3_shel.out"):
        log = directory / name
        if log.is_file() and "End of program" in log.read_text(errors="replace"):
            path = directory / "out_grd.ww3"
            if path.is_file() and path.stat().st_size:
                return path
    return None


def compare_grid(left: Path | None, right: Path | None) -> str:
    if left is None or right is None:
        return "unavailable"
    return "identical" if cmp(left, right, shallow=False) else "different"


def validate_grid_outputs(run: RunFiles) -> None:
    if run.run_dir is None or not (run.run_dir / MEMBERS).is_file():
        print("Native output comparison requires the completed benchmark run directory.")
        return
    root = run.run_dir
    members = read_timings(root / MEMBERS)
    rows: list[tuple[str, str, str, str]] = []
    for case in members["member"].unique(maintain_order=True):
        cpu = root / "cpu" / f"ww3-gpu-{case}-openmp"
        gpu = root / "gpu" / f"ww3-gpu-{case}-cuda"
        metocean = root / "cpu" / f"ww3-{case}"
        if not metocean.is_dir():
            candidates = sorted((root / "metocean").glob(f"*/ww3-{case}"))
            if candidates:
                metocean = candidates[0]
        arms = {
            NOAA: root / f"noaa-{case}-1", METOCEAN: metocean,
            OPENMP: cpu / "kokkos", CUDA: gpu / "kokkos",
        }
        pairs = list(combinations(arms, 2))
        arms.update({"OpenMP same-executable Fortran": cpu / "fortran",
                     "CUDA same-executable Fortran": gpu / "fortran"})
        pairs.extend([("OpenMP same-executable Fortran", OPENMP), ("CUDA same-executable Fortran", CUDA)])
        files = {label: completed_grid(path) for label, path in arms.items()}
        rows.extend((case, left, right, compare_grid(files[left], files[right])) for left, right in pairs)
    validation = pl.DataFrame(rows, schema=["member", "left", "right", BYTE_VERDICT], orient="row")
    display(validation)
    for verdict in ("identical", "different", "unavailable"):
        print(f"{verdict}: {validation[BYTE_VERDICT].eq(verdict).sum()}")
    validation.write_csv(run.output_dir / "grid-validation.tsv", separator="	")


def show_allocation(run: RunFiles, analysis: TimingAnalysis) -> dict[str, str]:
    host_path = run.run_dir / HOST if run.run_dir is not None else None
    host = json.loads(host_path.read_text()) if host_path is not None and host_path.is_file() else {}
    cpu_ids: list[int] = host.get("cpu_affinity", [])
    workers: int | None = 32 if run.run_dir is None else host.get("threads_requested")
    labels = runtime_labels(workers)
    rows = []
    for label, seconds in analysis.table.select("build", "median").iter_rows():
        product = float(seconds) * (len(cpu_ids) or workers) if label != CUDA and workers is not None else None
        rows.append((label, labels[label], len(cpu_ids) or None, host.get("allocated_physical_cores"),
                     ", ".join(map(str, cpu_ids)) or "unrecorded", product))
    allocations = pl.DataFrame(
        rows, schema=["runtime", "configuration", "affinity vCPUs", "physical cores",
                      "affinity IDs", "allocated CPU vCPU-s"], orient="row",
    )
    display(allocations)
    allocations.write_csv(run.output_dir / "runtime-allocation.csv")
    return labels


def paper_axes(xlabel: str, builds: pl.Series, labels: dict[str, str]) -> tuple[Figure, Axes]:
    fig, ax = plt.subplots(figsize=(90 / 25.4, 65 / 25.4), layout="constrained")
    y = np.arange(len(builds))
    wrapped = {OPENMP: "Kokkos OpenMP\nresident", CUDA: "Kokkos CUDA\nresident"}
    ax.set_yticks(y, [f"{wrapped.get(name, name)}\n{labels[name]}" for name in builds], fontsize=6.5)
    ax.set_ylim(len(y) - 0.53, -0.52)
    ax.set_xlabel(xlabel)
    ax.set_axisbelow(True)
    ax.grid(axis="x", color="0.88", linewidth=0.5)
    return fig, ax


def save_figure(fig: Figure, output: Path, stem: str) -> None:
    fig.savefig(output / f"{stem}.pdf", metadata={"Title": stem.replace("-", " ")})
    fig.savefig(output / f"{stem}.png", dpi=600)
    plt.show()
    plt.close(fig)


def plot_timings(run: RunFiles, analysis: TimingAnalysis, labels: dict[str, str]) -> None:
    timings = analysis.table
    style = {"font.family": "DejaVu Sans", "font.size": 8, "axes.labelsize": 8.5,
             "axes.linewidth": 0.7, "axes.spines.top": False, "axes.spines.right": False,
             "xtick.major.width": 0.7, "ytick.major.width": 0.7, "pdf.fonttype": 42}
    with mpl.rc_context(style):
        fig, ax = paper_axes(r"$\mathtt{ww3\_shel}$ wall time (s)", timings["build"], labels)
        for index, seconds in enumerate(analysis.samples):
            median = float(timings["median"][index])
            offset = np.linspace(-0.30, -0.10, len(seconds))
            ax.hlines(index, seconds.min(), seconds.max(), color="0.45", linewidth=0.9)
            ax.scatter(seconds, index + offset, marker="o", facecolor="white",
                       edgecolor="0.30", linewidth=0.65, s=15, zorder=3)
            ax.scatter(median, index, marker="D", facecolor="#0072B2", edgecolor="black",
                       linewidth=0.4, s=23, zorder=4)
            ax.annotate(f"{median:.2f} s", (seconds.max(), index), xytext=(5, 0),
                        textcoords="offset points", va="center")
        ax.set_xlim(0, max(float(row.max()) for row in analysis.samples) * 1.35)
        save_figure(fig, run.output_dir, "24h-wall-time")
        if "speedup_vs_noaa" in timings.columns:
            plot_speedup(run, timings, labels)


def plot_speedup(run: RunFiles, timings: pl.DataFrame, labels: dict[str, str]) -> None:
    if "speedup_vs_noaa" not in timings.columns or len(timings) < 2:
        print("Select NOAA and at least one other build to export the speedup figure.")
        return
    fig, ax = paper_axes("Speedup relative to NOAA Fortran", timings["build"], labels)
    ax.set_title(f"NOAA baseline: {labels[NOAA]}", fontsize=8)
    ratios = timings["speedup_vs_noaa"].to_numpy()
    for index, ratio in enumerate(ratios):
        noaa = timings["build"][index] == NOAA
        ax.hlines(index, 0, ratio, linewidth=1.1, color="0.5" if noaa else "#0072B2")
        ax.scatter(ratio, index, marker="s" if noaa else "D", s=24,
                   color="0.4" if noaa else "#0072B2", edgecolor="black", linewidth=0.4)
        ax.annotate(f"{ratio:.2f}×", (ratio, index), xytext=(5, 0), textcoords="offset points", va="center")
    ax.axvline(1, color="0.35", linestyle="--", linewidth=0.7)
    ax.set_xlim(0, ratios.max() * 1.35)
    save_figure(fig, run.output_dir, "24h-speedup")


def export_provenance(run: RunFiles, analysis: TimingAnalysis) -> None:
    source = run.timing_path
    host = None if run.run_dir is None else run.run_dir / HOST
    provenance = {
        "timing_input": str(source.relative_to(run.root) if source.is_relative_to(run.root) else source),
        "timing_input_sha256": sha256(source.read_bytes()).hexdigest(),
        "driver_metadata": [line.removeprefix("# ") for line in source.read_text().splitlines()
                            if line.startswith("# ")],
        "host": (
            {"cpu_model": "Intel Core i9-14900", "gpu": "NVIDIA GeForce RTX 4090",
             "reference": str(ARCHIVE_LOG), "ww3_gpu_source": "bac8359",
             "noaa_threads": 32, "cuda_host_threads": 32, "wind_m_s": 8, "members": 1}
            if run.run_dir is None else json.loads(host.read_text()) if host is not None and host.is_file() else None
        ),
        "plotting_versions": {name: version(name) for name in ("matplotlib", "numpy", "polars")},
    }
    (run.output_dir / "provenance.json").write_text(json.dumps(provenance, indent=2) + "\n")
    dataset = (
        "Archived first member of the 24-hour, 241 × 41 quarter-degree case with "
        "8 m/s uniform wind on an Intel Core i9-14900 and an NVIDIA GeForce RTX 4090. "
        "NOAA used OpenMP with 32 threads. CUDA used the resident preset on one GPU. "
        "The full ensemble and strict matrix regression test were pending."
        if run.run_dir is None else
        "Fresh 24-hour quarter-degree benchmark. Cite the input, hardware, build "
        "revisions, worker allocation and validation status from the run records."
    )
    captions = ("24h-wall-time\nWall time for ww3_shel by build. Open circles show individual repeat times "
                "and filled diamonds show medians. Horizontal lines span the observed minimum and maximum. "
                + dataset + "\n")
    if "speedup_vs_noaa" in analysis.table.columns and len(analysis.table) > 1:
        captions += ("\n24h-speedup\nSpeedup for ww3_shel relative to NOAA Fortran, calculated as the ratio "
                     "of the NOAA median wall time to each build's median. The dashed line marks parity. "
                     + dataset + "\n")
    (run.output_dir / "captions.txt").write_text(captions)
    print(run.output_dir.relative_to(run.root))
