from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from ww3_gpu import (
    BenchmarkRuntime, BuiltInCase, ForecastDuration, KokkosPreset, ModelRuntime, WaveRunner,
)


class WaveRunnerTest(unittest.TestCase):
    def test_forecast_encodes_runtime_and_case(self):
        runner = WaveRunner(Path("/source"), source=True)
        with patch("ww3_gpu._runner.run_cli") as launch:
            runner.run_ocean_wave_forecast(
                ModelRuntime.KOKKOS_CUDA, case=BuiltInCase.FULL, kokkos=KokkosPreset.RESIDENT,
            )
        self.assertEqual(
            launch.call_args.args[1],
            ["--ww3-gpu", "--gpu", "full", "--kokkos", "resident"],
        )
        self.assertTrue(launch.call_args.kwargs["source"])

    def test_sycl_forecast_selects_source_backend(self):
        runner = WaveRunner(Path("/source"), source=True)
        with patch("ww3_gpu._runner.run_cli") as launch:
            runner.run_ocean_wave_forecast(
                ModelRuntime.KOKKOS_SYCL, kokkos=KokkosPreset.GPU, build_only=True,
            )
        self.assertEqual(
            launch.call_args.args[1],
            ["--ww3-gpu", "--sycl", "smoke", "--kokkos", "gpu", "--build-only"],
        )
        with self.assertRaisesRegex(ValueError, "requires a source runner"):
            WaveRunner(Path("/bundle")).run_ocean_wave_forecast(ModelRuntime.KOKKOS_SYCL)

    def test_incompatible_runtime_and_raw_string_are_rejected(self):
        runner = WaveRunner(Path("/source"), source=True)
        with self.assertRaises(ValueError):
            runner.run_ocean_wave_forecast(ModelRuntime.NOAA_FORTRAN, kokkos=KokkosPreset.RESIDENT)
        with self.assertRaises(TypeError):
            runner.run_ocean_wave_forecast("noaa")

    def test_benchmark_uses_typed_duration_and_runtime(self):
        runner = WaveRunner(Path("/source with spaces"), source=True)
        with patch("ww3_gpu._runner.subprocess.run") as launch:
            runner.run_quarter_degree_benchmark(
                ForecastDuration.SEVEN_DAYS, BenchmarkRuntime.KOKKOS_OPENMP_RESIDENT,
            )
        argv = launch.call_args.args[0]
        self.assertIn("168", argv)
        self.assertEqual(argv[-2:], ["--runtime", "openmp"])

    def test_installed_candidate_fetches_semver_tag(self):
        with TemporaryDirectory() as tmp, patch("ww3_gpu._runner.version", return_value="1.0.0rc1"), patch(
            "ww3_gpu._runner.WaveRunner._fetch"
        ) as fetch:
            WaveRunner.from_release(Path(tmp))
            fetch.assert_called_once_with(Path(tmp), "refs/tags/v1.0.0-rc1")

    def test_invalid_tag_does_not_spawn_git(self):
        with TemporaryDirectory() as tmp, patch("ww3_gpu._runner.subprocess.run") as git:
            with self.assertRaises(ValueError):
                WaveRunner.from_release(Path(tmp), tag="--upload-pack=other")
            git.assert_not_called()

    def test_fetch_release_and_main_select_full_refs(self):
        for tag, expected in (
            ("v0.3.0", "refs/tags/v0.3.0"),
            (None, "refs/heads/main"),
        ):
            with self.subTest(tag=tag), TemporaryDirectory() as tmp, patch(
                "ww3_gpu._runner.subprocess.run"
            ) as git:
                directory = Path(tmp)
                runner = (
                    WaveRunner.from_release(directory, tag=tag)
                    if tag else WaveRunner.from_main(directory)
                )
                self.assertEqual(runner.root.parent, directory.resolve())
                self.assertTrue(runner.source)
                self.assertEqual(git.call_args_list[1].args[0][-1], expected)
                self.assertEqual(git.call_args_list[-2].args[0][-3:], [
                    "--no-recommend-shallow", "--", "picasso",
                ])
                self.assertEqual(git.call_args.args[0][-2:], ["WW3", "WW3-metocean-7.14"])

    def test_cuda_probe_and_openmp_fallback(self):
        import os
        from subprocess import CompletedProcess

        with (
            patch("ww3_gpu._runner.sys.platform", "linux"),
            patch.dict(os.environ, {}, clear=True),
            patch("ww3_gpu._runner.subprocess.run") as probe,
        ):
            probe.return_value = CompletedProcess([], 0, stdout=b"GPU 0: Example\n")
            self.assertIs(WaveRunner.detect_model_runtime(), ModelRuntime.KOKKOS_CUDA)
            with patch.dict(os.environ, {"CUDA_VISIBLE_DEVICES": "-1"}):
                self.assertIs(WaveRunner.detect_model_runtime(), ModelRuntime.KOKKOS_OPENMP)
            probe.side_effect = FileNotFoundError
            self.assertIs(WaveRunner.detect_model_runtime(), ModelRuntime.KOKKOS_OPENMP)

    def test_wind_source_is_forwarded_to_forecast_runner(self):
        from ww3_gpu import CustomCase, WindForecastSource

        runner = WaveRunner(Path("/source"), source=True)
        with patch("ww3_gpu._runner.run_cli") as launch:
            runner.run_ocean_wave_forecast(
                case=CustomCase(directory=Path("my-case"), wind=WindForecastSource.ECMWF_IFS),
            )
        self.assertEqual(launch.call_args.args[1][-2:], ["--wind", "ifs"])

    def test_wind_fetch_returns_existing_path_even_with_spaces(self):
        from subprocess import CompletedProcess
        from ww3_gpu import WindForecastBounds, WindForecastCycle

        with TemporaryDirectory() as tmp, patch(
            "ww3_gpu._runner.shutil.which", return_value="/tool",
        ), patch("ww3_gpu._runner.subprocess.run") as launch:
            runner = WaveRunner(Path(tmp), source=True)
            file = runner.root / "the wind.nc"
            file.touch()
            launch.return_value = CompletedProcess([], 0, stdout="the wind.nc\n")
            self.assertEqual(runner.fetch_latest_wind_forecast(
                ForecastDuration.TWENTY_FOUR_HOURS,
                cycle=WindForecastCycle.UTC_12,
                bounds=WindForecastBounds(west=-50, east=-40, south=-27, north=-20),
            ), file)
            self.assertEqual(launch.call_args.args[0][2:], [
                "-d", "latest", "-c", "12", "-H", "24", "--print-path",
                "-b", "-50.0000,-40.0000,-27.0000,-20.0000",
            ])
