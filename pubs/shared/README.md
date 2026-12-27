# Building both publications

Use a full Git checkout with history through 7ec90c1, Python 3.11 or later, uv, Pandoc 3, XeLaTeX, Poppler and the TeX Gyre, Latin Modern and DejaVu fonts. The tested workstation had Pandoc 3.7.0.2. The just recipes use the pinned plotting dependency through uv. The first run may populate its package cache. The public archive is only accessed during an explicit metadata refresh.

- `just publications-evidence` checks trial IDs, digests and historical records. It regenerates tables, plots, chronology and the first-parent merge extension in `build/publications/`.
- `just publications` compiles both PDFs. Generated Markdown and TeX are under `build/publications/`. Edit the source chapters instead.
- `just publications-check` rebuilds both works and runs the paper fit and publication tests. Initialize vendor/archify at the pinned revision first.
- `uv run --with beautifulsoup4 python scripts/publication_traces.py` retrieves the versioned public files and checks the trace hash prefixes. Inspect the diff before updating a frozen corpus.
- `python3 scripts/publication_audit.py "$CASE" > build/raw.tsv` and `diff -u pubs/shared/raw.tsv build/raw.tsv` repeat the workstation audit when the original six trial directories are available.

The [publication map](publication-map.md) describes responsibility for each claim. The [bibliography](references.bib) draws on the proposal, the preprint and the methodological literature. Earlier editions retain their own references. Source records are frozen on 27 December 2026. The raw binary files are not distributed here.

## Additional audit

Run `python3 scripts/publication_profile.py "$CASE" > build/profile.tsv` and compare with [the extracted counters](profile.tsv). The reader targets the two archived formats only. It checks the leading and trailing record lengths, header dimensions, geometry, matching grid records, ST4 table and extra field in the seventh record. It leaves the later physics records unresolved. See the article for the pinned source lines.

The [edition inventory](editions.tsv) records the PDF returned at each version URL. Publication metadata can change without a change in the PDF. The [trace inventory](traces.tsv) records file hashes and labels. Some trace formats omit counts. Do not infer unique sessions from distinct file hashes.

Each build also writes a portable review archive under `build/publications/`. Extract the archive and follow BUILD.txt. The included XeLaTeX source includes the formatted bibliography and the figures needed for a standalone compilation. The Markdown and evidence extracts support review.

The DOI metadata for the cited articles was checked against Crossref or DataCite on 27 December 2026 (v). The Zenodo record is version 1.0.1. Its title describes another benchmark. The trial file at the Git tag and at the study cutoff has the same SHA-256 (v, `git show v1.0.1:notebooks/profiling/global-heavy.tsv | sha256sum` and the same command at `7ec90c1`).
