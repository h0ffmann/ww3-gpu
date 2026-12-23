"""Run MetOcean OpenMP on generated cases or compare against saved grids."""
import argparse
import csv
import hashlib
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import time


def run(binary: Path, folder: Path, sensor: Path, pauses: list[float] | None = None,
        *, pause_at: float = 0, duty_cycle: bool = False) -> tuple[float, int, float]:
    env = dict(os.environ, OMP_NUM_THREADS="32", OMP_DYNAMIC="FALSE", OMP_PROC_BIND="false",
               OMP_WAIT_POLICY="PASSIVE", OMP_DISPLAY_ENV="TRUE")
    threads = 0
    intervals = []
    resumed_at = time.perf_counter()
    peak, rss = 0.0, 0
    with (folder / (binary.name + ".log")).open("w") as log:
        start = time.perf_counter()
        with subprocess.Popen([binary], cwd=folder, env=env, stdout=log,
                              stderr=subprocess.STDOUT) as proc:
            try:
                while proc.poll() is None:
                    temp = int(sensor.read_text()) / 1000
                    if not 0 < temp < (98 if duty_cycle else 90):
                        raise RuntimeError(f"Package sensor stop at {temp} C")
                    peak = max(peak, temp)
                    if pauses is not None and temp >= pause_at:
                        started = time.perf_counter()
                        proc.send_signal(signal.SIGSTOP)
                        intervals.append(time.perf_counter() - resumed_at)
                        try:
                            time.sleep(0.04)
                            while temp > 75:
                                time.sleep(0.2)
                                temp = int(sensor.read_text()) / 1000
                                if not 0 < temp < (98 if duty_cycle else 90) or time.perf_counter() - started > 60:
                                    raise RuntimeError(f"Cooling failed at {temp} C")
                        finally:
                            proc.send_signal(signal.SIGCONT)
                        pauses.append(time.perf_counter() - started)
                        resumed_at = time.perf_counter()
                    try:
                        status = Path(f"/proc/{proc.pid}/status").read_text()
                    except FileNotFoundError:
                        break
                    team = re.search(r"Threads:\s+(\d+)", status)
                    if team:
                        threads = max(threads, int(team[1]))
                    match = re.search(r"VmHWM:\s+(\d+)", status)
                    if match:
                        rss = max(rss, int(match[1]))
                    try:
                        proc.wait(timeout=0.02 if duty_cycle else 0.1 if pauses is not None else 0.4)
                    except subprocess.TimeoutExpired:
                        pass
            finally:
                if proc.poll() is None:
                    proc.kill()
            if proc.wait():
                raise RuntimeError(f"Check {log.name}")
    elapsed = time.perf_counter() - start
    intervals.append(time.perf_counter() - resumed_at)
    if duty_cycle:
        import json
        (folder / "partition-times.json").write_text(json.dumps({
            "compute_intervals_s": intervals,
            "compute_total_s": sum(intervals),
            "cooling_total_s": sum(pauses or []),
            "wall_total_s": elapsed,
            "threads": 32,
        }, indent=2) + "\n")
    if binary.name == "ww3_shel" and threads != 32:
        raise RuntimeError(f"Expected 32 live threads, saw {threads}")
    return elapsed, rss, peak


def reference_digest(hours: int) -> str:
    with Path(__file__).with_name("metocean-openmp.tsv").open() as stream:
        digests = {row["mpi_sha256"] for row in csv.DictReader(stream, delimiter="\t")
                   if int(row["hours"]) == hours}
    if len(digests) != 1:
        raise ValueError("Missing or inconsistent archived reference digests")
    return digests.pop()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("bin", "day", "week", "output"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--published-digests", action="store_true",
                        help="Use published SHA-256 values instead of local reference files")
    args = parser.parse_args()
    if len(os.sched_getaffinity(0)) != 32:
        raise RuntimeError("Expected 32 available logical CPUs")
    sensor = next(p.with_name(p.name.replace("_label", "_input"))
                  for p in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                  if p.read_text().strip() == "Package id 0")
    args.output.mkdir(parents=True, exist_ok=False)
    verdict = "digest_match" if args.published_digests else "identical"
    print("hours", "repeat", "threads", "wall_s", "sampled_rss_KiB", "package_C",
          verdict, "omp_sha256", "mpi_sha256", sep="\t", flush=True)
    for repeat in range(1, 11):
        for hours, archive in ((24, args.day), (168, args.week)):
            if hours == 24 and repeat > 3:
                continue
            folder = args.output / f"{hours}h-{repeat}"
            folder.mkdir()
            for name in ("ww3_grid.nml", "namelists.nml", "depth.inp", "mask.inp",
                         "ww3_shel.nml", "ww3_ounf.nml"):
                shutil.copyfile(archive / name, folder / name)
            if repeat == 1:
                run(args.bin.resolve() / "ww3_grid", folder, sensor)
            else:
                for name in ("mod_def.ww3", "ST4TABUHF2.bin"):
                    shutil.copyfile(args.output / f"{hours}h-1" / name, folder / name)
            wall, rss, peak = run(args.bin.resolve() / "ww3_shel", folder, sensor)
            if not re.search(r"OMP_NUM_THREADS = '32'",
                             (folder / "ww3_shel.log").read_text()):
                raise RuntimeError("Missing OpenMP runtime configuration")
            omp = (folder / "out_grd.ww3").read_bytes()
            if not omp:
                raise ValueError("Empty OpenMP grid")
            digest = hashlib.sha256(omp).hexdigest()
            if args.published_digests:
                reference = reference_digest(hours)
                matches = digest == reference
            else:
                mpi = (archive / "out_grd.ww3").read_bytes()
                if not mpi:
                    raise ValueError("Empty reference grid")
                reference = hashlib.sha256(mpi).hexdigest()
                matches = omp == mpi
            print(hours, repeat, 32, f"{wall:.3f}", rss, peak, matches, digest, reference,
                  sep="\t", flush=True)


if __name__ == "__main__":
    main()
