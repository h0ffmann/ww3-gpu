# Direct, agent-assisted Fortran-to-Kokkos porting

Working manuscript for author review. The repository history is frozen at
`f0f9fddfbafaa3fc11d378ef187d0ebee7eb2e04`; existing benchmark results are
reported with their original pins. The manuscript is separate from the
existing public aiXiv record.

- [`paper.pdf`](paper.pdf) is the manuscript and [`paper.md`](paper.md) is its editable source.
  `paper.tex` is the generated XeLaTeX input.
- `figures/*.pdf` are vector originals. The matching PNGs are 300 dpi
  exports. `coverage` reports staged routine and line coverage.
  `backend-evidence` shows the five documented cross-backend examples.
  `benchmark` shows the raw repeats and medians for the focal two builds.
- `brazil-kabum-price-snapshot.tsv` records dated KaBuM price observations, their
  dates and sources used in the component-price calculation.
- [`agent-traces.tsv`](agent-traces.tsv) indexes commit co-author lines and selected
  attributed work logs. The date is the author date for a commit and the stated
  date for a log. Appendix A gives the attribution counting rule.
- `commit-landmarks.tsv` provides full hashes for the selected evidence.
  `benchmark-runs.tsv` preserves the raw timing table copied from the repo.
- The three architecture/workflow illustrations are copied unchanged from
  `docs/archify/kokkos-interop-one-binary.pdf`,
  `docs/archify/ww3-gpu-parity-workflow.pdf` and
  `docs/archify/ww3-gpu-step-sequence.pdf` at the repository snapshot.
- The coverage chart uses the three inventory rows in
  `git show f0f9fdd:kokkos/PORT_STATUS.md`. The backend card uses the
  `gpu` rows in `kokkos/ports.tsv` and the linked W3SRCE report for the
  separately documented OpenMP execution.

Build the three custom vector figures with TeX Live 2023 and the manuscript
with Pandoc and XeLaTeX:

```sh
(cd figures && pdflatex benchmark.tex && pdflatex coverage.tex && pdflatex backend-evidence.tex)
pandoc paper.md -s --number-sections -t latex -o paper.tex
xelatex -interaction=nonstopmode -halt-on-error paper.tex
xelatex -interaction=nonstopmode -halt-on-error paper.tex
```
