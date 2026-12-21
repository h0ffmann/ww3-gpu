"""Measure the missing CPU arms against the archived seven-day quarter-degree grid."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil

from metocean_openmp import run


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("noaa", "kokkos", "case", "reference", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    if len(os.sched_getaffinity(0)) != 32:
        raise RuntimeError("Expected 32 available logical CPUs")
    sensor = next(p.with_name(p.name.replace("_label", "_input"))
                  for p in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                  if p.read_text().strip() == "Package id 0")
    args.output.mkdir(parents=True, exist_ok=False)
    reference = args.reference.read_bytes()
    if not reference:
        raise ValueError("Empty reference")
    print("runtime\trepeat\tthreads\twall_s\tsampled_rss_KiB\tpackage_C\tidentical\tgrid_sha256\tcooling_s", flush=True)
    for repeat in range(1, 11):
        for label, binary in (("NOAA Fortran", args.noaa), ("Kokkos OpenMP resident", args.kokkos)):
            for key in list(os.environ):
                if key.startswith("WW_KOKKOS_"):
                    del os.environ[key]
            folder = args.output / f"{label.split()[0]}-{repeat}"
            shutil.copytree(args.case, folder)
            if repeat == 1:
                run(binary.resolve() / "ww3_grid", folder, sensor)
            else:
                for name in ("mod_def.ww3", "ST4TABUHF2.bin"):
                    shutil.copyfile(args.output / f"{label.split()[0]}-1" / name, folder / name)
            if label.startswith("Kokkos"):
                os.environ["WW_KOKKOS_ALL"] = "0"
                for key in ("SRCE", "XYP3", "KTP3", "OUTG", "IOPE", "UPDV", "CPRT", "VA_POISON"):
                    os.environ[f"WW_KOKKOS_{key}"] = "1"
            pauses: list[float] = []
            wall, rss, peak = run(binary.resolve() / "ww3_shel", folder, sensor, pauses)
            data = (folder / "out_grd.ww3").read_bytes()
            print(label, repeat, 32, f"{wall:.3f}", rss, peak, data == reference,
                  hashlib.sha256(data).hexdigest(), f"{sum(pauses):.3f}", sep="\t", flush=True)
            if data != reference:
                raise ValueError(f"Native grid differs in {folder}")


if __name__ == "__main__":
    main()
