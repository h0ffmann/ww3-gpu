"""Typed requests for source and prebuilt WAVEWATCH III runtimes."""

from __future__ import annotations

from dataclasses import dataclass
from enum import Enum
from importlib.metadata import version
from os import PathLike, environ
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from ._native import run_cli

_REPOSITORY = "https://github.com/h0ffmann/ww3-gpu.git"
_Path = str | PathLike[str]


class BuiltInCase(Enum):
    SMOKE = "smoke"
    FULL = "full"
    COAST = "coast"


class ModelRuntime(Enum):
    NOAA_FORTRAN = ("--ww3-noaa", "--cpu")
    METOCEAN_FORTRAN = ("--ww3", "--cpu")
    KOKKOS_OPENMP = ("--ww3-gpu", "--cpu")
    KOKKOS_CUDA = ("--ww3-gpu", "--gpu")
    KOKKOS_SYCL = ("--ww3-gpu", "--sycl")
    STANDALONE_CUDA = ("--forecast",)

    @property
    def uses_kokkos(self) -> bool:
        return self in (ModelRuntime.KOKKOS_OPENMP, ModelRuntime.KOKKOS_CUDA, ModelRuntime.KOKKOS_SYCL)


class Kokkos:
    """Forecast runtime choices. GPU launches standalone CUDA without Fortran."""

    GPU = ModelRuntime.STANDALONE_CUDA
    Hybrid = ModelRuntime.KOKKOS_CUDA
    OpenMP = ModelRuntime.KOKKOS_OPENMP
    SYCL = ModelRuntime.KOKKOS_SYCL


class KokkosPreset(Enum):
    ALL = "all"
    NONE = "none"
    GPU = "gpu"
    RESIDENT = "resident"


class WindForecastSource(Enum):
    ECMWF_IFS = "ifs"


class WindForecastCycle(Enum):
    UTC_00 = "00"
    UTC_06 = "06"
    UTC_12 = "12"
    UTC_18 = "18"


@dataclass(frozen=True, slots=True, kw_only=True)
class WindForecastBounds:
    west: float
    east: float
    south: float
    north: float

    def __post_init__(self) -> None:
        if not (-180 <= self.west < self.east <= 180 and -90 <= self.south < self.north <= 90):
            raise ValueError("expected west < east and south < north within geographic bounds")

    def as_coordinates(self) -> str:
        return ",".join(f"{coordinate:.4f}" for coordinate in (
            self.west, self.east, self.south, self.north,
        ))


class ForecastDuration(Enum):
    TWENTY_FOUR_HOURS = 24
    SEVEN_DAYS = 168


class BenchmarkRuntime(Enum):
    NOAA_FORTRAN = "noaa"
    METOCEAN_FORTRAN = "metocean"
    KOKKOS_OPENMP_RESIDENT = "openmp"
    KOKKOS_CUDA_RESIDENT = "cuda"


@dataclass(frozen=True, slots=True, kw_only=True)
class CustomCase:
    directory: Path
    wind: Path | WindForecastSource | None = None
    temperature: Path | None = None


@dataclass(frozen=True, slots=True)
class WaveRunner:
    """A source checkout or a prebuilt runtime and its optional binary prefix."""

    root: Path
    source: bool = False
    prebuilt: Path | None = None

    def __post_init__(self) -> None:
        object.__setattr__(self, "root", Path(self.root).resolve())
        if self.prebuilt is not None:
            if self.source:
                raise ValueError("a source runner cannot use a prebuilt prefix")
            object.__setattr__(self, "prebuilt", Path(self.prebuilt).resolve())

    @classmethod
    def from_release(cls, directory: _Path, *, tag: str | None = None) -> WaveRunner:
        """Fetch a release tag. Default to the tag for the installed package version."""
        if tag is None:
            tag = "v" + version("ww3-gpu").replace("rc", "-rc")
        if not re.fullmatch(r"v(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)(?:-rc[1-9][0-9]*)?", tag):
            raise ValueError("expected a release tag in vMAJOR.MINOR.PATCH format with optional -rcN")
        return cls._fetch(directory, f"refs/tags/{tag}")

    @classmethod
    def from_main(cls, directory: _Path) -> WaveRunner:
        """Fetch the current main commit without tracking later changes."""
        return cls._fetch(directory, "refs/heads/main")

    @classmethod
    def _fetch(cls, directory: _Path, ref: str) -> WaveRunner:
        parent = Path(directory).resolve()
        parent.mkdir(parents=True, exist_ok=True)
        root = Path(tempfile.mkdtemp(prefix="ww3-gpu-", dir=parent))

        def git(*args: str) -> None:
            subprocess.run(["git", "-C", root, *args], check=True)

        try:
            git("init", "--quiet")
            git("fetch", "--quiet", "--depth=1", "--", _REPOSITORY, ref)
            git("checkout", "--quiet", "--detach", "FETCH_HEAD")
            https = ("-c", "url.https://github.com/.insteadOf=git@github.com:")
            # Nix uses the picasso commit count when it evaluates the toolchain flake.
            git(*https, "submodule", "update", "--init", "--no-recommend-shallow", "--", "picasso")
            git(*https, "submodule", "update", "--init", "--", "WW3", "WW3-metocean-7.14")
        except BaseException:
            shutil.rmtree(root)
            raise
        return cls(root, source=True)

    @property
    def source_commit(self) -> str:
        """Return the concrete commit of this source checkout."""
        if not self.source:
            raise ValueError("source_commit requires a source runner")
        return subprocess.check_output(
            ["git", "-C", self.root, "rev-parse", "HEAD"], text=True,
        ).strip()

    @staticmethod
    def detect_model_runtime() -> ModelRuntime:
        """Prefer CUDA when the NVIDIA driver reports a device. Otherwise use OpenMP."""
        if sys.platform == "linux" and environ.get("CUDA_VISIBLE_DEVICES") not in ("", "-1"):
            try:
                result = subprocess.run(
                    ["nvidia-smi", "-L"], capture_output=True, check=True, timeout=5,
                )
                if result.stdout.startswith(b"GPU "):
                    return ModelRuntime.KOKKOS_CUDA
            except (OSError, subprocess.SubprocessError):
                pass
        return ModelRuntime.KOKKOS_OPENMP

    def run_ocean_wave_forecast(
        self,
        runtime: ModelRuntime = ModelRuntime.KOKKOS_OPENMP,
        *,
        case: BuiltInCase | CustomCase = BuiltInCase.SMOKE,
        kokkos: KokkosPreset | None = None,
        output_dir: Path | None = None,
        build_only: bool = False,
        check: bool = True,
        capture_output: bool = False,
    ) -> subprocess.CompletedProcess[bytes]:
        """Run one WAVEWATCH III case with the selected model and backend."""
        if not isinstance(runtime, ModelRuntime):
            raise TypeError("runtime must be a ModelRuntime")
        if runtime is Kokkos.SYCL and not self.source:
            raise ValueError("Kokkos SYCL requires a source runner")
        if runtime is Kokkos.GPU:
            if kokkos is not None:
                raise ValueError("standalone CUDA does not use Kokkos presets")
            if self.source:
                build = self.root / "build/wfip-0009-pinned"
                program = build / "ww3_cuda"
                if build_only:
                    return subprocess.run(
                        ["cmake", "--build", build, "--target", "ww3_cuda"],
                        check=check, capture_output=capture_output,
                    )
            else:
                if build_only:
                    raise ValueError("build_only requires a source runner")
                program = (self.prebuilt or self.root / "prebuilt") / "bin/ww3_cuda"
            if not isinstance(case, CustomCase) or case.wind is not None or case.temperature is not None:
                raise ValueError("standalone CUDA requires a prepared CustomCase with embedded forcing")
            if output_dir is None:
                raise ValueError("choose an output_dir for the standalone forecast")
            output_dir.mkdir(parents=True, exist_ok=True)
            return subprocess.run(
                [program, "--forecast", case.directory.resolve()], cwd=output_dir,
                check=check, capture_output=capture_output,
            )
        args: list[str | Path] = list(runtime.value)
        if isinstance(case, BuiltInCase):
            args.append(case.value)
        elif isinstance(case, CustomCase):
            args.extend(("--case", case.directory))
            if case.wind is not None:
                if isinstance(case.wind, WindForecastSource):
                    if not self.source:
                        raise ValueError("automatic wind retrieval requires a source runner")
                    args.extend(("--wind", case.wind.value))
                else:
                    args.extend(("--wind", case.wind))
            if case.temperature is not None:
                args.extend(("--temp", case.temperature))
        else:
            raise TypeError("case must be a BuiltInCase or CustomCase")
        if kokkos is not None:
            if not isinstance(kokkos, KokkosPreset):
                raise TypeError("kokkos must be a KokkosPreset")
            if not runtime.uses_kokkos:
                raise ValueError("a Kokkos preset requires a Kokkos runtime")
            args.extend(("--kokkos", kokkos.value))
        if build_only:
            args.append("--build-only")
        return run_cli(self.root, args, prebuilt=self.prebuilt, source=self.source,
                       output_dir=output_dir, check=check, capture_output=capture_output)

    def fetch_latest_wind_forecast(
        self,
        duration: ForecastDuration,
        *,
        source: WindForecastSource = WindForecastSource.ECMWF_IFS,
        cycle: WindForecastCycle = WindForecastCycle.UTC_00,
        bounds: WindForecastBounds | None = None,
    ) -> Path:
        """Fetch the latest available cycle at the requested UTC hour as WW3 wind forcing."""
        if not self.source:
            raise ValueError("wind retrieval requires a source checkout")
        if not isinstance(duration, ForecastDuration):
            raise TypeError("duration must be a ForecastDuration")
        if not isinstance(source, WindForecastSource) or not isinstance(cycle, WindForecastCycle):
            raise TypeError("source and cycle must be wind forecast enum values")
        if bounds is not None and not isinstance(bounds, WindForecastBounds):
            raise TypeError("bounds must be WindForecastBounds")
        if duration is ForecastDuration.SEVEN_DAYS and cycle in (
            WindForecastCycle.UTC_06, WindForecastCycle.UTC_18,
        ):
            raise ValueError("seven days requires the 00 or 12 UTC IFS cycle")
        args: list[str | Path] = [
            "bash", self.root / "scripts" / f"{source.value}_get.sh", "-d", "latest",
            "-c", cycle.value, "-H", str(duration.value), "--print-path",
        ]
        if bounds is not None:
            args.extend(("-b", bounds.as_coordinates()))
        if any(shutil.which(tool) is None for tool in ("grib_to_netcdf", "ncks", "ncpdq", "ncdump")):
            args[:0] = ["nix", "develop", "./picasso/labs/pratico#ww3", "--command"]
        result = subprocess.run(args, cwd=self.root, check=True, stdout=subprocess.PIPE, text=True)
        wind = self.root / result.stdout.strip()
        if not wind.is_file():
            raise FileNotFoundError(f"wind downloader did not return a file: {wind}")
        return wind

    def run_quarter_degree_benchmark(
        self,
        duration: ForecastDuration,
        *runtimes: BenchmarkRuntime,
        members: int = 1,
        threads: int | None = None,
        repeats: int = 3,
        capture_output: bool = False,
    ) -> subprocess.CompletedProcess[bytes]:
        """Time selected runtimes on a shared synthetic case. Default to all four."""
        if not self.source:
            raise ValueError("the quarter-degree benchmark requires a source checkout")
        if not isinstance(duration, ForecastDuration):
            raise TypeError("duration must be a ForecastDuration")
        if any(not isinstance(runtime, BenchmarkRuntime) for runtime in runtimes):
            raise TypeError("runtimes must be BenchmarkRuntime values")
        script = self.root / "scripts/quarter_degree_benchmark.py"
        args: list[str | Path] = [
            sys.executable, script, "--hours", str(duration.value), "--grid", "241", "41",
            "--members", str(members), "--runs", str(repeats), "--parallel",
        ]
        if threads is not None:
            args.extend(("--threads", str(threads)))
        for runtime in dict.fromkeys(runtimes):
            args.extend(("--runtime", runtime.value))
        return subprocess.run(args, cwd=self.root, check=True, capture_output=capture_output)
