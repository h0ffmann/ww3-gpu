"""Summarize measured runs without re-running WW3."""
import csv
from pathlib import Path
from statistics import median


def show_native_results() -> None:
    with Path(__file__).with_name("native-rtx4090.tsv").open() as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    print("Native CUDA launches inside WW3 | RTX 4090 | 32 host vCPUs")
    print("Horizon   Runs   Median s   RSS KiB   Device MiB   CPU °C   GPU °C")
    for horizon, count in (("24h", 3), ("7d", 10)):
        runs = [row for row in rows if row["horizon"] == horizon]
        if [int(row["repeat"]) for row in runs] != list(range(1, count + 1)):
            raise ValueError(f"Missing or duplicate repeats for {horizon}")
        if len({row["grid_sha256"] for row in runs}) != 1:
            raise ValueError(f"Inconsistent output hashes for {horizon}")
        seconds = median(float(row["wall_s"]) for row in runs)
        rss, memory, cpu, gpu = (
            max(float(row[key]) for row in runs)
            for key in ("max_rss_KiB", "device_used_MiB", "package_C", "gpu_C")
        )
        print(f"{horizon:7} {count:6} {seconds:10.3f} {rss:9.0f} {memory:12.0f} {cpu:8.0f} {gpu:8.0f}")
    print("One grid hash per horizon. Device memory includes other GPU users.")
