#!/usr/bin/env python3
"""Compare WW3 runtimes on a quarter-degree sample grid."""

import argparse
import csv
from datetime import datetime, timedelta
import filecmp
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
NOAA = "https://github.com/NOAA-EMC/WW3.git"
SWITCH = "switch_lab_shrd"


def run(*args, cwd=ROOT, env=None, stdout=None):
    stderr = subprocess.STDOUT if stdout is not None else None
    subprocess.run(args, cwd=cwd, env=env, stdout=stdout, stderr=stderr, check=True)


def revision(tree):
    return subprocess.check_output(
        ["git", "-C", tree, "rev-parse", "HEAD"], text=True
    ).strip()


def make_case(case, nx, ny, wind, hours=6):
    case.mkdir()
    for namelist in (ROOT / "examples/01-fetch-limited-growth").glob("*.nml"):
        shutil.copy2(namelist, case)
    grid = case / "ww3_grid.nml"
    text = grid.read_text().replace("'CART'", "'SPHE'")
    text = text.replace("FETCH CHANNEL 20KM", "FETCH CHANNEL 0.25 DEG")
    text = re.sub(r"(RECT%S[XY]\s*=\s*)20000\.", r"\g<1>0.25", text)
    for axis, size in (("X", nx), ("Y", ny)):
        text = re.sub(rf"(RECT%N{axis}\s*=\s*)\d+", rf"\g<1>{size}", text)
    grid.write_text(text)
    shel = case / "ww3_shel.nml"
    stop = datetime(2020, 1, 1) + timedelta(hours=hours)
    text = shel.read_text().replace("20200103 000000", stop.strftime("%Y%m%d %H%M%S"))
    text = re.sub(r"(HOMOG_INPUT\(1\)%VALUE1\s*=\s*)10\.", rf"\g<1>{wind:.6f}", text)
    shel.write_text(text)
    (case / "depth.inp").write_text((" ".join(["250"] * nx) + "\n") * ny)
    (case / "mask.inp").write_text(("0 " + " ".join(["1"] * (nx - 1)) + "\n") * ny)


def build_noaa(output, ref, jobs, switch):
    source = output / "noaa-source"
    run("git", "init", "-q", source)
    run("git", "-C", source, "fetch", "--depth=1", "--", NOAA, ref)
    run("git", "-C", source, "checkout", "-q", "--detach", "FETCH_HEAD")
    build = output / "noaa-build"
    shell = ("nix", "develop", "./picasso/labs/pratico#ww3", "--command")
    with (output / "noaa-build.log").open("w") as log:
        run(*shell, "cmake", "-S", source, "-B", build,
            f"-DSWITCH={ROOT / 'switches' / switch}", "-DCMAKE_BUILD_TYPE=Release", stdout=log)
        run(*shell, "cmake", "--build", build, "-j", str(jobs),
            "--target", "ww3_grid", "ww3_shel", "ww3_ounf", stdout=log)

    return revision(source), build / "bin"


def noaa_runs(output, case, bin_dir, repeats, env):
    times = []
    for repeat in range(1, repeats + 1):
        work = output / f"noaa-{case.name}-{repeat}"
        shutil.copytree(case, work)
        with (work / "grid.log").open("w") as log:
            run(bin_dir / "ww3_grid", cwd=work, env=env, stdout=log)
        with (work / "shel.log").open("w") as log:
            start = time.perf_counter()
            run(bin_dir / "ww3_shel", cwd=work, env=env, stdout=log)
            elapsed = time.perf_counter() - start
        if "End of program" not in (work / "shel.log").read_text():
            raise SystemExit(f"NOAA model did not finish. See {work / 'shel.log'}")
        with (work / "ounf.log").open("w") as log:
            run(bin_dir / "ww3_ounf", cwd=work, env=env, stdout=log)
        if not filecmp.cmp(output / f"noaa-{case.name}-1/out_grd.ww3", work / "out_grd.ww3", shallow=False):
            raise SystemExit(f"NOAA repeat {repeat} produced different grid output")
        times.append(elapsed)
    return times


def kokkos_runs(output, case, device, repeats, env):
    runs = output / device
    run("bash", "scripts/ww3-gpu.sh", "--ww3-gpu", "--case", case,
        f"--{device}", "--kokkos", "resident", "--repeat", str(repeats),
        env={**env, "WW3GPU_RUNS": str(runs)})
    backend = {"cpu": "openmp", "gpu": "cuda"}[device]
    perf = runs / f"ww3-gpu-{case.name}-{backend}" / "perf.tsv"
    with perf.open() as stream:
        return dict(csv.reader(stream, delimiter="\t"))


def metocean_runs(output, case, repeats, switch, ranks, env):
    timings = []
    for index in range(repeats):
        runs = output / "metocean" / str(index + 1)
        run("bash", "scripts/ww3-gpu.sh", "--ww3", "--cpu", "--case", case,
            env={**env, "WW3GPU_RUNS": str(runs), "WW3GPU_SWITCH": switch,
                 **({"WW3GPU_MPI_RANKS": str(ranks)} if switch == "switch_lab_mpi" else {})})
        work = runs / f"ww3-{case.name}"
        grid = work / "out_grd.ww3"
        if index == 0:
            reference = grid
        elif not filecmp.cmp(reference, grid, shallow=False):
            raise SystemExit(f"MetOcean repeat {index + 1} produced different grid output")
        timings.append(float((work / "ww3_shel.wall").read_text()))
    return timings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--noaa-ref", default="refs/heads/develop", help="NOAA branch, tag or commit")
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--threads", type=int,
                        help="Kokkos host threads and, with --parallel, Fortran workers")
    parser.add_argument("--parallel", action="store_true",
                        help="run NOAA with OpenMP and MetOcean with MPI on the available CPUs")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--hours", type=int, default=6, help="simulated hours per member (default: 6)")
    parser.add_argument("--seven-day", dest="hours", action="store_const", const=7 * 24,
                        help="simulate seven days per member (overrides preceding --hours)")
    parser.add_argument("--grid", type=int, nargs=2, metavar=("NX", "NY"), default=(61, 5))
    parser.add_argument("--members", type=int, default=1,
                        help="independent wind members, evenly spaced from 8 to 12 m/s")
    parser.add_argument("--cpu-only", action="store_true")
    parser.add_argument("--runtime", action="append", choices=("noaa", "metocean", "openmp", "cuda"),
                        help="time the selected runtime, repeat to select several (default: all)")
    parser.add_argument("--fortran-reference", choices=("noaa", "metocean"),
                        help="time the selected Fortran build and resident CUDA only")
    args = parser.parse_args()
    if args.fortran_reference and (args.cpu_only or args.runtime):
        parser.error("--fortran-reference selects both runtimes and cannot be combined with runtime flags")
    if args.cpu_only and args.runtime and "cuda" in args.runtime:
        parser.error("--cpu-only cannot be combined with --runtime cuda")
    selected = set(args.runtime or ("noaa", "metocean", "openmp", "cuda"))
    if args.fortran_reference:
        selected = {args.fortran_reference, "cuda"}
    if args.cpu_only:
        selected.discard("cuda")
    threads = args.threads
    if threads is None:
        threads = len(os.sched_getaffinity(0)) if args.parallel else 4
    if not (3 <= args.runs <= 99 and threads > 0 and args.jobs > 0):
        parser.error("use 3–99 runs and positive thread and job counts")

    if args.hours < 1:
        parser.error("use a positive number of simulated hours")

    nx, ny = args.grid
    if not (5 <= nx <= 721 and 5 <= ny <= 121 and args.members > 0):
        parser.error("use 5–721 columns, 5–121 rows and a positive member count")

    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="quarter-degree-", dir=build))
    print(f"Benchmark output: {output}", flush=True)
    cases = []
    for member in range(args.members):
        wind = 10.0 if args.members == 1 else 8.0 + 4.0 * member / (args.members - 1)
        suffix = "" if args.members == 1 else f"-{member + 1:03d}"
        case = output / f"quarter-degree-{args.hours}h{suffix}"
        make_case(case, nx, ny, wind, args.hours)
        cases.append((case, wind))

    env = {key: value for key, value in os.environ.items()
           if not key.startswith(("WW3GPU_", "WW_KOKKOS_", "KOKKOS_NUM_THREADS"))}
    noaa_switch = "switch_lab_ompg" if args.parallel else SWITCH
    metocean_switch = "switch_lab_mpi" if args.parallel else SWITCH
    ranks = threads if args.parallel else 1
    env.update(WW3GPU_SWITCH=SWITCH, WW3GPU_PERF_REF_SWITCH=metocean_switch,
               OMP_NUM_THREADS=str(threads), OMP_DYNAMIC="FALSE",
               OMP_PROC_BIND="false", JOBS=str(args.jobs))
    if args.fortran_reference == "noaa":
        env["WW3GPU_TIMING_NO_METOCEAN"] = "1"
    if args.parallel:
        env["WW3GPU_PERF_REF_MPI_RANKS"] = str(ranks)
        env["WW3GPU_MPI_HWTHREADS"] = "1"
    load_start = os.getloadavg()[0]
    summary = output / "summary.tsv"
    columns = ("build", "source revision", "median s", "runs s")
    series = {}

    def timing_row(name, rev, values):
        return (name, rev, f"{statistics.median(values):.3f}",
                " ".join(f"{value:.3f}" for value in values))

    with (output / "members.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(("member", "wind m/s", *columns))

        def record(case, wind, name, rev, values):
            series.setdefault((name, rev), []).append(values)
            writer.writerow((case.name, f"{wind:.6f}", *timing_row(name, rev, values)))
            stream.flush()

        if "noaa" in selected:
            noaa_rev, noaa_bin = build_noaa(output, args.noaa_ref, args.jobs, noaa_switch)
            for case, wind in cases:
                times = noaa_runs(output, case, noaa_bin, args.runs, env)
                record(case, wind, "NOAA Fortran", noaa_rev, times)
        if "metocean" in selected and "openmp" not in selected and not args.fortran_reference:
            metocean_rev = revision(ROOT / "WW3-metocean-7.14")
            for case, wind in cases:
                times = metocean_runs(output, case, args.runs, metocean_switch, ranks, env)
                record(case, wind, "MetOcean Fortran", metocean_rev, times)
        if "openmp" in selected:
            for case, wind in cases:
                cpu = kokkos_runs(output, case, "cpu", args.runs, env)
                if "metocean" in selected:
                    record(case, wind, "MetOcean Fortran", cpu["perf_ref_commit"],
                           list(map(float, cpu["ww3_s"].split())))
                record(case, wind, "Kokkos OpenMP resident", cpu["ww3_commit"],
                       list(map(float, cpu["ww3gpu_s"].split())))
        if "cuda" in selected:
            for case, wind in cases:
                gpu = kokkos_runs(output, case, "gpu", args.runs, env)
                if args.fortran_reference == "metocean":
                    record(case, wind, "MetOcean Fortran", gpu["perf_ref_commit"],
                           list(map(float, gpu["ww3_s"].split())))
                record(case, wind, "Kokkos CUDA resident", gpu["ww3_commit"],
                       list(map(float, gpu["ww3gpu_s"].split())))

    with summary.open("w") as stream:
        stream.write(f"# ww3-gpu: {revision(ROOT)}\n")
        stream.write(f"# grid: {nx} x {ny} at 0.25 degrees; {args.hours} hours; members: {args.members}\n")
        noaa_threads = threads if args.parallel else 1
        stream.write(f"# NOAA: {noaa_switch}, {noaa_threads} threads\n")
        stream.write(f"# MetOcean: {metocean_switch}, {ranks} ranks\n")
        stream.write(f"# Kokkos: {SWITCH}, {threads} host threads\n")
        stream.write(f"# 1-minute load before benchmark: {load_start:.2f}\n")
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(columns)
        for (name, rev), results in series.items():
            totals = [sum(repeat) for repeat in zip(*results, strict=True)]
            writer.writerow(timing_row(name, rev, totals))
        stream.write(f"# 1-minute load after benchmark: {os.getloadavg()[0]:.2f}\n")
    print(summary.read_text(), end="")
    print(f"Ensemble wall times: {summary}. Per-member times: {output / 'members.tsv'}.")


if __name__ == "__main__":
    main()
