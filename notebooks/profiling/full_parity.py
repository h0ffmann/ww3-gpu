"""Compare the 12-hour full-case outputs without re-running any model."""
import csv
import hashlib
import sys
from pathlib import Path

from netCDF4 import Dataset

FILES = ("out_grd.ww3", "ww3.field.nc")


def height_bits(path: Path) -> bytes:
    """Keep packed values, signed zeros, NaNs, missing values and scale metadata."""
    with Dataset(path) as dataset:
        dataset.set_auto_maskandscale(False)
        field = dataset.variables["hs"]
        values = field[:]
        header = (field.dimensions, values.shape, values.dtype.str,
                  [(k, field.getncattr(k)) for k in
                   ("scale_factor", "add_offset", "_FillValue", "units") if k in field.ncattrs()])
        return repr(header).encode() + b"\0" + values.tobytes()


def compare(runs: Path, cuda: Path, hybrid: Path) -> None:
    cpu = runs / "ww3-gpu-full-openmp"
    diagnostic = runs / "cuda-diagnostic-full-current-poison-on/ww3-gpu-full-cuda"
    reference = cpu / "fortran"
    candidates = [
        ("100% GPU", [cuda / str(i) for i in range(1, 4)]),
        ("Kokkos OpenMP", [cpu / label for label in ("kokkos", "kokkos-2", "kokkos-3")]),
        ("NOAA Fortran", [runs / "ww3-noaa-full"]),
        ("MetOcean MPI replay", [cuda / "replay/ww3-full"]),
        ("Kokkos Hybrid", [hybrid / "kokkos"]),
        ("Hybrid Fortran control", [hybrid / "fortran"]),
        ("Fortran diagnostic", [diagnostic / "fortran"]),
        ("Kokkos Hybrid diagnostic", [diagnostic / "kokkos"]),
    ]
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["runtime", "run", "file", "verdict", "sha256", "fortran_sha256"])
    differences = []
    for runtime, paths in candidates:
        for repeat, path in enumerate(paths, 1):
            if runtime != "100% GPU":  # CUDA reads the reference inputs directly.
                for name in ("ww3_shel.nml", "ww3_grid.nml", "depth.inp", "mask.inp"):
                    if (reference / name).read_bytes() != (path / name).read_bytes():
                        raise ValueError(f"{runtime} run {repeat} has different input {name}")
            for name in (*FILES, "hs"):
                actual, expected = [
                    height_bits(d / FILES[1]) if name == "hs" else (d / name).read_bytes()
                    for d in (path, reference)
                ]
                if not actual or not expected:
                    raise ValueError(f"Empty output for {runtime} run {repeat}, {name}")
                verdict = "identical" if actual == expected else "different"
                writer.writerow([runtime, repeat, name, verdict,
                                 hashlib.sha256(actual).hexdigest(),
                                 hashlib.sha256(expected).hexdigest()])
                if actual != expected:
                    differences.append(f"{runtime} run {repeat}, {name}")
    if differences:
        raise SystemExit("Different from OpenMP Fortran:\n" + "\n".join(differences))


if __name__ == "__main__":
    compare(Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]))
