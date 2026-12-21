"""Reproduce the GFS runs with prebuilt OpenMP and CUDA executables."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

from metocean_export import export

BUILD = Path(__file__).resolve().parents[2] / "build"
BINS = {
    "mos": BUILD / "mos-omp/build/bin",
    "noaa": BUILD / "ww3-noaa/ww3/bin",
    "hybrid": BUILD / "ww3-gpu-cuda/ww3/bin",
    "omp": BUILD / "ww3-gpu-openmp/ww3/bin",
}
PARTS = ("SRCE", "XYP3", "KTP3", "OUTG", "IOPE", "UPDV", "CPRT")
OUTPUTS = ("out_grd.ww3", "ww3.field.nc")


def run(root: Path, key: str, repeat: int = 0) -> None:
    path = root / key if not repeat else root / "timed" / key / str(repeat)
    path.mkdir(parents=True)
    source = root / key if repeat else root / "noaa" if key == "cuda" else root
    names = ["ww3_shel.nml", "ww3_ounf.nml"]
    if not repeat:
        names += ["depth.inp", "mask.inp", "namelists.nml", "ww3_grid.nml", "ww3_prnc.nml", "wind.nc"]
    if repeat or key == "cuda":
        names += ["mod_def.ww3", "wind.ww3"]
    for name in names:
        shutil.copyfile(source / name, path / name)
    env = {k: v for k, v in os.environ.items() if not k.startswith("WW_KOKKOS_")}
    env.update(OMP_NUM_THREADS="32", OMP_WAIT_POLICY="PASSIVE", OMP_DYNAMIC="FALSE",
               OMP_PROC_BIND="false", WW_KOKKOS_ALL="0")
    binary = BINS["noaa" if key == "cuda" else key.split("-")[0]]
    steps = [] if repeat or key == "cuda" else ["ww3_grid", "ww3_prnc"]
    for name in steps + ["ww3_shel", "ww3_ounf"]:
        flags = env.copy()
        cmd = [str(binary / name)]
        if name == "ww3_shel":
            if key == "cuda":
                cmd = [str(BUILD / "wfip-0009-pinned/ww3_cuda"), "--forecast", "."]
            if key in ("omp", "hybrid"):
                flags.update({f"WW_KOKKOS_{part}": "1" for part in PARTS})
                flags.update(WW_KOKKOS_VA_POISON="1", WW_KOKKOS_VA_COUNT="1", WW_KOKKOS_SRCE_COUNT="1")
            if repeat:
                cmd = ["/usr/bin/time", "-o", "wall_s", "-f", "%e", *cmd]
        with (path / (name + ".out")).open("w") as log:
            subprocess.run(cmd, cwd=path, env=flags, check=True, stdout=log, stderr=subprocess.STDOUT)
    if key in ("omp", "hybrid"):
        log = (path / "log.ww3").read_text()
        if not all(f" {part}=K" in log for part in PARTS):
            raise ValueError(f"Missing Kokkos activation in {path}")
    if repeat:
        for name in OUTPUTS:
            if (path / name).read_bytes() != (source / name).read_bytes():
                raise ValueError(f"Repeat differs: {path / name}")


if __name__ == "__main__":
    case = Path(sys.argv[1])
    for runtime in ("mos", "mos-repeat", "noaa", "omp", "omp-control", "hybrid", "hybrid-control", "cuda"):
        run(case, runtime)
        if not runtime.endswith("-control") and runtime != "mos-repeat":
            for i in range(1, 4):
                run(case, runtime, i)
        if runtime in ("noaa", "omp", "hybrid", "cuda"):
            export(case / runtime, case / "exports" / runtime, BINS["mos"])
