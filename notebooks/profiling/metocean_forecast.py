"""Replay the staged GFS case with MetOcean 7.14 W3SRCE and output layout."""
import os
from pathlib import Path
import shutil
import statistics
import subprocess
import sys
import tempfile

from gfs_replay import BINS, BUILD, OUTPUTS, PARTS
from metocean_export import INPUTS


def forecast(root: Path, runtime: str, run: int) -> float:
    source = root / ("noaa" if runtime == "cuda" else runtime)
    dest = root / "metocean714" / runtime / str(run)
    dest.mkdir(parents=True)
    env = {k: v for k, v in os.environ.items() if not k.startswith("WW_KOKKOS_")}
    env.update(OMP_NUM_THREADS="32", OMP_DYNAMIC="FALSE", OMP_PROC_BIND="false",
               OMP_WAIT_POLICY="PASSIVE", WW_KOKKOS_ALL="0", WW_KOKKOS_METOCEAN_714="1")
    for name in ("wind.ww3", "mod_def.ww3", "ww3_shel.nml", *INPUTS):
        shutil.copyfile(source / name, dest / name)
    if (dest / "wind.ww3").read_bytes() != (root / "mos/wind.ww3").read_bytes():
        raise ValueError("Different wind forcing")
    if runtime == "cuda":
        cmd = [str(BUILD / "wfip-0009-pinned/ww3_cuda"), "--forecast", ".", "--metocean-output"]
    else:
        env.update({f"WW_KOKKOS_{part}": "1" for part in PARTS})
        env.update(WW_KOKKOS_VA_POISON="1", WW_KOKKOS_VA_COUNT="1", WW_KOKKOS_SRCE_COUNT="1")
        backend = "openmp" if runtime == "omp" else "cuda"
        cmd = [str(BUILD / f"metocean-{backend}/bin/ww3_shel")]
    with (dest / "solver.log").open("w") as log:
        subprocess.run(["/usr/bin/time", "-o", "wall_s", "-f", "%e", *cmd],
                       cwd=dest, env=env, stdout=log, stderr=subprocess.STDOUT, check=True)
    if runtime != "cuda":
        log_text = (dest / "log.ww3").read_text()
        if not all(f" {part}=K" in log_text for part in PARTS):
            raise ValueError(f"Missing Kokkos activation in {dest}")
    # Check the solver's own bytes before running any output processor.
    grid, netcdf = OUTPUTS
    if (dest / grid).read_bytes() != (root / "mos" / grid).read_bytes():
        raise ValueError(f"Native MetOcean grid mismatch in {dest}")
    result = dest / "metocean"
    result.mkdir()
    (result / grid).symlink_to(Path("..") / grid)
    # The common reader needs its own model definition and output request.
    for name in ("mod_def.ww3", "ww3_ounf.nml"):
        shutil.copyfile(root / "mos" / name, result / name)
    with (result / "ww3_ounf.log").open("w") as log:
        subprocess.run([BINS["mos"] / "ww3_ounf"], cwd=result, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True)
    if (result / netcdf).read_bytes() != (root / "mos" / netcdf).read_bytes():
        raise ValueError(f"MetOcean NetCDF mismatch in {result}")
    return float((dest / "wall_s").read_text())


def cross_read(root: Path) -> None:
    """Exercise each native reader on the original files, with its own model definition."""
    from netCDF4 import Dataset

    grid, nc = OUTPUTS
    reference = root / "mos"
    sources = [reference] + [root / "metocean714" / runtime / str(run)
                             for runtime in ("omp", "hybrid", "cuda") for run in range(1, 4)]
    readers = {"mos": BINS["mos"], "omp": BUILD / "metocean-openmp/bin",
               "hybrid": BUILD / "metocean-cuda/bin"}
    with Dataset(reference / nc) as expected:
        expected.set_auto_maskandscale(False)
        for reader, binary in readers.items():
            baseline = None
            for source in sources:
                if (source / grid).read_bytes() != (reference / grid).read_bytes():
                    raise ValueError(f"Native file differs in {source}")
                with tempfile.TemporaryDirectory() as tmp:
                    dest = Path(tmp)
                    for name in ("mod_def.ww3", "ww3_ounf.nml"):
                        shutil.copyfile(root / reader / name, dest / name)
                    (dest / grid).symlink_to(source / grid)
                    subprocess.run([binary / "ww3_ounf"], cwd=dest, check=True,
                                   stdout=subprocess.DEVNULL)
                    data = (dest / nc).read_bytes()
                    if baseline is None:
                        baseline = (reference / nc).read_bytes() if reader == "mos" else data
                    if data != baseline:
                        raise ValueError(f"{reader} export differs for {source}")
                    with Dataset(dest / nc) as actual:
                        actual.set_auto_maskandscale(False)
                        for name, var in expected.variables.items():
                            other = actual.variables[name]
                            if (var.dimensions != other.dimensions or var.dtype != other.dtype
                                    or var.shape != other.shape or var[:].tobytes() != other[:].tobytes()):
                                raise ValueError(f"{reader} differs on {source} variable {name}")
            print(root, reader, len(sources), "native grids and all reference variables matched")


if __name__ == "__main__":
    if sys.argv[2:] == ["--cross-read"]:
        cross_read(Path(sys.argv[1]).resolve())
        sys.exit(0)
    for key in sys.argv[2:] or ["cuda", "hybrid", "omp"]:
        if key not in ("cuda", "hybrid", "omp"):
            sys.exit("Expected cuda, hybrid or omp")
        times = [forecast(Path(sys.argv[1]), key, i) for i in range(1, 4)]
        print(key, times, "median (s)", statistics.median(times), flush=True)
