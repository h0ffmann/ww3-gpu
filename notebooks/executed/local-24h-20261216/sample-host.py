# SPDX-License-Identifier: MIT
import csv
from datetime import datetime, timezone
import os
from pathlib import Path
import signal
import subprocess
import sys

directory = Path(sys.argv[1])
directory.mkdir(parents=True, exist_ok=True)
cpu_sensor = next(p.with_name(p.name.replace("_label", "_input"))
                  for p in Path("/sys/class/hwmon").glob("hwmon*/temp*_label")
                  if p.read_text().strip() == "Package id 0")

def sample_gpu():
    out = subprocess.check_output(
        ["nvidia-smi", "-i", "0",
         "--query-gpu=temperature.gpu,memory.used,utilization.gpu,power.draw",
         "--format=csv,noheader,nounits"], text=True, timeout=5,
    )
    return tuple(float(x.strip()) for x in out.strip().split(","))

def job_tree(root):
    entries = {}
    for line in subprocess.check_output(
        ["ps", "-eo", "pid=,ppid=,rss=,comm="], text=True,
    ).splitlines():
        pid, parent, rss, name = line.split(maxsplit=3)
        entries[int(pid)] = (int(parent), int(rss), name)
    ids = {root}
    while True:
        children = {pid for pid, (parent, _, _) in entries.items() if parent in ids}
        if not children - ids:
            break
        ids.update(children)
    return {pid: entries[pid] for pid in ids if pid in entries}

def model_runtime(cwd):
    if cwd.name.startswith("noaa-quarter-degree-"):
        return "NOAA Fortran"
    if cwd.name.startswith("ww3-quarter-degree-"):
        return "MetOcean Fortran"
    if cwd.name.startswith("kokkos") and cwd.parent.name.startswith("ww3-gpu-quarter-degree-"):
        return ("Kokkos CUDA resident" if cwd.parent.name.endswith("-cuda")
                else "Kokkos OpenMP resident")
    return "validation"

def model_sample(entries):
    labels = set()
    rss = 0
    for pid, (_, resident, name) in entries.items():
        if name != "ww3_shel":
            continue
        try:
            cwd = Path(os.readlink(f"/proc/{pid}/cwd"))
        except (FileNotFoundError, PermissionError):
            continue
        labels.add(model_runtime(cwd))
        rss += resident
    label = next(iter(labels)) if len(labels) == 1 else "mixed" if labels else "setup"
    return label, round(rss / 1024, 1)

def stop(process):
    descendants = job_tree(process.pid)
    for pid in descendants.keys() - {process.pid}:
        try:
            os.kill(pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
    try:
        os.killpg(process.pid, signal.SIGTERM)
    except ProcessLookupError:
        pass

if sample_gpu()[0] >= 72:
    raise SystemExit("GPU at or above the 72 C start threshold")
with (directory / "telemetry.csv").open("w", newline="") as telemetry, (directory / "papermill.log").open("w") as log:
    writer = csv.writer(telemetry)
    writer.writerow(["utc", "cpu_package_c", "host_ram_total_minus_available_mib",
                     "job_summed_rss_mib", "gpu_c", "gpu_vram_used_mib",
                     "gpu_util_pct", "gpu_power_w", "runtime", "model_summed_rss_mib"])
    child = subprocess.Popen(sys.argv[2:], stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
    try:
        while child.poll() is None:
            cpu = int(cpu_sensor.read_text()) / 1000
            memory = {key.rstrip(":"): int(val) for key, val, *_ in
                      (line.split() for line in Path("/proc/meminfo").read_text().splitlines())}
            ram = (memory["MemTotal"] - memory["MemAvailable"]) / 1024
            gpu = sample_gpu()
            entries = job_tree(child.pid)
            rss = sum(resident for _, resident, _ in entries.values()) / 1024
            runtime, model_rss = model_sample(entries)
            writer.writerow([datetime.now(timezone.utc).isoformat(timespec="seconds"),
                             cpu, round(ram, 1), round(rss, 1), *gpu, runtime, model_rss])
            telemetry.flush()
            if cpu >= 90 or gpu[0] >= 78:
                raise RuntimeError(f"Temperature stop: CPU {cpu} C, GPU {gpu[0]} C")
            try:
                child.wait(timeout=2)
            except subprocess.TimeoutExpired:
                pass
    except BaseException:
        stop(child)
        raise
sys.exit(child.returncode)
