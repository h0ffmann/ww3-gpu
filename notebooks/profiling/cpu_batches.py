"""Time alternating MetOcean and Kokkos CPU runs using identical staged GFS inputs."""
import csv
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

from gfs_replay import BINS, BUILD, PARTS
from metocean_openmp import run


def benchmark(case: Path, output: Path) -> None:
    if len(os.sched_getaffinity(0)) != 32:
        raise RuntimeError("This comparison requires 32 available CPUs")
    sensor = next(path.with_name(path.name.replace("_label", "_input"))
                  for path in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                  if path.read_text().strip() == "Package id 0")
    output.mkdir(parents=True, exist_ok=False)
    variants = ("metocean", "default", "resized")
    expected = None
    with (output / "measurements.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(("runtime", "repeat", "threads", "wall_s", "cooling_s",
                         "peak_cpu_c", "peak_rss_kib", "wind_sha256", "grid_sha256"))
        for index in range(3):
            for variant in variants[index:] + variants[:index]:
                folder = output / f"{variant}-{index+1}"
                folder.mkdir()
                source = case / ("mos" if variant == "metocean" else "omp")
                for name in ("mod_def.ww3", "wind.ww3", "ww3_shel.nml", "ST4TABUHF2.bin"):
                    if name != "ST4TABUHF2.bin" or (source / name).exists():
                        shutil.copyfile(source / name, folder / name)
                for key in list(os.environ):
                    if key.startswith("WW_KOKKOS_"):
                        del os.environ[key]
                if variant != "metocean":
                    os.environ["WW_KOKKOS_ALL"] = "0"
                    for key in (*PARTS, "VA_POISON", "PROP3_COUNT", "SRCE_COUNT"):
                        os.environ["WW_KOKKOS_" + key] = "1"
                if variant == "resized":
                    os.environ.update(WW_KOKKOS_PROP3_BATCH_MIB="8192",
                                      WW_KOKKOS_SRCE_BATCH_MIB="1024")
                os.environ["WW_KOKKOS_METOCEAN_714"] = "1"
                binary = (BINS["mos"] if variant == "metocean" else
                          BUILD / "metocean-openmp/bin") / "ww3_shel"
                while int(sensor.read_text()) >= 75000:
                    time.sleep(2)
                if shutil.which("nvidia-smi"):
                    subprocess.run(["nvidia-smi", "--query-gpu=temperature.gpu",
                                    "--format=csv"], check=True)
                pauses: list[float] = []
                wall, rss, peak = run(binary, folder, sensor, pauses, pause_at=80)
                grid = (folder / "out_grd.ww3").read_bytes()
                if (folder / "wind.ww3").read_bytes() != (case / "mos/wind.ww3").read_bytes():
                    raise ValueError("Different wind input")
                if expected is None:
                    expected = grid
                if not grid or grid != expected:
                    raise ValueError(f"Native output mismatch in {folder}")
                if variant != "metocean":
                    log = (folder / "log.ww3").read_text()
                    if not all(f" {part}=K" in log for part in PARTS):
                        raise ValueError(f"Missing Kokkos activation in {folder}")
                writer.writerow((variant, index + 1, 32, f"{wall:.3f}", f"{sum(pauses):.3f}",
                                 peak, rss, sha256((folder / "wind.ww3").read_bytes()).hexdigest(),
                                 sha256(grid).hexdigest()))
                stream.flush()
                print(folder.name, round(wall, 3), peak, flush=True)


if __name__ == "__main__":
    benchmark(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
