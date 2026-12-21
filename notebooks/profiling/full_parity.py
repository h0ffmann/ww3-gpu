"""Compare the 12-hour full-case outputs without re-running any model."""
import csv
import hashlib
import sys
from filecmp import cmp
from pathlib import Path

FILES = ("out_grd.ww3", "ww3.field.nc")


def compare(runs: Path, cuda: Path) -> None:
    cpu = runs / "ww3-gpu-full-openmp"
    diagnostic = runs / "cuda-diagnostic-full-current-poison-on/ww3-gpu-full-cuda"
    reference = cpu / "fortran"
    candidates = [
        ("100% GPU", [cuda / str(i) for i in range(1, 4)]),
        ("Kokkos OpenMP", [cpu / label for label in ("kokkos", "kokkos-2", "kokkos-3")]),
        ("NOAA Fortran", [runs / "ww3-noaa-full"]),
        ("MetOcean Fortran", [runs / "ww3-full"]),
        ("Kokkos Hybrid", [runs / "ww3-gpu-full-cuda/kokkos"]),
        ("Fortran diagnostic", [diagnostic / "fortran"]),
        ("Kokkos Hybrid diagnostic", [diagnostic / "kokkos"]),
    ]
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["runtime", "run", "file", "verdict", "sha256", "fortran_sha256"])
    failed = False
    for runtime, paths in candidates:
        for repeat, path in enumerate(paths, 1):
            for name in FILES:
                left, right = reference / name, path / name
                hashes = [hashlib.sha256(f.read_bytes()).hexdigest()
                          if f.is_file() and f.stat().st_size else "" for f in (right, left)]
                verdict = "unavailable"
                if all(hashes):
                    verdict = "identical" if cmp(left, right, shallow=False) else "different"
                writer.writerow([runtime, repeat, name, verdict, *hashes])
                if runtime == "100% GPU" and verdict != "identical":
                    failed = True
    if failed:
        raise SystemExit("The standalone full-case output parity check failed.")


if __name__ == "__main__":
    compare(Path(sys.argv[1]), Path(sys.argv[2]))
