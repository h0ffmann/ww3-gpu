#!/usr/bin/env python3
"""Report byte parity and numeric field differences for a quarter-degree benchmark."""

import argparse
import csv
import filecmp
from itertools import combinations
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FIELDS = ROOT / "kokkos/tools/nccmp-tol/tolerances.txt"


def fields(comparator, reference, test):
    result = subprocess.run([comparator, reference, test, FIELDS], text=True, capture_output=True)
    if result.returncode not in (0, 1):
        raise SystemExit(result.stderr or result.stdout)
    stats = {}
    for line in result.stdout.splitlines():
        parts = line.split(None, 6)
        if len(parts) == 7 and parts[1].isdigit():
            stats[parts[0]] = parts[1:]
    if not stats:
        raise SystemExit(f"No common numeric fields in {reference} and {test}")
    return stats


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path, help="completed benchmark output directory")
    parser.add_argument("comparator", type=Path, help="built nccmp-tol executable")
    args = parser.parse_args()
    with (args.run / "summary.tsv").open() as source:
        rows = (line for line in source if not line.startswith("#"))
        cuda = any(row["build"] == "Kokkos CUDA resident"
                   for row in csv.DictReader(rows, delimiter="\t"))
    with (args.run / "members.tsv").open() as source:
        members = dict.fromkeys(row["member"] for row in csv.DictReader(source, delimiter="\t"))
    if not members:
        parser.error("the benchmark contains no completed members")

    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(("member", "reference", "candidate", "field", "cells", "missing in candidate",
                     "missing in reference", "max absolute difference", "RMS difference",
                     "max relative difference", "forward tolerance", "reverse tolerance",
                     "NetCDF byte match", "WW3 byte match"))
    for member in members:
        work = {
            "NOAA Fortran": args.run / f"noaa-{member}-1",
            "MetOcean Fortran": args.run / "cpu" / f"ww3-{member}",
            "Kokkos OpenMP": args.run / "cpu" / f"ww3-gpu-{member}-openmp/kokkos",
        }
        if cuda:
            work["Kokkos CUDA"] = args.run / "gpu" / f"ww3-gpu-{member}-cuda/kokkos"
        for (ref_name, ref), (test_name, test) in combinations(work.items(), 2):
            ref_nc, test_nc = ref / "ww3.field.nc", test / "ww3.field.nc"
            nc_equal = filecmp.cmp(ref_nc, test_nc, shallow=False)
            ww3_equal = filecmp.cmp(ref / "out_grd.ww3", test / "out_grd.ww3", shallow=False)
            forward = fields(args.comparator, ref_nc, test_nc)
            reverse = fields(args.comparator, test_nc, ref_nc)
            for field, (count, dropped, maximum, rms, relative, verdict) in forward.items():
                writer.writerow((member, ref_name, test_name, field, count, dropped, reverse[field][1],
                                 maximum, rms, relative, verdict, reverse[field][5], nc_equal, ww3_equal))


if __name__ == "__main__":
    main()
