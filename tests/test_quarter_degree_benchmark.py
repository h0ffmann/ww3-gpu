"""Check forecast periods without building or running WW3."""

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from scripts import quarter_degree_benchmark as benchmark


class ForecastPeriodTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which("just"), "just is unavailable")
    def test_just_alias_passes_seven_day_to_the_heavy_recipe(self):
        with tempfile.TemporaryDirectory() as tmp:
            python = Path(tmp) / "python3"
            python.write_text("#!/bin/bash\nprintf '%s\\n' \"$@\"\n")
            python.chmod(0o755)
            env = {**os.environ, "PATH": tmp + os.pathsep + os.environ["PATH"]}
            for command, extra in (
                (["benchmark-quarter-degree-heavy"], []),
                (["benchmark-quarter-degree-heavy", "--seven-day"], ["--seven-day"]),
                (["bqdh7"], ["--seven-day"]),
            ):
                with self.subTest(command=command):
                    result = subprocess.run(
                        ["just", *command], cwd=benchmark.ROOT, env=env,
                        check=True, capture_output=True, text=True,
                    )
                    self.assertEqual(result.stdout.splitlines(), [
                        "scripts/quarter_degree_benchmark.py", "--grid", "241", "41",
                        "--members", "5", "--hours", "24", "--parallel", *extra,
                    ])

    def test_heavy_cases_use_the_same_period_for_all_runtimes(self):
        for options, hours, stop in (
            ([], 24, "20200102 000000"),
            (["--seven-day"], 168, "20200108 000000"),
            (["--seven-day", "--hours", "12"], 12, "20200101 120000"),
        ):
            with self.subTest(options=options), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                shutil.copytree(benchmark.ROOT / "examples/01-fetch-limited-growth",
                                root / "examples/01-fetch-limited-growth")
                argv = ["benchmark", "--grid", "241", "41", "--members", "5",
                        "--hours", "24", "--parallel", "--threads", "2", *options]
                perf = {"perf_ref_commit": "metocean", "ww3_commit": "fork",
                        "ww3_s": "1 1 1", "ww3gpu_s": "1 1 1"}
                with (
                    patch.object(benchmark, "ROOT", root),
                    patch("sys.argv", argv),
                    patch("builtins.print"),
                    patch.object(benchmark, "revision", return_value="driver"),
                    patch.object(benchmark, "build_noaa", return_value=("noaa", root)),
                    patch.object(benchmark, "noaa_runs", return_value=[1, 1, 1]) as noaa,
                    patch.object(benchmark, "kokkos_runs", return_value=perf) as kokkos,
                ):
                    benchmark.main()

                cases = [call.args[1] for call in noaa.call_args_list]
                self.assertEqual(len(cases), 5)
                for device in ("cpu", "gpu"):
                    self.assertEqual(
                        [call.args[1] for call in kokkos.call_args_list if call.args[2] == device],
                        cases,
                    )
                for i, case in enumerate(cases, 1):
                    self.assertEqual(case.name, f"quarter-degree-{hours}h-{i:03d}")
                    namelist = (case / "ww3_shel.nml").read_text()
                    self.assertRegex(namelist, rf"DOMAIN%STOP\s*= '{stop}'")
                    self.assertIn(f"DATE%FIELD = '20200101 000000' '3600' '{stop}'", namelist)
                summary = (cases[0].parent / "summary.tsv").read_text()
                self.assertIn(f"; {hours} hours; members: 5", summary)
                for label in ("NOAA Fortran", "MetOcean Fortran",
                              "Kokkos OpenMP resident", "Kokkos CUDA resident"):
                    self.assertIn(f"\n{label}\t", summary)

    def test_selecting_only_metocean_does_not_launch_other_benchmark_arms(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            shutil.copytree(benchmark.ROOT / "examples/01-fetch-limited-growth",
                            root / "examples/01-fetch-limited-growth")
            with (
                patch.object(benchmark, "ROOT", root),
                patch("sys.argv", ["benchmark", "--runtime", "metocean"]),
                patch("builtins.print"),
                patch.object(benchmark, "revision", return_value="pinned"),
                patch.object(benchmark, "build_noaa") as noaa,
                patch.object(benchmark, "metocean_runs", return_value=[1, 2, 3]) as metocean,
                patch.object(benchmark, "kokkos_runs") as kokkos,
            ):
                benchmark.main()
            noaa.assert_not_called()
            kokkos.assert_not_called()
            metocean.assert_called_once()
            summary = next(root.glob("build/quarter-degree-*/summary.tsv")).read_text()
            self.assertIn("MetOcean Fortran\tpinned\t2.000\t", summary)
