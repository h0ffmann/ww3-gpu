"""Run, analyse, and price the two-runtime seven-day forecast notebook."""

from calendar import isleap, monthrange
from dataclasses import dataclass
from filecmp import cmp
from math import ceil, isfinite
from pathlib import Path
import json
import os
import sys

from IPython.display import Markdown
import matplotlib as mpl
import matplotlib.pyplot as plt
import numpy as np
from numpy.typing import NDArray
import polars as pl

from .common import (
    CUDA, GRID_SHAPE, HOST, METOCEAN, NOAA, OPENMP, SUMMARY, RunFiles, call_benchmark,
    display, model_workers, prepare_results, prepare_source, read_timings, repeat_samples,
    repository_root, runtime_labels, save_host, save_run_log,
)

EXPORT_ROOT = Path("build/notebooks/seven-day-quarter-degree")
CYCLES_PER_DAY = 4
HOURS_PER_CYCLE = 24 // CYCLES_PER_DAY


@dataclass(frozen=True)
class Forecast7Config:
    execute: bool = False
    existing_run: str | None = None
    selection_run: str | None = None
    threads: int | None = None
    build_jobs: int = 2
    repeats: int = 10


@dataclass(frozen=True)
class ProjectionConfig:
    month: str = "2026-12"
    fortran_brl_per_hour: float | None = None
    extra_vcpu_brl_per_hour: float | None = None
    included_vcpus: int = 0
    usd_brl: float = 5.7691
    kabum_current_rtx_4090_brl: float | None = None
    wall_power_active_w: float | None = None
    wall_power_idle_w: float | None = None
    electricity_brl_per_kwh: float | None = None
    extra_seconds_per_cycle: float = 0
    billing_increment_seconds: float = 1


@dataclass(frozen=True)
class SevenDayAnalysis:
    table: pl.DataFrame
    samples: dict[str, NDArray[np.float64]]
    fortran: str


def run_forecast(config: Forecast7Config, root: Path | None = None) -> RunFiles:
    root = root if root is not None else repository_root()
    run_dir = Path(config.existing_run).resolve() if config.existing_run else None
    if config.execute:
        if run_dir is not None:
            raise ValueError("Choose live execution or an existing run.")
        run_dir = launch_forecast(config, root)
    return prepare_results(root, run_dir, root / EXPORT_ROOT / SUMMARY, root / EXPORT_ROOT)


def launch_forecast(config: Forecast7Config, root: Path) -> Path:
    from ww3_gpu import BenchmarkRuntime, ForecastDuration, ModelRuntime, WaveRunner

    if config.repeats < 10:
        raise ValueError("Each runtime needs at least ten repeats.")
    if WaveRunner.detect_model_runtime() is not ModelRuntime.KOKKOS_CUDA:
        raise RuntimeError("A visible NVIDIA GPU is required for the CUDA comparison.")
    if config.selection_run is None:
        raise ValueError("Set SELECTION_RUN to the completed 24-hour benchmark directory.")
    selection_path = Path(config.selection_run) / SUMMARY
    if "241 x 41 at 0.25 degrees; 24 hours; members: 1" not in selection_path.read_text():
        raise ValueError("The selection requires a completed matching 24-hour benchmark.")
    previous = read_timings(selection_path)
    expected = {NOAA, METOCEAN, OPENMP, CUDA}
    if set(previous["build"]) != expected or previous["build"].is_duplicated().any():
        raise ValueError("The 24-hour selection requires all four timing arms.")
    candidates = {NOAA: BenchmarkRuntime.NOAA_FORTRAN, METOCEAN: BenchmarkRuntime.METOCEAN_FORTRAN}
    previous_fortran = previous.filter(pl.col("build").is_in(list(candidates))).sort("median s")
    baseline = str(previous_fortran["build"][0])
    print(f"Seven-day candidate selected by 24-hour median: {baseline}")
    display(previous_fortran.select("build", "median s", "runs s"))
    workers = model_workers(config.threads)
    if not 1 <= config.build_jobs <= workers:
        raise ValueError("BUILD_JOBS must be between one and the allocated model workers.")
    prepare_source(root)
    command = [
        sys.executable, "scripts/quarter_degree_benchmark.py", "--hours",
        str(ForecastDuration.SEVEN_DAYS.value), "--grid", *GRID_SHAPE,
        "--members", "1", "--runs", str(config.repeats), "--threads", str(workers),
        "--jobs", str(config.build_jobs), "--parallel", "--fortran-reference", candidates[baseline].value,
    ]
    run_dir = save_run_log(call_benchmark(command, root))
    previous_fortran.write_csv(run_dir / "24h-fortran-selection.tsv", separator="\t")
    save_host(run_dir, {
        "model_workers": workers, "build_jobs": config.build_jobs, "fortran_baseline": baseline,
        "visible_gpus": os.environ.get("CUDA_VISIBLE_DEVICES"),
    })
    return run_dir


def analyse_timings(run: RunFiles) -> SevenDayAnalysis | None:
    if run.run_dir is None:
        print("No measured seven-day timing directory selected.")
        return None
    if "241 x 41 at 0.25 degrees; 168 hours; members: 1" not in run.timing_path.read_text():
        raise ValueError("Expected the one-member 241 × 41 seven-day case.")
    timings = read_timings(run.timing_path)
    fortran = set(timings["build"]) & {NOAA, METOCEAN}
    if len(fortran) != 1 or set(timings["build"]) != fortran | {CUDA} or timings["build"].is_duplicated().any():
        raise ValueError("Expected one selected Fortran build and resident Kokkos CUDA.")
    baseline = fortran.pop()
    ordered = (baseline, CUDA)
    timings = pl.concat([timings.filter(pl.col("build") == label) for label in ordered])
    samples = dict(zip(ordered, repeat_samples(timings, minimum=10), strict=True))
    selected = timings.with_columns(
        pl.Series("arithmetic mean (s)", [values.mean() for values in samples.values()]),
        pl.Series("median (s)", [np.median(values) for values in samples.values()]),
    )
    np.testing.assert_allclose(selected["median (s)"].to_numpy(), selected["median s"].to_numpy(),
                               atol=0.006, rtol=0)
    display(selected.select("build", "source revision", "arithmetic mean (s)", "median (s)"))
    selected.write_csv(run.output_dir / "timing-selection.csv")
    selection = run.run_dir / "24h-fortran-selection.tsv"
    if selection.is_file():
        display(read_timings(selection).select("build", "median s", "runs s"))
    return SevenDayAnalysis(selected, samples, baseline)


def show_allocation(run: RunFiles, analysis: SevenDayAnalysis | None) -> dict[str, str]:
    if analysis is None or run.run_dir is None:
        return {}
    selected = analysis.table
    host_path = run.run_dir / HOST
    host = json.loads(host_path.read_text()) if host_path.is_file() else {}
    cpu_ids: list[int] = host.get("cpu_affinity", [])
    workers: int | None = host.get("model_workers")
    labels = runtime_labels(workers)
    configurations = [labels[name] for name in selected["build"]]
    allocation = pl.DataFrame({
        "runtime": selected["build"],
        "runtime configuration": configurations,
        "affinity vCPUs": [len(cpu_ids) or None] * 2,
        "physical cores in affinity": [host.get("allocated_physical_cores")] * 2,
        "CPU affinity IDs": [", ".join(map(str, cpu_ids)) or "unrecorded"] * 2,
        "Allocated vCPU-s": [
            duration * workers if workers else None for duration in selected["arithmetic mean (s)"]
        ],
    })
    display(allocation)
    allocation.write_csv(run.output_dir / "runtime-allocation.csv")
    return labels


def plot_timings(run: RunFiles, analysis: SevenDayAnalysis | None, worker_labels: dict[str, str]) -> None:
    if analysis is None:
        return
    selected, samples, report = analysis.table, analysis.samples, run.output_dir
    mpl.rcParams.update({"font.size": 8, "pdf.fonttype": 42})
    fig, axes = plt.subplots(1, 2, figsize=(180 / 25.4, 95 / 25.4),
                             sharey=True, layout="constrained")
    for axis, label in zip(axes, selected["build"], strict=True):
        values = samples[label]
        repeat = np.arange(1, len(values) + 1)
        axis.hlines(values, repeat - 0.42, repeat + 0.42, color="0.55",
                    linewidth=0.7, label="Individual repeat")
        axis.axhline(values.mean(), color="black", linewidth=2.2, label="Arithmetic mean")
        axis.set(title=f"{'Kokkos Hybrid' if label == CUDA else label}\n{worker_labels.get(label, '')}", xlabel="Repeat", xticks=repeat)
        axis.spines[["top", "right"]].set_visible(False)
        axis.grid(axis="y", color="0.9", linewidth=0.5)
    axes[0].set_ylabel("Model wall time (s)")
    axes[0].legend(frameon=False)
    fig.savefig(report / "seven-day-timing.pdf")
    fig.savefig(report / "seven-day-timing.png", dpi=600)
    plt.show()


def compare_grid_outputs(reference: Path, candidate: Path) -> str:
    if any(not path.is_file() or not path.stat().st_size for path in (reference, candidate)):
        return "unavailable"
    return "identical" if cmp(reference, candidate, shallow=False) else "different"


def validate_grid_outputs(run: RunFiles, analysis: SevenDayAnalysis | None) -> None:
    if analysis is None or run.run_dir is None:
        return
    run_dir, report, fastest = run.run_dir, run.output_dir, analysis.fortran
    cuda = run_dir / "gpu/ww3-gpu-quarter-degree-168h-cuda"
    reference = (run_dir / "noaa-quarter-degree-168h-1" if fastest == "NOAA Fortran"
                 else run_dir / "gpu/ww3-quarter-degree-168h")
    pairs = [(fastest, reference), ("Same-executable Fortran", cuda / "fortran")]
    found = []
    for label, directory in pairs:
        a = directory / "out_grd.ww3"
        b = cuda / "kokkos/out_grd.ww3"
        found.append((label, "Kokkos CUDA resident", compare_grid_outputs(a, b)))
    parity = pl.DataFrame(found, schema=["left", "right", "out_grd.ww3 bytes"], orient="row")
    display(parity)
    parity.write_csv(report / "grid-validation.tsv", separator="\t")


def analyse_memory(run: RunFiles, analysis: SevenDayAnalysis | None, worker_labels: dict[str, str], telemetry_csv: str | None) -> None:
    report = run.output_dir
    selected = analysis.table if analysis is not None else None
    if telemetry_csv is None:
        print("No measured telemetry CSV selected. The sampler flushes its CSV during execution.")
    else:
        report.mkdir(parents=True, exist_ok=True)
        source = pl.scan_csv(telemetry_csv, try_parse_dates=True)
        utc = source.select("utc").collect()["utc"]
        if utc.is_empty() or not utc.is_sorted():
            raise ValueError("Expected a time-ordered, nonempty telemetry CSV.")
        elapsed = (utc - utc[0]).dt.total_seconds().to_numpy() / 60
        columns = {
            "cpu_package_c": "CPU package (°C)", "gpu_c": "GPU (°C)",
            "host_ram_total_minus_available_mib": "Host RAM",
            "job_summed_rss_mib": "Process tree RSS",
            "gpu_vram_used_mib": "Device VRAM",
        }
        telemetry = source.select(list(columns)).collect()
        peaks = telemetry.max().transpose(include_header=True, header_name="metric",
                                          column_names=["observed peak"])
        display(peaks)
        peaks.write_csv(report / "telemetry-peaks.csv")
        if {"runtime", "model_summed_rss_mib"} <= set(source.collect_schema().names()) and selected is not None:
            measurements = [*columns, "model_summed_rss_mib"]
            runtime_peaks = (
                source.filter(pl.col("runtime").is_in(selected["build"].to_list()))
                .group_by("runtime")
                .agg(pl.col(measurements).max())
                .collect()
            )
            runtime_peaks = selected.select(pl.col("build").alias("runtime")).join(
                runtime_peaks, on="runtime", how="left", maintain_order="left",
            )
            display(runtime_peaks.rename({**columns, "model_summed_rss_mib": "Model RSS sum (MiB)"}))
            runtime_peaks.write_csv(report / "memory-peaks-by-runtime.csv")
        fig, axes = plt.subplots(2, 1, figsize=(180 / 25.4, 96 / 25.4),
                                 sharex=True, layout="constrained")
        colors = ["#D55E00", "#0072B2", "#D55E00", "#009E73", "#0072B2"]
        for index, ((column, label), color) in enumerate(zip(columns.items(), colors, strict=True)):
            axis = axes[int(index >= 2)]
            axis.plot(elapsed, telemetry[column].to_numpy() / (1024 if index >= 2 else 1),
                      label=label, color=color, linewidth=0.75)
        axes[0].set_ylabel("Temperature (°C)")
        if worker_labels:
            axes[0].set_title(" / ".join(worker_labels.values()), fontsize=8)
        axes[1].set(xlabel="Elapsed launcher time (min)", ylabel="Memory (GiB)")
        for axis in axes:
            axis.legend(frameon=False)
            axis.spines[["top", "right"]].set_visible(False)
        fig.savefig(report / "seven-day-telemetry.pdf")
        fig.savefig(report / "seven-day-telemetry.png", dpi=600)
        plt.show()


def project_operation(run: RunFiles, analysis: SevenDayAnalysis | None, config: ProjectionConfig) -> None:
    report = run.output_dir
    selected = analysis.table if analysis is not None else None
    host_path = run.run_dir / HOST if run.run_dir else None
    workers = json.loads(host_path.read_text()).get("model_workers") if host_path and host_path.is_file() else None
    project_costs(selected, report, config, workers)


def brl(value: float) -> str:
    return "R$ " + f"{value:,.2f}".translate(str.maketrans(",.", ".,"))


def rental_summary(projections: pl.DataFrame, month: str) -> str:
    """Show the total allocation first, rounded only after billing."""
    lines = [f"## WW3-GPU rental estimates • {month} • four forecasts per day"]
    for mode, title in (("per launch", "Pay only while running"), ("24/7", "Keep the host 24/7")):
        group = projections.filter(pl.col("reservation") == mode)
        lines.extend(["", f"### {title}", ""])
        if group["combined BRL/month low"].null_count():
            lines.append("CPU allocation or price missing. Total unavailable.")
            continue
        low = min(group["combined BRL/day low"].to_list())
        high = max(group["combined BRL/day high"].to_list())
        monthly_low = min(group["combined BRL/month low"].to_list())
        monthly_high = max(group["combined BRL/month high"].to_list())
        lines.extend([f"## {brl(low)} to {brl(high)} per day",
                      f"## {brl(monthly_low)} to {brl(monthly_high)} per month", "",
                      "| Provider | Day | Month | Year |", "|---|---:|---:|---:|"])
        for row in group.iter_rows(named=True):
            amounts = []
            for period in ("day", "month", "year"):
                first, last = (brl(row[f"combined BRL/{period} {limit}"])
                               for limit in ("low", "high"))
                amounts.append(first if first == last else f"{first} to {last}")
            lines.append("| " + " | ".join([row["provider"], *amounts]) + " |")
    return "\n".join(lines)


def project_costs(
    selected: pl.DataFrame | None, report: Path, config: ProjectionConfig, workers: int | None,
) -> None:
    """Price an allocation, independent of sampled CPU utilization."""
    year, month = map(int, config.month.split("-"))
    days_month = monthrange(year, month)[1]
    days_year = 365 + isleap(year)
    quotes = pl.DataFrame([
        ("Runpod Secure Cloud", 0.89, 0.89, 1.0),
        ("TensorDock Orlando", 0.495, 0.495, 0.000001),
        ("Lium marketplace", 0.33, 0.55, 1.0),
    ], schema=["provider", "USD/hour low", "USD/hour high", "billing increment (s)"], orient="row")
    quotes = quotes.with_columns(
        (pl.col(f"USD/hour {bound}") * config.usd_brl / 60).alias(f"BRL/minute {bound}")
        for bound in ("low", "high")
    )
    purchase = pl.DataFrame([
        ("KaBuM current card asking price", config.kabum_current_rtx_4090_brl),
        ("Historical KaBuM observation, 2025-05-05", 12399.90),
    ], schema=["owned RTX 4090", "one-time BRL"], orient="row")

    if selected is not None:
        if config.extra_seconds_per_cycle < 0 or config.billing_increment_seconds <= 0 or config.usd_brl <= 0:
            raise ValueError("Overhead must be nonnegative and rates and billing increments positive.")
        seconds = selected["arithmetic mean (s)"] + config.extra_seconds_per_cycle
        schedule = pl.DataFrame({
            "runtime": selected["build"],
            "Mean seconds per seven-day forecast, including entered overhead": seconds,
            "Fits six hours on one worker (mean)": seconds <= HOURS_PER_CYCLE * 3600,
            "Forecasts in selected month": days_month * CYCLES_PER_DAY,
            "Forecasts in calendar year": days_year * CYCLES_PER_DAY,
        })
        schedule.write_csv(report / "forecast-schedule.csv")
        gpu_seconds = seconds[1]
        increment = pl.col("billing increment (s)")
        billed_minutes = (gpu_seconds / increment).ceil() * increment / 60
        rate = config.extra_vcpu_brl_per_hour
        if rate is not None and (not isfinite(rate) or rate < 0):
            raise ValueError("The extra vCPU rate must be finite and nonnegative.")
        if config.included_vcpus < 0 or (workers is not None and workers <= 0):
            raise ValueError("Invalid CPU allocation.")
        rows = []
        for reservation in (False, True):
            hours = pl.lit(24.0) if reservation else billed_minutes * CYCLES_PER_DAY / 60
            extra = max(0, workers - config.included_vcpus) if workers else None
            cpu = hours * extra * rate if extra and rate is not None else (
                pl.lit(0.0) if extra == 0 else pl.lit(None, dtype=pl.Float64)
            )
            rows.append(quotes.with_columns(
                pl.lit("24/7" if reservation else "per launch").alias("reservation"),
                pl.lit(workers).alias("host vCPUs"),
                pl.lit(config.included_vcpus).alias("assumed bundled vCPUs"),
                pl.lit(rate).alias("BRL/extra vCPU-h"),
                (hours * days_month).alias("host hours/month"),
                (hours * days_month * workers).alias("allocated vCPU-h/month"),
                *((cpu * days).alias(f"extra CPU BRL/{period}")
                  for period, days in (("day", 1), ("month", days_month), ("year", days_year))),
                *(((pl.col(f"BRL/minute {bound}") * 60 * hours + surcharge) * days)
                  .alias(f"{kind} BRL/{period} {bound}")
                  for kind, surcharge in (("base", pl.lit(0.0)), ("combined", cpu))
                  for period, days in (("day", 1), ("month", days_month), ("year", days_year))
                  for bound in ("low", "high")),
            ))
        projections = pl.concat(rows)
        display(Markdown(rental_summary(projections, config.month)))  # type: ignore[no-untyped-call]
        projections.write_csv(report / "gpu-rental-projection-brl.csv")

        if config.fortran_brl_per_hour is not None:
            if not isfinite(config.fortran_brl_per_hour) or config.fortran_brl_per_hour < 0:
                raise ValueError("The Fortran host rental rate must be finite and nonnegative.")
            fortran_hours = (ceil(seconds[0] / config.billing_increment_seconds)
                             * config.billing_increment_seconds / 3600)
            display(pl.DataFrame({
                "runtime": [selected["build"][0]],
                "BRL/month": config.fortran_brl_per_hour * fortran_hours * CYCLES_PER_DAY * days_month,
                "BRL/year": config.fortran_brl_per_hour * fortran_hours * CYCLES_PER_DAY * days_year,
            }))
        else:
            print("Fortran rental costs require a CPU host rate in BRL/hour.")

        power_inputs = (config.wall_power_active_w, config.wall_power_idle_w, config.electricity_brl_per_kwh)
        active_w, idle_w, tariff = power_inputs
        if active_w is not None and idle_w is not None and tariff is not None:
            if not all(isfinite(value) and value >= 0 for value in (active_w, idle_w, tariff)):
                raise ValueError("Power and tariff must be finite and nonnegative.")
            active_hours = gpu_seconds * CYCLES_PER_DAY / 3600
            if active_hours <= 24:
                daily_kwh = (active_hours * active_w
                             + (24 - active_hours) * idle_w) / 1000
                display(pl.DataFrame({
                    "runtime": ["Owned GPU workstation"],
                    "BRL/month electricity": daily_kwh * tariff * days_month,
                    "BRL/year electricity": daily_kwh * tariff * days_year,
                }))
            else:
                print("Owned single-workstation electricity estimate requires at most 24 active hours per day.")
        else:
            print("Owned operation requires whole-system wall power and the local electricity tariff.")
    display(quotes)
    display(purchase)
