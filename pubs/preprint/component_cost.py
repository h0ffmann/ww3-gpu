"""Recompute the component-capital scenarios from archived prices and raw runs."""

import csv
from pathlib import Path
from statistics import median

HERE = Path(__file__).resolve().parent
RUNS = HERE.parents[1] / "notebooks/executed"
SAMPLE = HERE / "methodology-sample"


def rows(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8") as stream:
        return list(csv.DictReader((s for s in stream if not s.startswith("#")),
                                   delimiter="\t" if path.suffix == ".tsv" else ","))


def report(name: str, timings: Path, memory: Path | None, cpu: float, gpu: float) -> None:
    times = {r["build"]: median(map(float, r["runs s"].split())) for r in rows(timings)}
    cuda = times["Kokkos CUDA resident"]
    if memory:
        peaks = rows(memory.with_name("cuda-telemetry-peaks.csv"))
        print("Model VRAM peak (MiB)", max(float(r["model VRAM peak (MiB)"]) for r in peaks))
    print(name)
    for build, seconds in times.items():
        speedup = seconds / cuda
        saving = 100 * (1 - gpu / (cpu * speedup))
        if build == "MetOcean Fortran":
            print(f"{build}: {seconds:.3f}/{cuda:.3f} = {speedup:.2f}x, no parity-based savings claim")
        elif build != "Kokkos CUDA resident":
            print(f"{build}: {seconds:.3f}/{cuda:.3f} = {speedup:.2f}x, {saving:.1f}% lower")
        if memory:
            samples = [float(r["job_summed_rss_mib"]) for r in rows(memory) if r["runtime"] == build]
            print(f"{build}: sampled job RSS {max(samples):.1f} MiB")


if __name__ == "__main__":
    prices = {r["sku"]: float(r["price_brl"]) for r in rows(SAMPLE / "brazil-kabum-price-snapshot.tsv")
              if r["price_brl"]}
    host = prices["BX8071514900"] + prices["KF556C40BB-16"]
    hybrid = host + prices["Unspecified"]
    print(f"CPU + RAM {host:.2f} BRL, with GPU {hybrid:.2f} BRL")
    report("24 h, 8 m/s", SAMPLE / "benchmark-runs.tsv", None, host, hybrid)
    for label, folder, peaks in [
        ("24 h, 10 m/s", "local-24h-32vcpu", "timed-memory-and-temperature-peaks.csv"),
        ("168 h, 10 m/s (different MetOcean output)", "local-seven-day", "memory-peaks-by-runtime.csv"),
    ]:
        report(label, RUNS / folder / "summary.tsv", RUNS / folder / peaks, host, hybrid)
