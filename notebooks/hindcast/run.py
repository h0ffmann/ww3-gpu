"""Serial, resumable 30-day hindcasts. Wall time includes the whole model process."""
from __future__ import annotations

import argparse
import csv
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

import numpy as np
from netCDF4 import Dataset

from forcing import DATA, MEMBERS, write_case

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "profiling"))
from metocean_openmp import run

DIGEST = "3ae33a18a7842d0e69d0b52becdbf57e95d61726815b7d2d652b0879c5f8d8a7"
COLUMNS = ("runtime", "member", "repeat", "wall_s", "cooling_s", "rss_KiB", "package_C",
           "gpu_C", "device_MiB", "grid_sha256", "wind_sha256", "hs_max_m")


def execute(binary: Path, path: Path) -> None:
    with (path / f"{binary.name}.log").open("w") as log:
        subprocess.run([binary], cwd=path, stdout=log, stderr=subprocess.STDOUT, check=True,
                       env=dict(os.environ, OMP_NUM_THREADS="1", WW_KOKKOS_ALL="0"))


def hybrid(binary: Path, path: Path, sensor: Path) -> tuple[float, int, float, int, int]:
    env = dict(os.environ, CUDA_VISIBLE_DEVICES="0", WW_KOKKOS_ALL="0", OMP_NUM_THREADS="32",
               OMP_DYNAMIC="FALSE", OMP_PROC_BIND="false")
    for key in ("SRCE", "XYP3", "KTP3", "OUTG", "IOPE", "UPDV", "CPRT", "VA_POISON", "VA_COUNT"):
        env[f"WW_KOKKOS_{key}"] = "1"
    peak = 0.0
    gpu = memory = 0
    cmd = ["/usr/bin/time", "-f", "%e %M", "-o", "usage", str(binary)]
    with (path / "ww3_shel.log").open("w") as log:
        with subprocess.Popen(cmd, cwd=path, env=env, stdout=log, stderr=subprocess.STDOUT,
                              start_new_session=True) as child:
            try:
                while child.poll() is None:
                    cpu = int(sensor.read_text()) / 1000
                    raw = subprocess.check_output(["nvidia-smi", "-i", "0",
                        "--query-gpu=temperature.gpu,memory.used", "--format=csv,noheader,nounits"],
                        text=True, timeout=4)
                    temp, used = map(int, raw.strip().split(","))
                    if not (0 < cpu < 90 and 0 < temp < 78):
                        raise RuntimeError("Thermal stop")
                    peak, gpu, memory = max(peak, cpu), max(gpu, temp), max(memory, used)
                    time.sleep(0.35)
            finally:
                if child.poll() is None:
                    os.killpg(child.pid, 9)
            if child.wait():
                raise RuntimeError(f"Check {log.name}")
    seconds, rss = (path / "usage").read_text().split()
    if "ww_kokkos: VA host-to-device copies: 1" not in (path / "ww3_shel.log").read_text():
        raise RuntimeError("Missing resident spectrum counter")
    return float(seconds), int(rss), peak, gpu, memory


def inspect(path: Path) -> float:
    with Dataset(path / "ww3.field.nc") as ds:
        if len(ds["time"]) != 721:
            raise ValueError("Incomplete month")
        for key in ("uwnd", "vwnd", "hs"):
            a = ds[key][:].compressed()
            if not a.size or not np.isfinite(a).all() or np.ptp(a) == 0:
                raise ValueError(f"Invalid output {key}")
        return float(ds["hs"][:].max())


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--hybrid", type=Path)
    parser.add_argument("--metocean", type=Path)
    parser.add_argument("--members", type=int, default=MEMBERS)
    parser.add_argument("--repeats", type=int, default=1)
    args = parser.parse_args()
    if not (args.hybrid or args.metocean) or not 1 <= args.members <= MEMBERS or args.repeats < 1:
        parser.error("Select a binary directory, 1–100 members and positive repeats")
    if len(os.sched_getaffinity(0)) != 32 or hashlib.sha256(DATA.read_bytes()).hexdigest() != DIGEST:
        raise RuntimeError("Expected 32 host CPUs and the pinned forcing archive")
    for key in list(os.environ):
        if key.startswith("WW_KOKKOS_"):
            del os.environ[key]
    sensor = next(p.with_name(p.name.replace("_label", "_input"))
                  for p in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                  if p.read_text().strip() == "Package id 0")
    args.output.mkdir(parents=True, exist_ok=True)
    report = args.output / "results.tsv"
    done: set[tuple[str, int, int]] = set()
    if report.exists():
        with report.open() as f:
            for r in csv.DictReader(f, delimiter="\t"):
                done.add((r["runtime"], int(r["member"]), int(r["repeat"])))
    with report.open("a", buffering=1) as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        if not stream.tell():
            writer.writerow(COLUMNS)
        for repeat in range(1, args.repeats + 1):
            for member in range(1, args.members + 1):
                for label, directory in (("hybrid", args.hybrid), ("metocean", args.metocean)):
                    if not directory or (label, member, repeat) in done:
                        continue
                    binary = directory.resolve()
                    path = args.output / f"{label}-{member:03d}-{repeat}"
                    if path.exists():
                        path.rename(path.with_suffix(f".partial-{time.time_ns()}"))
                    write_case(member, path)
                    if member == repeat == 1:
                        execute(binary / "ww3_grid", path)
                    else:
                        for name in ("mod_def.ww3", "ST4TABUHF2.bin"):
                            shutil.copyfile(args.output / f"{label}-001-1" / name, path / name)
                    execute(binary / "ww3_prnc", path)
                    pauses: list[float] = []
                    if label == "hybrid":
                        wall, rss, peak, gpu, memory = hybrid(binary / "ww3_shel", path, sensor)
                    else:
                        wall, rss, peak = run(binary / "ww3_shel", path, sensor, pauses)
                        gpu = memory = 0
                    execute(binary / "ww3_ounf", path)
                    hs = inspect(path)
                    digests = [hashlib.sha256((path / name).read_bytes()).hexdigest()
                               for name in ("out_grd.ww3", "wind.nc")]
                    writer.writerow([label, member, repeat, f"{wall:.3f}", f"{sum(pauses):.3f}",
                                     rss, peak, gpu or "", memory or "", *digests, f"{hs:.5f}"])


if __name__ == "__main__":
    main()
