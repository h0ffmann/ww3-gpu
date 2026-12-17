"""Build the pinned Atlantic forcing archive from NOAA subsets, then write WW3 cases."""
from __future__ import annotations

import argparse
from datetime import datetime, timedelta
from hashlib import sha256
from pathlib import Path
import re
from urllib.request import urlretrieve

import numpy as np
from netCDF4 import Dataset, num2date
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
EXAMPLE = ROOT / "examples/02-regional-real-forcing"
DATA = Path(__file__).with_name("atlantic.npz")
PSL = "https://psl.noaa.gov/thredds/ncss/grid/Datasets/ncep.reanalysis/surface_gauss/"
RELIEF = ("https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data/15s/"
          "15s_surface_elev_gtif/ETOPO_2022_v1_15s_S30W045_surface.tif")
YEARS = range(2015, 2025)
MEMBERS = 100
LENGTH = 30


def fetch(cache: Path, name: str, url: str) -> Path:
    path = cache / name
    if not path.exists():
        tmp = path.with_suffix(".part")
        urlretrieve(url, tmp)
        tmp.replace(path)
    return path


def build(cache: Path, out: Path) -> None:
    cache.mkdir(parents=True, exist_ok=True)
    winds: list[np.ndarray] = []
    axes = None
    for year in YEARS:
        components = []
        for key in ("uwnd", "vwnd"):
            name = f"{key}.10m.gauss.{year}.nc"
            url = (f"{PSL}{name}?var={key}&north=-21&south=-35&west=305&east=319"
                   f"&time_start={year}-01-01T00%3A00%3A00Z"
                   f"&time_end={year}-12-31T18%3A00%3A00Z&accept=netcdf")
            with Dataset(fetch(cache, name, url)) as src:
                field = src[key]
                time = src["time"]
                dates = num2date(time[:], time.units)
                if any(d.strftime("%Y%m%d%H") != (datetime(year, 1, 1) + timedelta(hours=6*i)).strftime("%Y%m%d%H")
                       for i, d in enumerate(dates)) or len(dates) < 1460:
                    raise ValueError(f"Unexpected time axis in {name}")
                lat, lon = src["lat"][:][::-1], src["lon"][:] - 360
                if axes is None:
                    axes = np.array([lat, lon])
                if not np.array_equal(axes, [lat, lon]) or field.units != "m/s":
                    raise ValueError(f"Changed coordinates or units in {name}")
                values = field[:, ::-1, :]
                if np.ma.is_masked(values) or not np.isfinite(values).all():
                    raise ValueError(f"Incomplete winds in {name}")
                components.append(np.asarray(values, dtype="<f4"))
        for offset in range(0, 360, 36):
            winds.append(np.stack([a[offset*4:offset*4+121] for a in components]))
    if len({sha256(w.tobytes()).digest() for w in winds}) != MEMBERS:
        raise ValueError("Duplicate wind windows")
    with Image.open(fetch(cache, "complete.tif", RELIEF)) as tile:
        if tile.size != (3600, 3600) or tuple(tile.tag_v2[33922][3:5]) != (-45, -30):
            raise ValueError("Unexpected ETOPO extent")
        # Cell containing each grid point, with east/south tie breaking.
        depth = np.array([[round(tile.getpixel((240 + i*60, 960 - j*60)))
                           for i in range(11)] for j in range(11)], dtype="<i4")
    if not np.all((-11000 < depth) & (depth < -3)):
        raise ValueError("Expected an offshore tile")
    np.savez_compressed(out, winds=np.stack(winds), axes=axes, depth=depth)


def write_case(member: int, dest: Path, archive: Path = DATA) -> None:
    if not 1 <= member <= MEMBERS:
        raise ValueError("Member outside the golden set")
    year, window = divmod(member - 1, 10)
    start = datetime(YEARS[year], 1, 1) + timedelta(days=36*window)
    end = start + timedelta(days=LENGTH)
    dest.mkdir(parents=True, exist_ok=False)
    with np.load(archive, allow_pickle=False) as data:
        depth = data["depth"]
        wind = data["winds"][member - 1]
        lat, lon = data["axes"]
    np.savetxt(dest / "bathy.inp", depth, fmt="%d")
    np.savetxt(dest / "mask.inp", np.ones_like(depth), fmt="%d")
    grid = (EXAMPLE / "ww3_grid.nml").read_text().split("! Open boundaries")[0]
    for name, value in {"NX": 11, "NY": 11, "SX": 0.25, "SY": 0.25, "X0": -44., "Y0": -34.}.items():
        grid = re.sub(rf"RECT%{name}\s*=.*", f"RECT%{name} = {value}", grid)
    (dest / "ww3_grid.nml").write_text(grid.replace("SBRAZIL 0.1DEG", "ATLANTIC 0.25 DEG"))
    (dest / "namelists.nml").write_text((EXAMPLE / "namelists.nml").read_text())
    with Dataset(dest / "wind.nc", "w", format="NETCDF3_CLASSIC") as nc:
        for name, values, units in (("longitude", lon, "degrees_east"), ("latitude", lat, "degrees_north"),
                                    ("time", np.arange(121)*6, f"hours since {start:%Y-%m-%d} 00:00:00")):
            nc.createDimension(name, len(values))
            var = nc.createVariable(name, "f8", (name,))
            var.units = units
            if name == "time":
                var.calendar = "standard"
            var[:] = values
        for name, field in zip(("u10", "v10"), wind, strict=True):
            var = nc.createVariable(name, "f4", ("time", "latitude", "longitude"), fill_value=-9999.0)
            var.units = "m/s"
            var[:] = field
    for source, target in (("ww3_prnc_wind.nml", "ww3_prnc.nml"),
                           ("ww3_shel.nml", "ww3_shel.nml"), ("ww3_ounf.nml", "ww3_ounf.nml")):
        text = (EXAMPLE / source).read_text().replace("gfs_winds.nc", "wind.nc")
        text = text.replace("'169'", "'721'").replace("PHS PTP PDIR", "")
        text = text.replace("20240701", start.strftime("%Y%m%d")).replace("20240708", end.strftime("%Y%m%d"))
        text = "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("!")
                         and "%POINT" not in line and "%RESTART" not in line)
        (dest / target).write_text(text + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.cache, args.output)
