"""Export a HS-only NOAA-format grid with the MetOcean 7.14 OpenMP tools."""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

WORD = struct.Struct(">I")
INPUTS = ("depth.inp", "mask.inp", "namelists.nml", "ww3_grid.nml", "ww3_ounf.nml")


def records(grid: bytes) -> list[bytes]:
    """Read big-endian sequential records, checking both record markers."""
    result = []
    offset = 0
    while offset < len(grid):
        size, = WORD.unpack_from(grid, offset)
        start = offset + WORD.size
        end = start + size
        if WORD.unpack_from(grid, end) != (size,):
            raise ValueError(f"Invalid record at offset {offset}")
        result.append(grid[start:end])
        offset = end + WORD.size
    return result


def export(source: Path, destination: Path, bin_dir: Path) -> None:
    # W3ODATMD NGRPP at cd057c92:331 and 7b9081da:324.
    # W3IOGOMD at 7b9081da:2902,3015 writes the header and TIME, FLOGRD.
    parts = records((source / "out_grd.ww3").read_bytes())
    if len(parts) not in (40, 76, 508) or len(parts[0]) != 98 or struct.unpack_from(">5I", parts[0], 70) != (
        10, 20, 9204, 120, 80
    ):
        raise ValueError("Expected the 20-slot full-case grid")
    parts[0] = parts[0][:74] + WORD.pack(25) + parts[0][78:]
    for i in range(1, len(parts), 3):
        flags, mask, heights = parts[i:i + 3]
        if (flags[8:] != WORD.pack(0) + WORD.pack(1) + bytes(198 * 4)
                or len(mask) != 9600 * 4 or len(heights) != 9204 * 4):
            raise ValueError("Expected one HS field per frame")
        # FLOGRD has ten groups per slot. Extra MetOcean slots are inactive.
        parts[i] = flags + bytes(5 * 10 * 4)
    destination.mkdir(parents=True, exist_ok=False)
    for name in INPUTS:
        shutil.copyfile(source / name, destination / name)
    with (destination / "out_grd.ww3").open("xb") as out:
        for part in parts:
            marker = WORD.pack(len(part))
            out.write(marker + part + marker)
    for name in ("ww3_grid", "ww3_ounf"):
        with (destination / (name + ".log")).open("w") as log:
            subprocess.run([bin_dir.resolve() / name], cwd=destination, check=True,
                           env=dict(os.environ, OMP_NUM_THREADS="32"),
                           stdout=log, stderr=subprocess.STDOUT)


if __name__ == "__main__":
    export(Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]))
