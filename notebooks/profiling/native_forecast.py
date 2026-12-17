"""Replay the two saved structured cases. Never write inside the input archives."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import shutil
import signal
import sqlite3
import statistics
import subprocess
import sys
import time

INPUTS = ("mod_def.ww3", "ww3_shel.nml", "ST4TABUHF2.bin", "namelists.nml", "depth.inp", "mask.inp")
PARTS = ("SRCE", "XYP3", "KTP3", "OUTG", "IOPE", "UPDV", "CPRT")
KERNELS = ("native_prop::xyp3(", "native_prop::scatter(", "native_prop::ktp3(",
           "native_srce<", "native_outg(")


def sensors(package: Path) -> tuple[float, int, int]:
    metrics = subprocess.check_output(
        ["nvidia-smi", "-i", "0", "--query-gpu=temperature.gpu,memory.used",
         "--format=csv,noheader,nounits"], text=True, timeout=5)
    gpu, memory = map(int, metrics.split(","))
    return int(package.read_text()) / 1000, gpu, memory


def replay(exe: Path, source: Path, dest: Path, profile: bool) -> None:
    if len(os.sched_getaffinity(0)) != 32:
        raise RuntimeError("This workstation comparison expects 32 logical CPUs")
    package = next(p.with_name(p.name.replace("_label", "_input"))
                   for p in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                   if p.read_text().strip() == "Package id 0")
    cpu, gpu, _ = sensors(package)
    if not (0 < cpu < 75 and 0 < gpu < 72):
        raise RuntimeError("Check package and GPU temperatures before starting")
    dest.mkdir()
    for name in INPUTS:
        shutil.copyfile(source / name, dest / name)
    env = {k: v for k, v in os.environ.items() if not k.startswith("WW_KOKKOS_")}
    env.update(CUDA_VISIBLE_DEVICES="0", OMP_NUM_THREADS="32", OMP_DYNAMIC="FALSE",
               OMP_PROC_BIND="false", WW_KOKKOS_ALL="0", WW_KOKKOS_VA_POISON="1",
               WW_KOKKOS_VA_COUNT="1")
    env.update({"WW_KOKKOS_" + key: "1" for key in PARTS})
    cmd = (["nsys", "profile", "--trace=cuda,nvtx", "--sample=none", "--cpuctxsw=none",
            "--export=sqlite", "-o", "trace"] if profile
           else ["/usr/bin/time", "-f", "%e %M", "-o", "usage"])
    with (dest / "log").open("w") as log, (dest / "telemetry.csv").open("w") as samples:
        start = time.monotonic()
        proc = subprocess.Popen([*cmd, str(exe)], cwd=dest, env=env, start_new_session=True,
                                stdout=log, stderr=subprocess.STDOUT)
        try:
            while proc.poll() is None:
                try:
                    proc.wait(timeout=0.35)
                except subprocess.TimeoutExpired:
                    cpu, gpu, memory = sensors(package)
                    print(time.monotonic() - start, cpu, gpu, memory, sep=",", file=samples)
                    if not (0 < cpu < 90 and 0 < gpu < 78):
                        raise RuntimeError("Thermal stop or failed sensor")
        finally:
            if proc.poll() is None:
                os.killpg(proc.pid, signal.SIGTERM)
                proc.wait()
        if proc.returncode:
            raise RuntimeError(f"Forecast failed. See {dest / 'log'}")


def check_profile(path: Path) -> None:
    with sqlite3.connect(path.resolve().as_uri() + "?mode=ro", uri=True) as db:
        rows = db.execute("""SELECT value, count(*), sum(end-start) FROM CUPTI_ACTIVITY_KIND_KERNEL
                             JOIN StringIds ON id=demangledName GROUP BY value""").fetchall()
        copies = db.execute("""SELECT copyKind, sum(bytes) FROM CUPTI_ACTIVITY_KIND_MEMCPY
                               GROUP BY copyKind ORDER BY copyKind""").fetchall()
    for kernel in KERNELS:
        calls = sum(n for name, n, _ in rows if kernel in name)
        if not calls:
            raise RuntimeError(f"No {kernel} launch in {path}")
        print(path.parent.name, kernel, calls, file=sys.stderr)
    print(path.parent.name, "total launches", sum(r[1] for r in rows),
          "copy kind and bytes", copies, file=sys.stderr)


def audit(exe: Path, archive: Path, output: Path, hours: int, repeats: int, read_only: bool) -> None:
    horizon = "24h" if hours == 24 else "7d"
    case = f"quarter-degree-{hours}h"
    base = archive / "gpu" / f"ww3-gpu-{case}-cuda"
    if (archive / "ww3_grid.nml").is_file():
        # Fresh cases have no private reference archive. Compare a digest only.
        with Path(__file__).with_name("native-rtx4090.tsv").open() as stream:
            expected = {row["grid_sha256"] for row in csv.DictReader(stream, delimiter="\t")
                        if row["horizon"] == horizon}
        if len(expected) != 1:
            raise ValueError("Missing or inconsistent published grid hashes")
        print(horizon, "published SHA-256 comparison only", file=sys.stderr)
        measure(exe, archive, output, horizon, repeats, read_only, None, expected.pop())
        return
    reference = (base / "fortran/out_grd.ww3").read_bytes()
    if not reference:
        raise ValueError("Empty reference")
    roots = [base]
    if hours == 24:
        roots.append(archive / "cpu" / f"ww3-gpu-{case}-openmp")
    folders = [archive / "gpu" / f"ww3-noaa-{case}"]
    for root in roots:
        folders.append(root / "kokkos")
        folders.extend(root / f"kokkos-{i}" for i in range(2, repeats + 1))
    for folder in folders:
        if (folder / "out_grd.ww3").read_bytes() != reference:
            raise ValueError(f"Reference mismatch in {folder}")
    metocean = (archive / "gpu" / f"ww3-{case}/out_grd.ww3").read_bytes()
    if not metocean:
        raise ValueError("Empty MetOcean file")
    print(horizon, "MetOcean identical", metocean == reference, file=sys.stderr)
    measure(exe, base / "kokkos", output, horizon, repeats, read_only, reference,
            hashlib.sha256(reference).hexdigest())


def measure(exe: Path, source: Path, output: Path, horizon: str, repeats: int,
            read_only: bool, reference: bytes | None, digest: str) -> None:
    times = []
    for i in range(-1, repeats):
        profile = i == -1
        dest = output / (f"full-{horizon}-0" if profile else f"timed-{horizon}-{i}")
        if not read_only:
            replay(exe, source, dest, profile)
        for name in INPUTS:
            if (dest / name).read_bytes() != (source / name).read_bytes():
                raise ValueError(f"Changed input {name} in {dest}")
        data = (dest / "out_grd.ww3").read_bytes()
        if hashlib.sha256(data).hexdigest() != digest or (reference is not None and data != reference):
            raise ValueError(f"Byte mismatch at {dest}")
        log = (dest / "log").read_text()
        if not all(line in log.splitlines() for line in (
            "ww_kokkos: VA host-to-device copies: 1", "ww_kokkos: VA device-to-host copies: 0",
            "ww_kokkos: VA partial host reads: 0", "ww_kokkos: VA partial host writes: 0")):
            raise ValueError(f"Review spectrum transfers at {dest}")
        if profile:
            check_profile(dest / "trace.sqlite")
            continue
        seconds, rss = (dest / "usage").read_text().split()
        times.append(float(seconds))
        with (dest / "telemetry.csv").open() as f:
            rows = list(csv.reader(f))
        peaks = [max(float(row[j]) for row in rows) for j in (1, 2, 3)]
        print(horizon, i + 1, seconds, rss, *peaks, hashlib.sha256(data).hexdigest(), sep="\t")
    print(horizon, "median seconds", statistics.median(times), file=sys.stderr)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("executable", "day", "week", "output"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--read-only", action="store_true", help="audit existing runs without launching")
    args = parser.parse_args()
    if not args.read_only:
        args.output.mkdir(parents=True, exist_ok=False)
    print("horizon\trepeat\twall_s\tmax_rss_KiB\tpackage_C\tgpu_C\tdevice_used_MiB\tgrid_sha256")
    for length, root, runs in [(24, args.day, 3), (168, args.week, 10)]:
        audit(args.executable.resolve(), root, args.output, length, runs, args.read_only)
