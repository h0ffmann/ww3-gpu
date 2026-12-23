# Preprint: wave models on GPUs

**[Read the two-page English preprint, v11](v11/paper.pdf)** (23 December 2026).
The [source](v11/paper.md) includes the calculation for all six global trials.
Run `cd pubs/preprint/v11 && xelatex paper.tex` to build the [submission source](v11/paper.tex).
The revision in the footer identifies the data in ww3-gpu v1.0.1.
The [regional study](https://aixiv.online/abs/2611.01104v10) uses a different grid and solver.

## Earlier bilingual edition

**Status: preprint, not peer reviewed.** A note that compares two ports of WAVEWATCH III (WW3)
held to the same rule, the Fortran's bits: this repository's C++/Kokkos port and the Rust port in
[h0ffmann/chaceon](https://github.com/h0ffmann/chaceon). It is the contribution prepared for
aiXiv, first submitted on 11 November and revised on 17 December 2026. Authors: Matheus Hoffmann, Pedro Veras Guimarães, PhD (UFSC) and Pedro
Cruz, D.Sc. (UFRJ); the ORCIDs are in `metadata.md` and match the public ORCID records (v,
`pub.orcid.org`, read 2026-11-11).

| File | What it is |
|---|---|
| [`metadata.md`](metadata.md), [`prose/`](prose/) | The source, Pandoc Markdown, in ASD-STE100 style |
| [`refs.bib`](refs.bib) | The references |
| [`figures/`](figures/) | Figure 1 of each edition, the dark Archify drawing `docs/archify/ww3-gpu-runtimes{,-pt}.pdf`, drawn for the 174 mm column ([`DESIGN.md`](../../DESIGN.md), "Pictures in a paper"); `scripts/preprint.sh` copies it at every build |
| [`format/`](format/) | The LaTeX template and pandoc-crossref settings of h0ffmann/closed-source (MIT) at `6b3aae5` |
| [`wave-models-on-gpus.tex`](wave-models-on-gpus.tex) | The LaTeX that pandoc writes, the source for the submission bundle |
| [`wave-models-on-gpus.pdf`](wave-models-on-gpus.pdf) | The PDF, XeLaTeX run twice |
| [`prose-pt-BR/`](prose-pt-BR/), [`wave-models-on-gpus.pt-BR.pdf`](wave-models-on-gpus.pt-BR.pdf) | The Brazilian Portuguese edition, translated from the controlled English and written in [Português Técnico Controlado](https://github.com/kayquer/portugues-tecnico-controlado) (Kayque Rotondo, MIT, `8938f58`), level `descritivo`; `prose-pt-BR/00-metadata.md` overrides the title, abstract, language and labels |

`just preprint` builds both editions, with pandoc, pandoc-crossref and XeLaTeX from h0ffmann/picasso's
`labs/paper` shell; `just preprint --self-test` checks that the inputs exist.

## Methodology manuscript sample

The [working manuscript and its evidence](methodology-sample/README.md) reconstruct
the direct Fortran-to-Kokkos port from repository history and compare the method with FESOM2.

## December 2026 evidence

The [earlier paper](https://aixiv.online/abs/2611.01104v8) reports the 24-hour and seven-day
notebook measurements. Both editions use the same [cost calculation](component_cost.py).
The [PR inventory](merged-prs.tsv) records one primary category per title. The
[trace index](public-traces.tsv) contains public metadata and SHA-256 hashes only.

Run `python3 pubs/preprint/evidence.py` from a full clone to check Git ancestry and
recount the frozen tables (v). For the source PR list, run
`gh api --paginate 'repos/h0ffmann/ww3-gpu/pulls?state=closed&per_page=100' --jq '.[] | select(.merged_at != null and .merged_at <= "2026-12-17T07:10:18Z") | .number'`.
Use `curl -fsSL 'https://aixiv.online/api/v1/traces?paper=2611.01104'` for live trace metadata.
The local inventory is a separate author observation ⚠. Private sessions are excluded
from this repository. The public counts can change after the snapshot.

## arXiv

`just preprint-arxiv` writes `build/arxiv/wave-models-on-gpus-arxiv.tar.gz`, the English
edition's source for arXiv: the committed `.tex` with the Git revision written in, `figures/runtimes.pdf`,
`DejaVuSans.ttf` (the font of the ⚠ mark, which `metadata.md` loads by file name) and a
`00README.json` that asks for `xelatex` on TeX Live 2023. It then unpacks the tarball into an
empty directory, runs XeLaTeX twice there, and fails on an error, a missing glyph or an
undefined reference (`scripts/preprint_arxiv.sh`). CI does the same on every change to
`pubs/preprint/` ([`arxiv.yml`](../../.github/workflows/arxiv.yml)), inside the `texlive/texlive:TL2023-historic`
image pinned by digest, and each `v*` release gets
the tarball as an asset ([`release.yml`](../../.github/workflows/release.yml)). Built here, the
bundle's PDF has the same 7 pages and the same text as `wave-models-on-gpus.pdf` except the
revision stamp (v, `pdftotext` of both, in that image and in Ubuntu 24.04's TeX Live 2023, 2026-11-11).

The upload stays manual. arXiv's deposit API is for proxy submitters it has approved, and asks
them to write to its administrators first; authors submit through the web form (v,
[submit_sword](https://info.arxiv.org/help/submit_sword.html),
[third_party_submission](https://info.arxiv.org/help/third_party_submission.html), read
2026-11-11). The author uploads the release's tarball at <https://arxiv.org/submit>, with the
title, authors and abstract of `metadata.md`, primary category math-ph and cross-list math.NA as
on aiXiv. arXiv may ask a first-time submitter in a category for an endorsement ⚠ (not checked
for this account). A submission is public and cannot be removed, so no tool here makes one. A
new version is a replacement of the same arXiv identifier, uploaded the same way.

That `00README.json` accepts `xelatex` is from arXiv's [00README](https://info.arxiv.org/help/00README.html)
page (v, read 2026-11-11); its TeX page names only pdfLaTeX among the engines it detects by
itself, so the bundle states the engine. arXiv's own compile of this bundle has not been run ⚠.

The December inventory uses ww3-gpu `caefbd3` and the chaceon pin `89a11e46`.
The [December progress record](../../docs/NOAA_PROGRESS_RECORD_202612.md)
documents earlier regression selections. The [forecast study](../../docs/log/2026-12-17-forecast-runtime-study.md)
identifies the separate benchmark revisions and the native grid comparisons.

### OpenCode scope

The local inventory counts only the dedicated project. To check the separate
mixed-project observation, run the query below on a local OpenCode database
with the December 2026 schema. It returns aggregate counts only. The interval
ends at the next user message in the same session. A model can appear more
than once in a session. The database is private and changes over time ⚠.

```sql
WITH prompts AS (
  SELECT session_id, seq,
         lead(seq) OVER (PARTITION BY session_id ORDER BY seq) AS next_seq,
         lower(json_extract(data, '$.text')) AS prompt
  FROM session_message WHERE type = 'user'
)
SELECT json_extract(m.data, '$.model.id') AS model,
       count(DISTINCT p.session_id) AS sessions,
       count(DISTINCT p.session_id || ':' || p.seq) AS prompts
FROM prompts p JOIN session_message m ON p.session_id = m.session_id
WHERE p.prompt LIKE '%ww3-gpu%' AND m.type = 'assistant'
  AND m.seq > p.seq AND (p.next_seq IS NULL OR m.seq < p.next_seq)
GROUP BY model;
```
