"""Summarize the short NVIDIA telemetry trace without mixing runtime phases."""

from pathlib import Path

import matplotlib.pyplot as plt
import polars as pl

from .common import CUDA, display


def show_cuda_peaks(path: str | None, output_dir: Path, workers: dict[str, str]) -> None:
    """Report the observed peaks and the event count per CUDA repeat."""
    if path is None:
        print("No high-frequency CUDA telemetry CSV selected.")
        return
    samples = (
        pl.scan_csv(path, try_parse_dates=True, schema_overrides={
            "model_vram_used_mib": pl.Float64,
            "model_host_rss_mib": pl.Float64,
        })
        .sort("utc")
        .collect()
    )
    if samples.is_empty():
        print("The high-frequency trace contains no samples from a timed CUDA model process.")
        return
    peaks = samples.group_by("repeat", maintain_order=True).agg(
        pl.len().alias("samples"),
        (pl.col("utc").max() - pl.col("utc").min()).dt.total_milliseconds().alias("sampled span (ms)"),
        pl.col("gpu_c").max().alias("GPU peak (°C)"),
        pl.col("gpu_vram_used_mib").max().alias("device VRAM peak (MiB)"),
        pl.col("model_vram_used_mib").max().alias("model VRAM peak (MiB)"),
        pl.col("model_host_rss_mib").max().alias("model host RSS peak (MiB)"),
    )
    if {"sm_mhz", "gpu_power_w"}.issubset(samples.columns):
        clocks = samples.group_by("repeat").agg(
            pl.col("sm_mhz").median().alias("median SM clock (MHz)"),
            pl.col("gpu_power_w").max().alias("device power peak (W)"),
        )
        peaks = peaks.join(clocks, on="repeat", maintain_order="left")
    display(peaks)
    peaks.write_csv(output_dir / "cuda-telemetry-peaks.csv")

    fig, axes = plt.subplots(2, 1, figsize=(120 / 25.4, 80 / 25.4), sharex=True, layout="constrained")
    for group in samples.partition_by("repeat", maintain_order=True):
        times = group["utc"]
        elapsed = (times - times[0]).dt.total_milliseconds().to_numpy() / 1000
        axes[0].plot(elapsed, group["gpu_c"].to_numpy(), linewidth=0.7)
        axes[1].plot(elapsed, group["model_vram_used_mib"].to_numpy() / 1024, linewidth=0.7)
    axes[0].set_title(f"Kokkos CUDA resident · {workers.get(CUDA, '1 GPU')}", fontsize=8)
    axes[0].set_ylabel("GPU (°C)")
    axes[1].set(xlabel="Elapsed time per CUDA repeat (s)", ylabel="Model VRAM (GiB)")
    fig.savefig(output_dir / "cuda-short-telemetry.pdf")
    fig.savefig(output_dir / "cuda-short-telemetry.png", dpi=600)
    plt.show()
    plt.close(fig)
