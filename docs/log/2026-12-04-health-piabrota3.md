# health grows h2 and h3 on the owner's runner piabrota3

Date, agent, 2026-12-04. Session: `42-m8-local-rank`, PR #267.

## Question

The owner asked (2026-12-04, this session): "in this new PR also implement --cpu with MPI and
ww3-gpu --gpu smoke, running on piabrota3, host linux subscribed via GHA". How do the two
combinations enter CI without breaking the GPU supervision rule (AGENTS.md: a typed "yes" at a
terminal, no `WW3GPU_GPU_CONFIRMED` set by an agent) and without putting the owner's host on a
pull request's code path?

## What was done

The owner chose the GPU mechanism in this session: the repository variable. `scripts/ww3-gpu.sh`
now accepts `WW3GPU_GPU_CONFIRMED=1` as the owner's standing yes beside the typed one; the job
h2 passes it from `vars.WW3GPU_GPU_CONFIRMED`, a repository variable only the owner can set.
Unset, the gate exits 7 before any build, so the job fails and nothing runs. An agent never
sets the variable; AGENTS.md and `.omp/RULES.md` (through `scripts/omp_sync.py --write`)
record the exception.

The first draft put h2 and h3 in `health.yml` behind a same-repository `if:`. The
security review (report-only, this session) rejected it with confidence 9: GitHub runs a pull
request's own workflow files, so a fork's PR can edit the guard away and execute on the
owner's persistent host; `scripts/runner.sh check-workflows` (ci.yml's lint job) already
forbids any non-dispatch trigger on a self-hosted workflow for exactly this reason. The final
shape is the rule of `regtest-selected.yml`:

- **`.github/workflows/health-piabrota3.yml`**, a new file, `workflow_dispatch` its only
  trigger, both jobs with the owner-only `if:` (`github.actor` and `github.triggering_actor`
  both the repository owner), literal `runs-on: [self-hosted, linux, piabrota3]`, one shared
  concurrency group, pinned checkout and upload-artifact SHAs, `persist-credentials: false`.
  `health.yml` is unchanged: h1 stays on GitHub-hosted runners, on every pull request.
- **h2** (`--ww3-gpu smoke --gpu`): the CUDA smoke, 120 min timeout, the owner's standing yes
  from the repository variable.
- **h3** (`WW3GPU_MPI_RANKS=2 WW3GPU_SWITCH=switch_lab_mpi --ww3-gpu smoke --cpu`): the MPI
  CPU smoke, two ranks (the owner's choice), 60 min timeout.
- Both check `nix` and `git` on the runner's PATH and run `scripts/runner.sh check-workflows`
  themselves, fetch the submodules as h1 does, and upload `build/runs/` as an artifact.
- The gate's self-test probe now unsets `WW3GPU_GPU_CONFIRMED` explicitly, so a developer's
  environment cannot turn the refusal probe into a run.

## Commands and results

- `bash -n scripts/ww3-gpu.sh`; `shellcheck -S warning scripts/ww3-gpu.sh`: clean (v).
- `bash scripts/ww3-gpu.sh --self-test`: ok, including the no-terminal refusal probe;
  `bash scripts/gpu_supervised.sh --self-test`: ok; `bash scripts/runner.sh --self-test`: ok (v).
- `bash scripts/runner.sh check-workflows`: "every self-hosted workflow is dispatch-only and
  owner-only" (v). The new YAML parses (v).
- `python3 scripts/omp_sync.py --write` then `--check`: current (v).
- `vale` on the changed Markdown: 0 errors (v).
- No job has run yet ⚠. What the owner owes the setup: the runner registration with the label
  `piabrota3` on that host (the repository's runner list was empty when this was written ⚠),
  ephemerally just before a dispatch as `regtest-selected.yml` prescribes
  (`WW3GPU_RUNNER_LABELS=piabrota3 WW3GPU_RUNNER_NAME=ww3-gpu-piabrota3 scripts/runner.sh register`),
  the repository variable `WW3GPU_GPU_CONFIRMED=1` for h2, and the Actions setting "Require
  approval for all external contributors".

## Result

h1 is untouched. h2 and h3 run only when the owner dispatches them on a branch, on the owner's
host; the first GPU smoke in CI is still ahead ⚠, and it is the owner's standing yes that
allows it, not an agent's workaround. The dispatch of this PR's branch is the first exercise of
the M8 unit under MPI (h3) and the first CUDA build of the port in CI since the build sweep
([log](2026-12-04-cuda-build-sweep.md)) (h2).

## What it changes

The GPU rule of AGENTS.md (the standing yes), the health table of
`docs/REPO_GUIDE_202611.md`, and the gate of `scripts/ww3-gpu.sh`. The M8 unit of the same PR
is untouched by this.
