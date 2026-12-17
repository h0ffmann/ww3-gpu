"""Inspect WW3 custom-grid inputs and run a local forecast."""

from dataclasses import dataclass
import os
from pathlib import Path
import re
import subprocess
import tempfile

from .common import repository_root


@dataclass(frozen=True)
class GridConfig:
    case_directory: str | None = None
    execute: bool = False
    latest_ifs: bool = False
    local_wind_file: str | None = None


@dataclass(frozen=True)
class GridCase:
    root: Path
    directory: Path | None
    private: bool


def namelist_value(namelist: str, field: str) -> str:
    pattern = rf"""^[ \t]*{re.escape(field)}[ \t]*=[ \t]*(['"])(.*?)\1"""
    match = re.search(pattern, namelist, re.IGNORECASE | re.MULTILINE)
    if match is None:
        raise ValueError(f"Expected a quoted {field} value in the grid namelist.")
    return match[2]


def inspect_case(config: GridConfig, root: Path | None = None) -> GridCase:
    root = root if root is not None else repository_root()
    private_case = os.environ.get("WW3_PRIVATE_CASE")
    if private_case and config.case_directory is not None:
        raise ValueError("Choose CASE_DIRECTORY or WW3_PRIVATE_CASE.")
    if private_case and config.latest_ifs:
        raise ValueError("Use pre-staged local forcing with WW3_PRIVATE_CASE.")
    case_option = private_case or config.case_directory
    if case_option is None:
        if config.execute:
            raise ValueError("Set CASE_DIRECTORY before enabling a forecast.")
        print("Set CASE_DIRECTORY to inspect your WW3 case.")
        return GridCase(root, None, False)

    case_dir = (root / case_option).resolve()
    if private_case and case_dir.is_relative_to(root):
        raise ValueError("Keep private inputs outside the repository checkout.")
    grid_path = case_dir / "ww3_grid.nml"
    if not (case_dir / "ww3_shel.nml").is_file():
        raise FileNotFoundError("The case needs ww3_shel.nml.")
    if not grid_path.is_file():
        raise FileNotFoundError("The case needs ww3_grid.nml.")
    grid_namelist = grid_path.read_text()
    grid_type = namelist_value(grid_namelist, "GRID%TYPE").upper()
    print("Grid type:", grid_type)
    if grid_type == "UNST":
        mesh_name = Path(namelist_value(grid_namelist, "UNST%FILENAME"))
        mesh = (case_dir / mesh_name).resolve()
        if mesh_name.is_absolute() or not mesh.is_relative_to(case_dir):
            raise ValueError("Keep the mesh and its relative path inside the case directory.")
        if not mesh.is_file():
            raise FileNotFoundError("The mesh named in UNST%FILENAME is missing.")
        print("Mesh:", "present" if private_case else mesh.relative_to(case_dir))
    return GridCase(root, case_dir, bool(private_case))


def run_grid(config: GridConfig, grid: GridCase) -> None:
    if not config.execute:
        return

    from ww3_gpu import CustomCase, ModelRuntime, WaveRunner, WindForecastSource

    if grid.directory is None:
        raise ValueError("Set CASE_DIRECTORY before enabling a forecast.")
    if config.latest_ifs and config.local_wind_file is not None:
        raise ValueError("Choose either a local wind file or the latest IFS cycle.")
    if grid.private and config.local_wind_file is not None:
        raise ValueError("Set WW3_PRIVATE_WIND in the environment for a private case.")

    wind: Path | WindForecastSource | None = None
    if config.latest_ifs:
        wind = WindForecastSource.ECMWF_IFS
    elif config.local_wind_file is not None:
        wind = (grid.root / config.local_wind_file).resolve(strict=True)
    private_wind = os.environ.get("WW3_PRIVATE_WIND")
    if grid.private and private_wind:
        try:
            wind = Path(private_wind).expanduser().resolve(strict=True)
        except OSError:
            raise FileNotFoundError("Check the private wind file configured in the environment.") from None

    runner = WaveRunner(grid.root, source=True)
    runs_root = (Path.home() / ".local/state/ww3-gpu/private-runs" if grid.private
                 else grid.root / "build/notebooks/custom-grid")
    runs_root.mkdir(parents=True, exist_ok=True)
    output_dir = Path(tempfile.mkdtemp(prefix="forecast-", dir=runs_root))
    try:
        result = runner.run_ocean_wave_forecast(
            ModelRuntime.METOCEAN_FORTRAN,
            case=CustomCase(directory=grid.directory, wind=wind),
            output_dir=output_dir, capture_output=grid.private,
        )
    except subprocess.CalledProcessError as exc:
        if not grid.private:
            raise
        (output_dir / "forecast.stdout").write_bytes(exc.stdout or b"")
        (output_dir / "forecast.stderr").write_bytes(exc.stderr or b"")
        raise RuntimeError(f"Private forecast failed. See private-runs/{output_dir.name}.") from None
    if grid.private:
        (output_dir / "forecast.stdout").write_bytes(result.stdout)
        (output_dir / "forecast.stderr").write_bytes(result.stderr)
        print("Private output ID:", output_dir.name)
    else:
        print("Run directory:", output_dir.relative_to(grid.root))
    print("Exit status:", result.returncode)
