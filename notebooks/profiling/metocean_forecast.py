"""Replay the staged GFS case with MetOcean 7.14 W3SRCE and output layout."""
import os
from pathlib import Path
import shutil
import statistics
import subprocess
import sys

from gfs_replay import BINS, BUILD, OUTPUTS, PARTS
from metocean_export import INPUTS, export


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
        cmd = [str(BINS[runtime] / "ww3_shel")]
    with (dest / "solver.log").open("w") as log:
        subprocess.run(["/usr/bin/time", "-o", "wall_s", "-f", "%e", *cmd],
                       cwd=dest, env=env, stdout=log, stderr=subprocess.STDOUT, check=True)
    result = dest / "metocean"
    if runtime == "cuda":
        result.mkdir()
        for name in (*INPUTS, "out_grd.ww3"):
            shutil.copyfile(dest / name, result / name)
        for tool in ("ww3_grid", "ww3_ounf"):
            with (result / (tool + ".log")).open("w") as log:
                subprocess.run([BINS["mos"] / tool], cwd=result, env=env, stdout=log,
                               stderr=subprocess.STDOUT, check=True)
    else:
        log_text = (dest / "log.ww3").read_text()
        if not all(f" {part}=K" in log_text for part in PARTS):
            raise ValueError(f"Missing Kokkos activation in {dest}")
        export(dest, result, BINS["mos"])
    for name in OUTPUTS:
        if (result / name).read_bytes() != (root / "mos" / name).read_bytes():
            raise ValueError(f"MetOcean mismatch in {result / name}")
    return float((dest / "wall_s").read_text())


if __name__ == "__main__":
    for key in sys.argv[2:] or ["cuda", "hybrid", "omp"]:
        if key not in ("cuda", "hybrid", "omp"):
            sys.exit("Expected cuda, hybrid or omp")
        times = [forecast(Path(sys.argv[1]), key, i) for i in range(1, 4)]
        print(key, times, "median (s)", statistics.median(times), flush=True)
