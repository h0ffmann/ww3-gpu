"""Shared paths, timing tables, and workstation metadata."""

from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path
import json
import os
import subprocess

from IPython.display import display as notebook_display
import numpy as np
from numpy.typing import NDArray
import polars as pl

display: Callable[[object], None] = notebook_display

NOAA = "NOAA Fortran"
METOCEAN = "MetOcean Fortran"
OPENMP = "Kokkos OpenMP resident"
CUDA = "Kokkos CUDA resident"
GRID_SHAPE = ("241", "41")
SUMMARY = "summary.tsv"
MEMBERS = "members.tsv"
HOST = "notebook-host.json"


@dataclass(frozen=True)
class RunFiles:
    root: Path
    run_dir: Path | None
    timing_path: Path
    output_dir: Path


def repository_root() -> Path:
    """Find the checkout if the kernel starts at its root or inside it."""
    cwd = Path.cwd()
    for parent in (cwd, *cwd.parents):
        if (parent / "scripts/quarter_degree_benchmark.py").is_file():
            return parent
    raise FileNotFoundError("Start Jupyter from the ww3-gpu checkout or its notebooks directory.")


def read_timings(path: Path) -> pl.DataFrame:
    return pl.scan_csv(path, separator="\t", comment_prefix="#",
                       schema_overrides={"source revision": pl.String}).collect()


def prepare_results(root: Path, run_dir: Path | None, default: Path, export: Path) -> RunFiles:
    timing = default if run_dir is None else run_dir / SUMMARY
    output = export / ("archived-spot" if run_dir is None else run_dir.name)
    output.mkdir(parents=True, exist_ok=True)
    return RunFiles(root, run_dir, timing, output)


def repeat_samples(timings: pl.DataFrame, minimum: int) -> list[NDArray[np.float64]]:
    if timings.is_empty() or timings["build"].is_duplicated().any():
        raise ValueError("Expected one summary row per build.")
    samples = [np.array(row.split(), dtype=np.float64) for row in timings["runs s"]]
    if len({len(row) for row in samples}) != 1 or len(samples[0]) < minimum:
        raise ValueError(f"Expected the same repeat count with at least {minimum} samples per build.")
    if any(not np.isfinite(row).all() or (row <= 0).any() for row in samples):
        raise ValueError("Wall times must be finite and positive.")
    return samples


def model_workers(requested: int | None) -> int:
    available = len(os.sched_getaffinity(0))
    workers = min(4, available) if requested is None else requested
    if not isinstance(workers, int) or not 1 <= workers <= available:
        raise ValueError("THREADS must fit within the job's CPU affinity.")
    return workers


def prepare_source(root: Path) -> None:
    git = ["git", "-c", "url.https://github.com/.insteadOf=git@github.com:"]
    subprocess.run([*git, "submodule", "update", "--init", "--no-recommend-shallow", "--", "picasso"],
                   cwd=root, check=True)
    picasso = root / "picasso"
    shallow = subprocess.check_output(
        ["git", "rev-parse", "--is-shallow-repository"], cwd=picasso, text=True,
    ).strip()
    if shallow == "true":
        subprocess.run([*git, "fetch", "--unshallow", "origin"], cwd=picasso, check=True)
    subprocess.run([*git, "submodule", "update", "--init", "--", "WW3", "WW3-metocean-7.14"],
                   cwd=root, check=True)


def call_benchmark(command: list[str], cwd: Path) -> subprocess.CompletedProcess[bytes]:
    try:
        return subprocess.run(command, cwd=cwd, check=True, capture_output=True)
    except subprocess.CalledProcessError as error:
        print((error.stdout or b"").decode(errors="replace"))
        print((error.stderr or b"").decode(errors="replace"))
        raise


def save_run_log(result: subprocess.CompletedProcess[bytes]) -> Path:
    log = result.stdout.decode(errors="replace")
    print(log)
    prefix = "Benchmark output: "
    run_dir = Path(next(line.removeprefix(prefix) for line in log.splitlines() if line.startswith(prefix)))
    (run_dir / "notebook-run.stdout").write_bytes(result.stdout)
    (run_dir / "notebook-run.stderr").write_bytes(result.stderr)
    return run_dir


def cpu_topology() -> tuple[list[int], int | None]:
    affinity = sorted(os.sched_getaffinity(0))
    topology = Path("/sys/devices/system/cpu")
    cores = set()
    for cpu in affinity:
        core = topology / f"cpu{cpu}" / "topology"
        package_id = core / "physical_package_id"
        core_id = core / "core_id"
        if package_id.is_file() and core_id.is_file():
            cores.add((package_id.read_text().strip(), core_id.read_text().strip()))
    return affinity, len(cores) or None


def save_host(run_dir: Path, metadata: dict[str, object]) -> None:
    affinity, physical = cpu_topology()
    frequency = Path(f"/sys/devices/system/cpu/cpu{affinity[0]}/cpufreq")
    cpu_policy = {name: (frequency / name).read_text().strip()
                  for name in ("scaling_driver", "scaling_governor", "energy_performance_preference")
                  if (frequency / name).is_file()}
    metadata.update(cpu_affinity=affinity, allocated_physical_cores=physical, cpu_frequency_policy=cpu_policy)
    (run_dir / HOST).write_text(json.dumps(metadata, indent=2) + "\n")


def runtime_labels(workers: int | None) -> dict[str, str]:
    if workers is None:
        return {NOAA: "worker count unrecorded", METOCEAN: "worker count unrecorded",
                OPENMP: "worker count unrecorded", CUDA: "1 GPU"}
    return {
        NOAA: f"{workers} OpenMP threads",
        METOCEAN: f"{workers} MPI ranks",
        OPENMP: f"{workers} OpenMP threads",
        CUDA: f"{workers} host vCPUs, 1 GPU",
    }
