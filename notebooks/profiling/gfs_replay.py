"""Reproduce the GFS runs with prebuilt OpenMP and CUDA executables."""
import os
from pathlib import Path
import shutil
import struct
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


def trace(root: Path) -> None:
    """Localize the divergence with WW3's own half-hourly restart output."""
    env = dict(os.environ, OMP_NUM_THREADS="32", OMP_DYNAMIC="FALSE",
               OMP_PROC_BIND="false", OMP_WAIT_POLICY="PASSIVE")
    for key in ("noaa", "mos"):
        source = root / key
        folder = root / ("trace-" + key)
        folder.mkdir()
        for name in ("mod_def.ww3", "wind.ww3"):
            shutil.copyfile(source / name, folder / name)
        lines = (source / "ww3_shel.nml").read_text().splitlines()
        index, = [i for i, line in enumerate(lines) if line.strip().startswith("DATE%FIELD ")]
        lines.insert(index + 1, "  DATE%RESTART = '20250115 003000' '1800' '20250115 060000'")
        (folder / "ww3_shel.nml").write_text("\n".join(lines) + "\n")
        with (folder / "ww3_shel.out").open("w") as log:
            subprocess.run([BINS[key] / "ww3_shel"], cwd=folder, env=env,
                           stdout=log, stderr=subprocess.STDOUT, check=True)
        if (folder / OUTPUTS[0]).read_bytes() != (source / OUTPUTS[0]).read_bytes():
            raise ValueError(f"Restart output changed the {key} raw grid")
    inspect_restarts(root)


def inspect_restarts(root: Path) -> None:
    # W3IORS (03adda91:691-697,1003 and 7b9081da:642-647,915).
    # SHRD, LRB4, no WRST. Two header records, one spectrum per sea point,
    # time, WLV and ICE blocks, then one mask record per row before UST.
    points, bins = 9204, 576
    size = bins * 4
    ust = (points + 3 + 2 * ((points + bins - 1) // bins) + 80) * size
    for step in range(1, 13):
        pair = [(root / ("trace-" + k) / f"restart{step:03}.ww3").read_bytes()
                for k in ("noaa", "mos")]
        if any(len(data) < ust + points * 4 for data in pair):
            raise ValueError("Incomplete restart")
        a, b = [data[2 * size:(2 + points) * size] for data in pair]
        if a == b:
            print(f"{step * 30} min: all spectra match")
            continue
        for i in range(points):
            x, y = [data[i * size:(i + 1) * size] for data in (a, b)]
            if x != y:
                diff = [j // 4 + 1 for j in range(0, size, 4) if x[j:j+4] != y[j:j+4]]
                speeds = [struct.unpack_from(">f", data, ust + 4 * i)[0] for data in pair]
                print(f"{step * 30} min: point {i + 1}, {len(diff)} bins differ, "
                      f"first bin {diff[0]}, NOAA and MetOcean UST (m/s) {speeds}")


if __name__ == "__main__":
    if sys.argv[2:] not in ([], ["--trace"]) or len(sys.argv) < 2:
        sys.exit("Usage: gfs_replay.py CASE [--trace]")
    case = Path(sys.argv[1])
    if sys.argv[2:] == ["--trace"]:
        trace(case)
        sys.exit(0)
    for runtime in ("mos", "mos-repeat", "noaa", "omp", "omp-control", "hybrid", "hybrid-control", "cuda"):
        run(case, runtime)
        if not runtime.endswith("-control") and runtime != "mos-repeat":
            for i in range(1, 4):
                run(case, runtime, i)
        if runtime in ("noaa", "omp", "hybrid", "cuda"):
            export(case / runtime, case / "exports" / runtime, BINS["mos"])
