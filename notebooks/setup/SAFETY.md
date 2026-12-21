# Safety review of the 24-hour benchmark notebook

Review date: 2026-12-16. The review covers the merged notebook at
[0b2fce4](https://github.com/h0ffmann/ww3-gpu/commit/0b2fce4) and the safeguards in this change.

## V0. Review by Codex

(v) With both live flags off, the notebook loads a local TSV and renders
figures with NumPy, pandas and Matplotlib. It replaces previous analysis
exports with the same names under its build directory. This path starts
no model, compiler, MPI ranks or CUDA kernel.

(v) The live paths initialize model and toolchain submodules. The runner
can download Nix inputs and compile WW3 and Kokkos. A composite benchmark
can also fetch and build an upstream NOAA baseline. The 24-hour duration
is simulated time. The summary measures the wall time of the model
executable. Build and output preparation take additional time.
[Python launcher](../../python/package/ww3_gpu/_runner.py) and
[benchmark driver](../../scripts/quarter_degree_benchmark.py).

| Finding | Consequence | Disposition |
|---|---|---|
| Live runs previously chose CUDA if the NVIDIA driver reported a device. The resident runner starts without terminal confirmation. | A user starting a smoke run could unexpectedly load the GPU that serves the display. | Live runs start on CPU. CUDA requires an explicit notebook setting and a visible device. |
| The prior default used the full CPU affinity for workers and MetOcean ranks. The smoke ignored the worker setting. | A shared desktop or a quota-constrained container can become unresponsive. CUDA comparisons still run CPU reference cases. | The default uses at most four affinity-visible workers and one timing arm. The smoke applies the selected worker count to OpenMP and compiler jobs. |
| The notebook has no automatic thermal stop, wall-time limit or process-group cleanup guarantee. | The display can stall. A run interrupted in Jupyter can leave partial files or workers. | Use the staged V1 checks, a separate monitoring terminal and a dedicated checkout. |

(v) The log screen covered all tracked entries under `docs/log/` at the
review commit. Reproduce it with
`git grep -inE 'thermal|overheat|power|temperature|Xid|oversubscrib|killed|scratch|driver|out of memory' HEAD -- docs/log`.

- The [archived 24-hour first member](../../docs/log/2026-12-06-quarter-degree-24h-cuda-spot.md)
  completed repeats on an Intel Core i9-14900 and GeForce RTX 4090. Its
  output checks apply to that member. It supplies no thermal trace for the
  timing comparison and leaves full ensemble and strict matrix evidence pending.
- The [supervised CUDA matrix](../../docs/log/2026-12-06-resident-cuda-validation.md)
  sampled 39 to 48 °C. Its supervisor admitted work below 72 °C and
  stopped its own process group at 78 °C or if telemetry failed. The
  [ESMF replay](../../docs/log/2026-12-07-esmf-resident-cuda-parity.md)
  reported a 51 °C peak. The logs describe separate workloads and give
  their own sampling commands.
- The [CPU GFS risk run](../../docs/log/2026-10-19-gfs-risk-runs.md) records
  a surviving process chain and oversubscription after cancellation. The
  [CUDA scratch investigation](../../docs/log/2026-12-05-cuda-srce-scratch-guard.md)
  records a model failure at a stale revision.

**Risk judgment.** The archived analysis has low hardware risk. On
healthy hardware with adequate cooling and power, permanent damage from
the live paths appears unlikely. They perform normal compute and device
queries. Live runs can still heat the machine, saturate resources,
interrupt the display or expose an existing hardware or driver fault.
Observed temperatures are specific to their runs. NVIDIA documents
device-specific thermal protections. Intel documents default settings
and firmware guidance for affected desktop processors.
[NVIDIA SMI](https://docs.nvidia.com/deploy/nvidia-smi/index.html).
[Intel processor stability guidance](https://community.intel.com/t5/Blogs/Tech-Innovation/Client/Intel-Core-13th-and-14th-Gen-Desktop-Instability-Root-Cause/post/1633446).

## V1. Personal verification by the operator

1. Run the archived analysis first. Save open work and use a dedicated
   checkout if another notebook or build is using this repository.
2. Start with a CPU smoke. Keep `RUN_BENCHMARK = False` and
   `USE_CUDA = False`. Set `RUN_SMOKE = True` and use `THREADS = 2` if the
   job allocation permits. Check temperatures with `watch -n 2 sensors`
   where supported. Check RAM and disk with `free -h` and `df -h . /nix/store`.
3. For CUDA, confirm device visibility and current workloads with
   `nvidia-smi`. Select the reserved device explicitly on a multi-GPU host.
   In a separate terminal, replace `0` with the assigned NVIDIA device index.

   ~~~sh
   nvidia-smi -i 0 \
     --query-gpu=temperature.gpu,utilization.gpu,power.draw,memory.used \
     --format=csv -l 2
   ~~~

4. With monitoring active, enable `USE_CUDA` and repeat the resident smoke.
   Stop on telemetry loss, instability or your device's operating limit.
   The archived 78 °C cutoff belongs to its supervised matrix run.
5. After a clean smoke, try one member before enabling comparisons. If you
   interrupt the notebook, verify its WW3, MPI and build descendants exited
   before relaunching. Identify the specific run in the process tree.
6. Fill in the notebook's V1 record with the commit, resource allocation,
   comparison verdict, peak telemetry and log path. Leave untested routes
   marked pending.

## What the runtime records

| Signal | Built-in recording | How to observe it separately |
|---|---|---|
| CPU temperature | None in the model runner or benchmark driver. | `watch -n 2 sensors` on Linux, if the machine exposes the sensors. |
| CPU RAM | No periodic samples or peak process-tree RSS. The benchmark records load averages, which are a separate metric. | `vmstat -w 2` for system-wide memory and swap. Use `pidstat -r -p PID 2` for a specific process where sysstat is installed. Sample MPI ranks separately or use job-level memory accounting to cover the entire job. |
| GPU temperature, utilization, power and VRAM | The runner checks GPU visibility and records the model and driver for CUDA timings. It does not sample these load signals. The separately supervised matrix replays logged these signals for the whole device. | Use the NVIDIA query above. Add `timestamp` to the query fields and `-f gpu-telemetry.csv` to save samples. The `memory.used` field covers the selected GPU, including other processes. |

`gpu_supervised.sh` checks device visibility and requests confirmation for
the workflows that call it. It is not the separate thermal supervisor
described in the replay log.
[GPU confirmation helper](../../scripts/gpu_supervised.sh) and
[runner timing fields](../../scripts/ww3-gpu.sh).

## Collect telemetry with minimal timing interference

Keep sampling outside the notebook and outside the timed model code. Start
one GPU sampler before the run. Write to a new local file and inspect it
afterward. Replace `0` with the assigned device and stop the sampler with
Ctrl+C when the run ends.

~~~sh
nvidia-smi -i 0 -l 2 --format=csv \
  --query-gpu=timestamp,temperature.gpu,utilization.gpu,power.draw,memory.used \
  > gpu-telemetry.csv
~~~

For CPU temperature, use a separate terminal and sample only the needed
sensors at a similar cadence. For CPU RAM, prefer reading a dedicated
scheduler job's cgroup v2 `memory.peak` once after the run, before the
cgroup is removed. The kernel counts memory charged to that cgroup and
its descendants, including caches. It is a job-level memory peak.
`vmstat` reports the host and `pidstat -r` reports individual processes.

Leave a CPU outside the benchmark allocation for monitoring when practical.
Avoid live plotting, profilers and high-rate polling during a timing run.
A two-second trace can miss short peaks. For detailed telemetry, use a
separate diagnostic replay with faster sampling. Compare otherwise
identical repeated runs with and without the sampler if you need to
quantify its overhead. Keep supervision active where required and report
the telemetry mode and interval with the timing.
[Linux cgroup v2 memory accounting](https://docs.kernel.org/admin-guide/cgroup-v2.html).
