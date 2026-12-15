# SPDX-License-Identifier: MIT
import os
from pathlib import Path
from subprocess import CalledProcessError
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import ww3_gpu


class RunnerTests(unittest.TestCase):
    def setUp(self):
        temporary = TemporaryDirectory(prefix="ww3 gpu ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.prebuilt = self.root / "prebuilt"
        self.prebuilt.mkdir()
        self.runner = self.root / "scripts/ww3-gpu.sh"
        self.runner.parent.mkdir()
        self.runner.write_text(
            "printf '%s\\0' \"$WW3GPU_PREBUILT\" \"$@\"\n"
            "printf 'runner diagnostic\\n' >&2\n"
        )

    def test_default_cpu_case(self):
        result = ww3_gpu.run(self.root, capture_output=True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(
            result.stdout.split(b"\0")[:-1],
            [os.fsencode(self.prebuilt), b"--ww3-gpu", b"smoke", b"--cpu"],
        )

    def test_gpu_case_preserves_paths_and_literals(self):
        folder = "case with spaces"
        prefix = self.root / "another prefix"
        prefix.mkdir()
        previous = os.environ.get("WW3GPU_PREBUILT")
        result = ww3_gpu.run(
            self.root,
            prebuilt=prefix,
            case_dir=Path(folder),
            gpu=True,
            kokkos="resident",
            wind=Path("wind file.nc"),
            temp="temp $(literal).nc",
            capture_output=True,
        )
        self.assertEqual(
            result.stdout.split(b"\0")[:-1],
            [
                os.fsencode(prefix), b"--ww3-gpu", b"--case", os.fsencode(folder),
                b"--gpu", b"--kokkos", b"resident", b"--wind", b"wind file.nc",
                b"--temp", b"temp $(literal).nc",
            ],
        )
        self.assertEqual(os.environ.get("WW3GPU_PREBUILT"), previous)

    def test_diagnostics_and_repeated_cases(self):
        result = ww3_gpu.run(
            self.root, case="full", gpu=True, repeat=3, capture_output=True
        )
        self.assertEqual(
            result.stdout.split(b"\0")[1:-1],
            [b"--ww3-gpu", b"full", b"--gpu", b"--repeat", b"3"],
        )
        result = ww3_gpu.run(
            self.root, timers=True, build_only=True, capture_output=True
        )
        self.assertEqual(
            result.stdout.split(b"\0")[1:-1],
            [b"--ww3-gpu", b"smoke", b"--cpu", b"--timers", b"--build-only"],
        )
        with self.assertRaises(ValueError):
            ww3_gpu.run(self.root, timers=True, repeat=2)
        with self.assertRaises(ValueError):
            ww3_gpu.run(self.root, repeat=0)

    def test_cli_keeps_aliases_option_forms_and_order(self):
        args = ["--hoff", "--case", Path("case directory"), "--kokkos=resident", "--gpu"]
        result = ww3_gpu.run_cli(self.root, args, capture_output=True)
        self.assertEqual(
            result.stdout.split(b"\0")[1:-1],
            [b"--hoff", b"--case", b"case directory", b"--kokkos=resident", b"--gpu"],
        )
        with self.assertRaises(TypeError):
            ww3_gpu.run_cli(self.root, "--help")

    def test_output_root_only_changes_child_environment(self):
        with self.runner.open("a") as script:
            script.write('printf "%s" "$WW3GPU_RUNS"\n')
        destination = self.root / "case outputs"
        with patch.dict(os.environ, {"WW3GPU_RUNS": "/saved-output"}):
            result = ww3_gpu.run(self.root, output_dir=destination, capture_output=True)
            self.assertEqual(result.stdout.split(b"\0")[-1], os.fsencode(destination))
            self.assertEqual(os.environ["WW3GPU_RUNS"], "/saved-output")

    def test_source_mode_is_explicit(self):
        self.prebuilt.rmdir()
        with patch.dict(os.environ, {"WW3GPU_PREBUILT": "/existing"}):
            result = ww3_gpu.run_cli(self.root, ["--help"], source=True, capture_output=True)
            self.assertEqual(result.stdout, b"\0--help\0")
            self.assertEqual(os.environ["WW3GPU_PREBUILT"], "/existing")
        with self.assertRaises(ValueError):
            ww3_gpu.run_cli(self.root, ["--help"], source=True, prebuilt=self.prebuilt)

    def test_runner_failure(self):
        with self.runner.open("a") as script:
            script.write("exit 7\n")
        with self.assertRaises(CalledProcessError) as raised:
            ww3_gpu.run(self.root, gpu=True, capture_output=True)
        self.assertEqual(raised.exception.returncode, 7)
        self.assertEqual(raised.exception.stderr, b"runner diagnostic\n")
        result = ww3_gpu.run(self.root, check=False, capture_output=True)
        self.assertEqual(result.returncode, 7)

    def test_invalid_case_selection(self):
        with self.assertRaises(ValueError):
            ww3_gpu.run(self.root, case="full", case_dir="custom")
        with self.assertRaises(ValueError):
            ww3_gpu.run(self.root, case="--help")
        with self.assertRaises(ValueError):
            ww3_gpu.run(self.root, wind="ifs")

    def test_missing_runtime_or_prebuilt(self):
        with self.assertRaisesRegex(FileNotFoundError, "prebuilt"):
            ww3_gpu.run(self.root, prebuilt=self.root / "absent")
        self.runner.unlink()
        with self.assertRaisesRegex(FileNotFoundError, "runner"):
            ww3_gpu.run(self.root)


class RepositoryRunnerTests(unittest.TestCase):
    @unittest.skipUnless(os.environ.get("WW3_GPU_TEST_ROOT"), "needs a repository checkout")
    def test_actual_runner_help(self):
        result = ww3_gpu.run_cli(
            os.environ["WW3_GPU_TEST_ROOT"], ["--help"], source=True,
            check=False, capture_output=True,
        )
        self.assertEqual(result.returncode, 64, result.stderr)
        for option in [b"--ww3-gpu", b"--repeat", b"--timers", b"--build-only"]:
            self.assertIn(option, result.stdout)

    @unittest.skipUnless(os.environ.get("WW3_GPU_TEST_ROOT"), "needs a repository checkout")
    def test_actual_runner_reports_missing_prebuilt_cuda(self):
        with TemporaryDirectory() as directory:
            result = ww3_gpu.run(
                os.environ["WW3_GPU_TEST_ROOT"],
                prebuilt=directory,
                gpu=True,
                check=False,
                capture_output=True,
            )
        self.assertEqual(result.returncode, 64, result.stderr)
        self.assertIn(b"are CPU only", result.stderr)
