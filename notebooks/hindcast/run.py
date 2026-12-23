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

from compare import FIELDS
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


def timed_gpu(binary: Path, path: Path, sensor: Path, standalone: bool) -> tuple[float, int, float, int, int]:
    env = dict(os.environ, CUDA_VISIBLE_DEVICES="0", WW_KOKKOS_ALL="0", OMP_NUM_THREADS="32",
               OMP_DYNAMIC="FALSE", OMP_PROC_BIND="false")
    if standalone:
        env["WW_KOKKOS_METOCEAN_714"] = "1"
        args = ["--forecast", ".", "--metocean-output"]
    else:
        args = []
        for key in ("SRCE", "XYP3", "KTP3", "OUTG", "IOPE", "UPDV", "CPRT", "VA_POISON", "VA_COUNT"):
            env[f"WW_KOKKOS_{key}"] = "1"
    peak = 0.0
    gpu = memory = 0
    cmd = ["/usr/bin/time", "-f", "%e %M", "-o", "usage", str(binary), *args]
    with (path / f"{binary.name}.log").open("w") as log:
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
    if standalone:
        if "Completed 720 h on CUDA device 0" not in Path(log.name).read_text():
            raise RuntimeError("Missing standalone CUDA completion report")
    elif "ww_kokkos: VA host-to-device copies: 1" not in (path / "ww3_shel.log").read_text():
        raise RuntimeError("Missing resident spectrum counter")
    return float(seconds), int(rss), peak, gpu, memory


def inspect(path: Path, standalone: bool = False) -> float:
    with Dataset(path / "ww3.field.nc") as ds:
        if len(ds["time"]) != 721:
            raise ValueError("Incomplete month")
        if standalone:
            if not np.allclose(np.diff(ds["time"][:]) * 24, 1, rtol=0, atol=1e-9):
                raise ValueError("Expected hourly output")
            for name in FIELDS:
                field = ds[name][:]
                if field.shape[-2:] != (11, 11) or not field.count() or not np.isfinite(field.compressed()).all():
                    raise ValueError(f"Invalid hindcast field {name}")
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
    parser.add_argument("--cuda", type=Path, help="Standalone ww3_cuda executable")
    parser.add_argument("--prepare", type=Path, help="WW3 grid and wind tools for standalone CUDA")
    parser.add_argument("--export", type=Path, help="MetOcean ww3_grid and ww3_ounf for CUDA output")
    parser.add_argument("--resized", action="store_true",
                        help="Run Hybrid with 8192/1024 MiB caps and XYP3 team size 256")
    parser.add_argument("--members", type=int, default=MEMBERS)
    parser.add_argument("--repeats", type=int, default=1)
    args = parser.parse_args()
    if any((args.cuda, args.prepare, args.export)) and not all((args.cuda, args.prepare, args.export)):
        parser.error("Standalone CUDA requires --cuda, --prepare and --export together")
    if not (args.hybrid or args.metocean or args.cuda) or not 1 <= args.members <= MEMBERS or args.repeats < 1:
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
    if args.resized and not args.hybrid:
        parser.error("--resized requires --hybrid")
    if args.hybrid:
        stamp = args.output / "hybrid-settings"
        settings = "8192/1024 team 256" if args.resized else "default"
        if stamp.exists() and stamp.read_text().strip() != settings:
            raise ValueError("Use a fresh directory after changing batch settings")
        if args.resized:
            if not stamp.exists() and (args.output / "results.tsv").exists():
                raise ValueError("Cannot mix existing measurements with resized batches")
            os.environ.update(WW_KOKKOS_PROP3_BATCH_MIB="8192", WW_KOKKOS_SRCE_BATCH_MIB="1024",
                              WW_KOKKOS_XYP3_TEAM="256")
        stamp.write_text(settings + "\n")
    if args.cuda:
        with DATA.with_name("results.tsv").open() as stream:
            refs = {int(row["member"]): row for row in csv.DictReader(stream, delimiter="\t")
                    if row["runtime"] == "metocean" and row["repeat"] == "1"}
        if set(refs) != set(range(1, MEMBERS + 1)):
            raise ValueError("Incomplete MetOcean reference")
        fingerprint = args.output / "ww3_cuda.sha256"
        digest = hashlib.sha256(args.cuda.read_bytes()).hexdigest()
        if fingerprint.exists() and fingerprint.read_text().strip() != digest:
            raise ValueError("Use a fresh directory for a different CUDA executable")
        fingerprint.write_text(digest + "\n")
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
                for label, directory in (("hybrid", args.hybrid), ("metocean", args.metocean),
                                         ("cuda", args.prepare)):
                    if not directory or (label, member, repeat) in done:
                        continue
                    binary = directory.resolve()
                    path = args.output / f"{label}-{member:03d}-{repeat}"
                    if path.exists():
                        path.rename(path.with_suffix(f".partial-{time.time_ns()}"))
                    write_case(member, path)
                    if label == "cuda":
                        reference = refs[member]
                        if hashlib.sha256((path / "wind.nc").read_bytes()).hexdigest() != reference["wind_sha256"]:
                            raise ValueError(f"Wind mismatch in member {member}")
                    if member == repeat == 1:
                        execute(binary / "ww3_grid", path)
                    else:
                        for name in ("mod_def.ww3", "ST4TABUHF2.bin"):
                            shutil.copyfile(args.output / f"{label}-001-1" / name, path / name)
                    execute(binary / "ww3_prnc", path)
                    pauses: list[float] = []
                    if label in ("hybrid", "cuda"):
                        solver = args.cuda.resolve() if label == "cuda" else binary / "ww3_shel"
                        while True:
                            cpu = int(sensor.read_text()) / 1000
                            temp = int(subprocess.check_output([
                                "nvidia-smi", "-i", "0", "--query-gpu=temperature.gpu",
                                "--format=csv,noheader,nounits"], timeout=4))
                            if 0 < cpu < 75 and 0 < temp < 65:
                                break
                            if not 0 < cpu < 90 or not 0 < temp < 78:
                                raise RuntimeError("Thermal stop before next trial")
                            time.sleep(2)
                        wall, rss, peak, gpu, memory = timed_gpu(solver, path, sensor, label == "cuda")
                    else:
                        wall, rss, peak = run(binary / "ww3_shel", path, sensor, pauses)
                        gpu = memory = 0
                    export = path
                    if label == "cuda":
                        if hashlib.sha256((path / "out_grd.ww3").read_bytes()).hexdigest() != reference["grid_sha256"]:
                            raise ValueError(f"Native MetOcean grid mismatch in member {member}")
                        # Keep the solver's model definition intact. MetOcean reads its own.
                        export = path / "metocean"
                        export.mkdir()
                        binary = args.export.resolve()
                        for name in ("ww3_grid.nml", "namelists.nml", "bathy.inp", "mask.inp",
                                     "ww3_ounf.nml", "out_grd.ww3"):
                            (export / name).symlink_to(Path("..") / name)
                        # The exporter uses the same static bathymetry in every window.
                        first = args.output / "cuda-001-1" / "metocean"
                        if member == repeat == 1:
                            execute(binary / "ww3_grid", export)
                        else:
                            for name in ("ww3_grid.nml", "namelists.nml", "bathy.inp", "mask.inp"):
                                if (first / name).read_bytes() != (export / name).read_bytes():
                                    raise ValueError(f"Changed Atlantic grid input {name}")
                            shutil.copyfile(first / "mod_def.ww3", export / "mod_def.ww3")
                    execute(binary / "ww3_ounf", export)
                    hs = inspect(export, label == "cuda")
                    digests = [hashlib.sha256((path / name).read_bytes()).hexdigest()
                               for name in ("out_grd.ww3", "wind.nc")]
                    writer.writerow([label, member, repeat, f"{wall:.3f}", f"{sum(pauses):.3f}",
                                     rss, peak, gpu or "", memory or "", *digests, f"{hs:.5f}"])


if __name__ == "__main__":
    main()
