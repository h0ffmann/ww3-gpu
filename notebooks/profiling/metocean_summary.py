"""Render the saved 32-thread MetOcean comparison without starting WW3."""
import csv
from pathlib import Path
from statistics import median

HERE = Path(__file__).resolve().parent


def show_metocean(hours: int) -> None:
    archive, expected = {24: ("local-24h-32vcpu", 3), 168: ("local-seven-day", 10)}[hours]
    reference = HERE.parent / "executed" / archive / "summary.tsv"
    with reference.open() as stream:
        table = csv.DictReader((s for s in stream if not s.startswith("#")), delimiter="\t")
        mpi = next(row for row in table if row["build"] == "MetOcean Fortran")
    if mpi["source revision"] != "92e2cf66":
        raise ValueError("Unexpected MPI baseline")
    with (HERE / "metocean-openmp.tsv").open() as stream:
        runs = [row for row in csv.DictReader(stream, delimiter="\t") if int(row["hours"]) == hours]
    if [int(r["repeat"]) for r in runs] != list(range(1, len(runs) + 1)) or not runs:
        raise ValueError("Missing or unordered OpenMP repeats")
    if any(r["threads"] != "32" for r in runs) or len({r["mpi_sha256"] for r in runs}) != 1:
        raise ValueError("Thread count or MPI reference changed")
    elapsed = [float(r["wall_s"]) for r in runs]
    matches = sum(r["identical"] == "True" and r["omp_sha256"] == r["mpi_sha256"] for r in runs)
    print(f"MetOcean 7.14 | {hours} h | 241 × 41 | i9-14900")
    print("Mode                  Runs   Median wall time")
    print(f"MPI      32 ranks     {len(mpi['runs s'].split()):4}   {float(mpi['median s']):9.3f} s")
    print(f"OpenMP   32 threads   {len(runs):4}   {median(elapsed):9.3f} s")
    print("OpenMP seconds:", ", ".join(r["wall_s"] for r in runs))
    print(f"Exact out_grd.ww3 matches against saved MPI: {matches}/{len(runs)}")
    print("MPI SHA-256:", runs[0]["mpi_sha256"])
    print("Distinct OpenMP hashes:", len({r["omp_sha256"] for r in runs}))
    print("Peak sampled process RSS (MiB):", round(max(int(r["sampled_rss_KiB"]) for r in runs) / 1024, 1))
    print("Peak sampled CPU package (°C):", max(float(r["package_C"]) for r in runs))
    if len(runs) != expected:
        print(f"Interim result. Planned OpenMP repeats: {expected}")
