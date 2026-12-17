"""Sample CUDA model allocations while the timed WW3 process is alive."""

from argparse import ArgumentParser
import csv
from datetime import datetime, timezone
import os
from pathlib import Path
import time

import pynvml  # type: ignore[import-untyped]

MIB = 1024**2
INTERVAL_SECONDS = 0.2


def cuda_case(pid: int, run_root: Path) -> Path | None:
    process = Path(f"/proc/{pid}")
    try:
        if (process / "comm").read_text().strip() != "ww3_shel":
            return None
        directory = Path(os.readlink(process / "cwd"))
    except OSError:
        return None
    if (directory.is_relative_to(run_root) and directory.parent.name.endswith("-cuda")
            and (directory.name == "kokkos" or directory.name.startswith("kokkos-"))):
        return directory
    return None


def resident_mib(pid: int) -> float | None:
    try:
        contents = Path(f"/proc/{pid}/status").read_text()
    except OSError:
        return None
    for line in contents.splitlines():
        if line.startswith("VmRSS:"):
            return int(line.split()[1]) / 1024
    return None


def parent_pid(pid: int) -> int:
    try:
        tail = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()
        return int(tail[1])
    except (OSError, ValueError, IndexError):
        return 0


def in_process_tree(pid: int, supervisor: int) -> bool:
    while pid > 1:
        if pid == supervisor:
            return True
        pid = parent_pid(pid)
    return False


def monitor(run_root: Path, supervisor_pid: int, output: Path, gpu_index: int, interval: float) -> None:
    """Use one persistent NVML session and write samples only for CUDA model runs."""
    if interval <= 0 or supervisor_pid <= 0:
        raise ValueError("The sampling interval and supervisor PID must be positive.")
    pynvml.nvmlInit()
    try:
        gpu = pynvml.nvmlDeviceGetHandleByIndex(gpu_index)
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("x", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(("utc", "repeat", "gpu_c", "gpu_vram_used_mib",
                             "model_vram_used_mib", "model_host_rss_mib",
                             "sm_mhz", "memory_mhz", "gpu_power_w"))
            stream.flush()
            while Path(f"/proc/{supervisor_pid}").exists():
                start = time.monotonic()
                for info in pynvml.nvmlDeviceGetComputeRunningProcesses(gpu):
                    directory = cuda_case(info.pid, run_root)
                    if directory is None or not in_process_tree(info.pid, supervisor_pid):
                        continue
                    memory = info.usedGpuMemory
                    model_vram = memory / MIB if memory is not None and memory < 2**64 - 1 else None
                    device_vram = pynvml.nvmlDeviceGetMemoryInfo(gpu).used / MIB
                    temperature = pynvml.nvmlDeviceGetTemperature(gpu, pynvml.NVML_TEMPERATURE_GPU)
                    repeat = 1 if directory.name == "kokkos" else int(directory.name.removeprefix("kokkos-"))
                    writer.writerow((datetime.now(timezone.utc).isoformat(timespec="milliseconds"),
                                     repeat, temperature, device_vram, model_vram, resident_mib(info.pid),
                                     pynvml.nvmlDeviceGetClockInfo(gpu, pynvml.NVML_CLOCK_SM),
                                     pynvml.nvmlDeviceGetClockInfo(gpu, pynvml.NVML_CLOCK_MEM),
                                     pynvml.nvmlDeviceGetPowerUsage(gpu) / 1000))
                    stream.flush()
                time.sleep(max(0, interval - (time.monotonic() - start)))
    finally:
        pynvml.nvmlShutdown()


def main() -> None:
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--run-root", type=Path, required=True)
    parser.add_argument("--supervisor-pid", type=int, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--gpu-index", type=int, default=0)
    parser.add_argument("--interval", type=float, default=INTERVAL_SECONDS)
    args = parser.parse_args()
    monitor(args.run_root.resolve(), args.supervisor_pid, args.output, args.gpu_index, args.interval)


if __name__ == "__main__":
    main()
