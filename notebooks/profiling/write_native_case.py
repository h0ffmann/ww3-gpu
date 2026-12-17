"""Write both complete, synthetic WW3 cases and prepare their model grids."""
import argparse
import importlib.util
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def write_cases(grid: Path, destination: Path) -> None:
    spec = importlib.util.spec_from_file_location(
        "quarter_degree_benchmark", ROOT / "scripts/quarter_degree_benchmark.py"
    )
    if spec is None or spec.loader is None:
        raise ImportError("Missing quarter-degree case writer")
    benchmark = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(benchmark)
    destination.mkdir(parents=True, exist_ok=False)
    for hours in (24, 168):
        case = destination / f"quarter-degree-{hours}h"
        benchmark.make_case(case, 241, 41, 10.0, hours)
        with (case / "grid.log").open("w") as log:
            subprocess.run([grid.resolve()], cwd=case, check=True, stdout=log,
                           stderr=subprocess.STDOUT)
        for name in ("mod_def.ww3", "ST4TABUHF2.bin"):
            if not (case / name).stat().st_size:
                raise ValueError(f"Empty grid product {name}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ww3_grid", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    write_cases(args.ww3_grid, args.destination)
