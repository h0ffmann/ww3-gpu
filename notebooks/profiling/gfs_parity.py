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


def heights(path: Path, hours: int) -> bytes:
    frames = records((path / "out_grd.ww3").read_bytes())
    if len(frames) != 1 + 3 * (hours + 1) or any(len(frame) != 9204 * 4 for frame in frames[3::3]):
        raise ValueError(f"Expected {hours + 1} complete HS frames in {path}")
    return b"".join(frames[3::3])


def check(root: Path, hours: int) -> None:
    if hours not in (12, 168):
        raise ValueError("Expected the 12 h or 168 h archive")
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
        # The independent MetOcean repeat and paired controls are 12 h only.
        if hours == 168 and key == "mos-repeat":
            continue
        path = root / key
        for name in FILES:
            compare(name, (path / name).read_bytes(), (reference / name).read_bytes())
        compare("HS", heights(path, hours), heights(reference, hours))
        exported = path if key == "mos-repeat" else root / "exports" / key
        for name in FILES[1:]:
            compare("export/" + name, (exported / name).read_bytes(), (reference / name).read_bytes())
        if hours == 12 and key in ("hybrid", "omp"):
            for name in FILES:
                compare("control/" + name, (path / name).read_bytes(),
                        (root / (key + "-control") / name).read_bytes())
    if failures:
        raise SystemExit("Differences found:\n" + "\n".join(failures))


if __name__ == "__main__":
    check(Path(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 12)
