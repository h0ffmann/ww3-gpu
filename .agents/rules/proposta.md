---
trigger: glob
globs: "pubs/proposal/**"
---

# Proposta de Projeto de Graduação (pubs/proposal)

Antigravity lacks the Claude Code reviewer and hooks. Follow this procedure.
If it conflicts with `CONTRIBUTING.md`, follow `CONTRIBUTING.md`.

1. Edit the reference text in `pubs/proposal/pt/` and the mirror in `en/` by hand.
   Update `pubs/proposal/.translation-cache.json` so `just translate` preserves the Portuguese text.
2. Write for the DEL/UFRJ committee of electronics and computer engineers.
   Assume no oceanography background. Explain wave terms at first use. The committee knows MPI and GPU.
3. Cite each verifiable claim from `refs.bib`. Use `find-sources` to check the source.
   Never rely on memory or a search snippet alone.
4. Use `humanizar` for Portuguese and `humanizer` for English.
5. Run `python3 scripts/proposal_lint.py`. Correct all errors.
6. Review the text separately in read-only mode. Follow the role and format in `.claude/agents/revisor-proposta.md`.
   Save the parecer. Resolve blockers and repeat the review.
7. Run `python3 scripts/proposal_review_gate.py --record <parecer.md>`.
   CI requires this record (`.github/workflows/proposal-review.yml`).
