# Seven-day forecast benchmarking discussion

16 December 2026, Matheus Hoffmann and Ricardo Campos. Follow-up in the
[seven-day benchmark notebook](../../notebooks/7d-quarter-degree-benchmark.ipynb).

## Question

How should the next benchmark measure forecast throughput, memory and
operating requirements for the CPU and GPU configurations?

## What was discussed

- Ricardo noticed that a recent repeat was faster when his computer was near
  idle. He suggested repeating the same workload, preserving model outputs
  and wall times, and plotting individual runs as thin grey strokes with a
  thick black stroke for the mean. The notebook uses ten repeats per runtime.
- Matheus proposed a seven-day forecast horizon to approximate the workload
  of Ondas e Ventos and asked whether a larger ensemble or a much longer
  horizon would be more useful. Ricardo initially took seven days to mean
  compute time and recommended shorter runs. After the clarification, he
  agreed that a seven-day forecast horizon made sense. Larger ensembles and
  decadal runs remain separate workload questions.
- Matheus discussed comparing CPU and GPU operation over a month at four
  launches per day and renting a GPU by elapsed time. He proposed profiling
  CPU memory on the next run. The notebook adds host RAM, process RAM,
  device VRAM and temperatures, and projects four daily cycles for a
  selected month and calendar year. Four cycles are an operating scenario
  for this report.
- Matheus raised further work on the Fortran integration, fully resident
  execution, more demanding cases, and increasing regression coverage.
  He mentioned a possible speedup target beyond the result from the current
  preprint. Those items were research questions (⚠).

## Result

The [aiXiv preprint](https://aixiv.online/abs/2611.01104) reports a 12.46×
speedup for one 24-hour member and 73.9% lower component investment per
unit throughput using KaBuM prices (v, preprint v4 abstract). The comparison
assumed 16 GB of host RAM per configuration. The paper did not measure RAM
or VRAM peaks, and its purchase-cost calculation excludes operating costs.
See [Ricardo Campos's publication profile](https://scholar.google.com.br/citations?user=b25KIbUAAAAJ&hl=pt-BR).

## What it changes

Preserve the two Fortran candidate records from the 24-hour comparison.
Use the faster candidate for the seven-day comparison with CUDA, collect
telemetry during the benchmark, and use measured
seven-day runtimes with explicitly dated BRL rates for the operating
scenario. Retain native output comparisons and distinguish the forecast
comparison from the strict WW3 validation campaign.
