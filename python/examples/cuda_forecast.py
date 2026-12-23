"""Run a prebuilt WW3-GPU bundle on one selected NVIDIA GPU."""

import argparse
import os
from pathlib import Path
import subprocess


def positive_mib(value: str) -> int:
    size = int(value)
    if size < 1:
        raise argparse.ArgumentTypeError("batch size must be positive")
    return size


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runtime", type=Path, help="extracted runtime directory containing BUILD_INFO")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--gpu", required=True, help="GPU UUID from nvidia-smi -L")
    parser.add_argument("--propagation-mib", type=positive_mib, default=1024)
    parser.add_argument("--source-mib", type=positive_mib, default=512)
    parser.add_argument("--full", action="store_true", help="run the built-in full case after smoke")
    args = parser.parse_args()
    if not args.gpu.startswith("GPU-") or "," in args.gpu:
        parser.error("select a single GPU UUID from nvidia-smi -L")
    info = (args.runtime / "BUILD_INFO").read_text()
    print(info, flush=True)
    subprocess.run(
        ["nvidia-smi", "-i", args.gpu, "--query-gpu=name,compute_cap,memory.free,temperature.gpu",
         "--format=csv"], check=True,
    )
    os.environ.update(
        CUDA_VISIBLE_DEVICES=args.gpu,
        WW_KOKKOS_PROP3_BATCH_MIB=str(args.propagation_mib),
        WW_KOKKOS_SRCE_BATCH_MIB=str(args.source_mib),
    )
    from ww3_gpu import BuiltInCase, KokkosPreset, ModelRuntime, WaveRunner

    runner = WaveRunner(args.runtime)
    cases = [BuiltInCase.SMOKE]
    if args.full:
        cases.append(BuiltInCase.FULL)
    for case in cases:
        output = args.output.resolve() / case.value
        output.mkdir(parents=True, exist_ok=False)
        runner.run_ocean_wave_forecast(
            ModelRuntime.KOKKOS_CUDA, case=case, kokkos=KokkosPreset.RESIDENT, output_dir=output,
        )


if __name__ == "__main__":
    main()
