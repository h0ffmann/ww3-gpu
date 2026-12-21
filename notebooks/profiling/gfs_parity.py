"""Strict, offline GFS checks on the published files. Exit nonzero on any difference."""
import csv
from hashlib import sha256
from pathlib import Path
import sys

from metocean_export import records

NAMES = {
    "mos-repeat": "MetOcean 7.14 OpenMP",
    "noaa": "NOAA OpenMP",
    "omp": "Kokkos OpenMP",
    "hybrid": "Kokkos Hybrid",
    "cuda": "100% GPU",
}
FILES = ("wind.ww3", "out_grd.ww3", "ww3.field.nc")


def heights(path: Path) -> bytes:
    frames = records((path / "out_grd.ww3").read_bytes())
    if len(frames) != 40 or any(len(frame) != 9204 * 4 for frame in frames[3::3]):
        raise ValueError(f"Expected 13 complete HS frames in {path}")
    return b"".join(frames[3::3])


def check(root: Path) -> None:
    reference = root / "mos"
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["runtime", "check", "verdict", "sha256", "reference_sha256", "different_values"])
    failures = []

    def compare(label: str, left: bytes, right: bytes) -> None:
        if not left or not right:
            raise ValueError(f"Missing output for {label}")
        different = left != right
        count = "n/a"
        if label == "HS":
            count = str(sum(left[i:i+4] != right[i:i+4] for i in range(0, len(right), 4)))
        writer.writerow([runtime, label, "different" if different else "identical",
                         sha256(left).hexdigest(), sha256(right).hexdigest(), count])
        if different:
            failures.append(f"{runtime}: {label}")

    for key, runtime in NAMES.items():
        path = root / key
        for name in FILES:
            compare(name, (path / name).read_bytes(), (reference / name).read_bytes())
        compare("HS", heights(path), heights(reference))
        exported = path if key == "mos-repeat" else root / "exports" / key
        for name in FILES[1:]:
            compare("export/" + name, (exported / name).read_bytes(), (reference / name).read_bytes())
        if key in ("hybrid", "omp"):
            for name in FILES:
                compare("control/" + name, (path / name).read_bytes(),
                        (root / (key + "-control") / name).read_bytes())
    if failures:
        raise SystemExit("Differences found:\n" + "\n".join(failures))


if __name__ == "__main__":
    check(Path(sys.argv[1]))
