from collections.abc import Sequence
from os import PathLike
from subprocess import CompletedProcess
from typing import Literal

from ._runner import (
    BenchmarkRuntime as BenchmarkRuntime,
    BuiltInCase as BuiltInCase,
    CustomCase as CustomCase,
    ForecastDuration as ForecastDuration,
    Kokkos as Kokkos,
    KokkosPreset as KokkosPreset,
    ModelRuntime as ModelRuntime,
    WaveRunner as WaveRunner,
    WindForecastBounds as WindForecastBounds,
    WindForecastCycle as WindForecastCycle,
    WindForecastSource as WindForecastSource,
)

_Path = str | PathLike[str]

def run(
    runtime: _Path, *, prebuilt: _Path | None = None,
    case: Literal["smoke", "full", "coast"] | None = None,
    case_dir: _Path | None = None, gpu: bool = False, kokkos: str | None = None,
    wind: _Path | None = None, temp: _Path | None = None, repeat: int = 1,
    timers: bool = False, build_only: bool = False, output_dir: _Path | None = None,
    check: bool = True,
    capture_output: bool = False,
) -> CompletedProcess[bytes]: ...

def run_cli(
    runtime: _Path, args: Sequence[_Path], *, prebuilt: _Path | None = None,
    source: bool = False, output_dir: _Path | None = None, check: bool = True,
    capture_output: bool = False,
) -> CompletedProcess[bytes]: ...
