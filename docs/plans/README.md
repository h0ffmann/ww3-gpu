# Plans

Use this directory to find the original scope of a change. A plan records intent.
Check Git history for implementation and [the ledger](../../kokkos/PORT_STATUS.md) for results.
Use [the current rules](../../AGENTS.md) for permissions and validation.

Search for the routine first. Read only the relevant section.

```bash
git grep -il W3SRCE -- docs/plans/
python3 scripts/route.py section docs/plans/2026-10-18-003-gpu-first-supervised-run-plan.md "Goal Capsule"
```

## Write a plan

1. Create one file per medium or large change. Use `YYYY-MM-DD-NNN-<slug>-plan.md`.
2. Name the routine or cost and the profile row that sets its priority (ADR-0002).
3. Describe the static parity check and the WW3 regtest for the validation phase.
4. Mark each claim `(v)` with the check or `⚠` if it needs verification.
   Give the command for each number.
5. Keep the plan read-only once work starts. Record results in [the log](../log/README.md).
