"""Stage the South Atlantic GFS parity case. Run from the repository root."""
from pathlib import Path
import shutil
import subprocess
import sys

import eccodes as ec
from netCDF4 import Dataset
import numpy as np

BASE = "https://noaa-gfs-bdp-pds.s3.amazonaws.com/gfs.20250115/00/atmos/gfs.t00z.pgrb2.0p25.f"



def winds(hour: int, folder: Path) -> list[np.ndarray]:
    url = BASE + f"{hour:03}"
    curl = ["curl", "-fsSL", "--retry", "3"]
    index = subprocess.check_output([*curl, url + ".idx"], text=True).splitlines()
    i = next(i for i, line in enumerate(index) if ":UGRD:10 m above ground:" in line)
    start, end = [int(index[j].split(":")[1]) for j in (i, i + 2)]
    path = folder / f"{hour:03}.grib2"
    if not path.exists() or path.stat().st_size != end - start:
        subprocess.run([*curl, "--max-filesize", "4000000", "-r", f"{start}-{end-1}",
                        url, "-o", str(path)], check=True)
    if path.stat().st_size != end - start:
        raise ValueError(f"Incomplete wind download at hour {hour}")
    fields = []
    with path.open("rb") as stream:
        for name in ("10u", "10v"):
            msg = ec.codes_grib_new_from_file(stream)
            try:
                keys = ("shortName", "dataDate", "dataTime", "endStep", "Ni", "Nj",
                        "latitudeOfFirstGridPointInDegrees", "longitudeOfFirstGridPointInDegrees",
                        "scanningMode", "numberOfMissing")
                if tuple(ec.codes_get(msg, k) for k in keys) != (
                    name, 20250115, 0, hour, 1440, 721, 90, 0, 0, 0
                ):
                    raise ValueError(f"Unexpected GFS message at {hour} h")
                # South to north, one degree of padding on each side.
                fields.append(ec.codes_get_values(msg).reshape(721, 1440)[532:444:-1, 1276:1404])
            finally:
                ec.codes_release(msg)
    return fields


def stage(folder: Path, duration: int) -> None:
    from concurrent.futures import ThreadPoolExecutor
    from datetime import datetime, timedelta
    if duration not in (12, 24, 168):
        raise ValueError("Supported durations are 12, 24 and 168 hours")
    stop = (datetime(2025, 1, 15) + timedelta(hours=duration)).strftime("%Y%m%d %H%M%S")
    hours = range(0, duration + 1, 3)
    folder.mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(max_workers=4) as pool:
        data = np.array(list(pool.map(lambda h: winds(h, folder), hours)))
    with Dataset(folder / "wind.nc", "w", format="NETCDF3_64BIT_OFFSET") as nc:
        for k, values, unit in [
            ("time", list(hours), "hours since 2025-01-15 00:00:00"),
            ("latitude", -43 + np.arange(88) / 4, "degrees_north"),
            ("longitude", -41 + np.arange(128) / 4, "degrees_east"),
        ]:
            nc.createDimension(k, len(values))
            var = nc.createVariable(k, "f8", (k,))
            var.units = unit
            if k == "time":
                var.calendar = "standard"
            var[:] = values
        for j, name in enumerate(("u10", "v10")):
            var = nc.createVariable(name, "f4", ("time", "latitude", "longitude"), fill_value=-9999.0)
            var.units = "m s-1"
            var[:] = data[:, j]
    base = Path("kokkos/tests/fixtures/bench_small")
    for name in ("depth.inp", "mask.inp", "namelists.nml"):
        shutil.copyfile(base / name, folder / name)
    grid = (base / "ww3_grid.nml").read_text().replace("CART", "SPHE").replace("20000.0", "0.25")
    grid = grid.replace("X0  = 0.", "X0  = -40.").replace("Y0  = 0.", "Y0  = -42.")
    (folder / "ww3_grid.nml").write_text(grid)
    shell = (base / "ww3_shel.nml").read_text().split("&HOMOG_COUNT")[0]
    shell = shell.replace("'H'", "'T'").replace("'0' '20200101 000000'", "'3600' '20200101 120000'")
    (folder / "ww3_shel.nml").write_text(shell.replace("20200101", "20250115").replace("20250115 120000", stop))
    ounf = (base / "ww3_ounf.nml").read_text()
    (folder / "ww3_ounf.nml").write_text(ounf.replace("20200101", "20250115").replace("'13'", f"'{duration+1}'"))
    prnc = Path("examples/02-regional-real-forcing/ww3_prnc_wind.nml").read_text()
    (folder / "ww3_prnc.nml").write_text(prnc.replace("gfs_winds.nc", "wind.nc")
        .replace("20240701", "20250115").replace("20240708 000000", stop))


if __name__ == "__main__":
    stage(Path(sys.argv[1]), int(sys.argv[2]))
