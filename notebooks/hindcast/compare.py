"""Compare the complete native files and common exported arrays for each window."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import sys

import numpy as np
from netCDF4 import Dataset

FIELDS = ("dpt", "uwnd", "vwnd", "hs", "t0m1", "t01", "fp", "dir", "spr")


def compare(root: Path, members: int) -> None:
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["member", "wind_equal", "native_equal", "equal_valid_bits", "changed_fields",
                     *(f"max_abs_{name}" for name in FIELDS)])
    with (root / "results.tsv").open() as stream:
        rows = {(r["runtime"], int(r["member"])): r for r in csv.DictReader(stream, delimiter="\t")
                if int(r["repeat"]) == 1}
    for member in range(1, members + 1):
        paths = [root / f"{name}-{member:03d}-1" for name in ("hybrid", "metocean")]
        for name, path in zip(("hybrid", "metocean"), paths, strict=True):
            row = rows[name, member]
            for file, key in (("wind.nc", "wind_sha256"), ("out_grd.ww3", "grid_sha256")):
                if sha256((path / file).read_bytes()).hexdigest() != row[key]:
                    raise ValueError(f"Changed file {path / file}")
        x, y = paths
        wind = (x / "wind.nc").read_bytes() == (y / "wind.nc").read_bytes()
        native = (x / "out_grd.ww3").read_bytes() == (y / "out_grd.ww3").read_bytes()
        if not wind:
            raise ValueError(f"Member {member} used different forcing")
        changed: list[str] = []
        maxima: list[float] = []
        with Dataset(x / "ww3.field.nc") as a, Dataset(y / "ww3.field.nc") as b:
            for axis in ("time", "latitude", "longitude"):
                if a[axis].units != b[axis].units or not np.array_equal(a[axis][:], b[axis][:]):
                    raise ValueError(f"Coordinate mismatch in {member}: {axis}")
            if len(a["time"]) != 721 or not np.allclose(np.diff(a["time"][:])*24, 1, rtol=0, atol=1e-9):
                raise ValueError("Expected hourly output for exactly 30 days")
            for field in FIELDS:
                u, v = a[field][:], b[field][:]
                if u.shape != v.shape or not np.array_equal(np.ma.getmaskarray(u), np.ma.getmaskarray(v)):
                    raise ValueError(f"Field mask or shape mismatch in {member}: {field}")
                left, right = u.compressed(), v.compressed()
                if left.dtype != right.dtype or left.tobytes() != right.tobytes():
                    changed.append(field)
                maxima.append(float(np.max(np.abs(left.astype(float) - right.astype(float)))))
        writer.writerow([member, wind, native, not changed, ",".join(changed), *maxima])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--members", type=int, default=100)
    args = parser.parse_args()
    compare(args.root, args.members)
