"""Read standalone timings and independently audit archived hybrid forecasts."""
from pathlib import Path
import hashlib
import sqlite3
import statistics
import sys


def launches(db: Path) -> list[tuple[str, int]]:
    with sqlite3.connect(db.resolve().as_uri() + "?mode=ro", uri=True) as con:
        rows = con.execute("""
            SELECT s.value, k.end - k.start FROM CUPTI_ACTIVITY_KIND_KERNEL k
            LEFT JOIN StringIds s ON k.demangledName = s.id ORDER BY k.start
        """).fetchall()
    if not rows or any(not name for name, _ in rows):
        raise ValueError(f"Missing kernel names in {db}")
    return rows


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def report(raw: Path, traces: Path, day: Path, week: Path) -> None:
    print("source,repeat,host_us_per_call,device_us_per_kernel")
    for variant in ("F", "K"):
        host, device = [], []
        for repeat in range(1, 4):
            stem = raw / f"{variant}-{repeat}"
            rows = launches(stem.with_suffix(".sqlite"))
            if len(rows) != 23 or any("set_iobpa_pdlib" not in n.lower() for n, _ in rows):
                raise ValueError(f"Unexpected launches in {stem}")
            host.append(float(stem.with_suffix(".us").read_text()))
            device.append(statistics.mean(ns for _, ns in rows[3:]) / 1000)
            print(variant, repeat, host[-1], device[-1], sep=",")
        print(variant, "median", statistics.median(host), statistics.median(device), sep=",")

    for horizon, root, hours, count in (("24h", day, 24, 3), ("7d", week, 168, 10)):
        flags = (raw / f"F-{horizon}.bin").read_bytes()
        if len(flags) != 9881 or flags != (raw / f"K-{horizon}.bin").read_bytes():
            raise ValueError(f"{horizon} generated flag bytes differ or are incomplete")
        print(horizon, "F/K identical, nonzero flags", sum(bool(v) for v in flags),
              "SHA256", hashlib.sha256(flags).hexdigest())
        for repeat in range(1, 4):
            rows = launches(traces / f"wall-{horizon}-{repeat}" / "trace.sqlite")
            print(horizon, repeat, "launches", len(rows), "IOBPA",
                  sum("iobpa" in name.lower() for name, _ in rows))
        case = f"quarter-degree-{hours}h"
        cuda = root / "gpu" / f"ww3-gpu-{case}-cuda"
        print(horizon, "mask SHA256", digest(cuda / "kokkos/mask.inp"))
        reference = (cuda / "fortran/out_grd.ww3").read_bytes()
        if not reference:
            raise ValueError("Empty Fortran output")
        print(horizon, "Fortran SHA256", hashlib.sha256(reference).hexdigest())
        for repeat in range(1, 4):
            output = traces / f"wall-{horizon}-{repeat}" / "out_grd.ww3"
            if output.read_bytes() != reference:
                raise ValueError(f"Profile differs from Fortran: {output}")
            print(horizon, "profile", repeat, "identical")
        paths = [root / "gpu" / f"ww3-{prefix}{case}" for prefix in ("noaa-", "")]
        for i in range(1, count + 1):
            paths.append(cuda / ("kokkos" if i == 1 else f"kokkos-{i}"))
        metocean = paths[1]
        for path in paths:
            data = (path / "out_grd.ww3").read_bytes()
            if not data or (path != metocean and data != reference):
                raise ValueError(f"Missing or inconsistent grid: {path}")
            print(horizon, path.name, len(data), "identical" if data == reference else "different")


if __name__ == "__main__":
    report(*(Path(arg) for arg in sys.argv[1:]))
