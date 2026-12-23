@AGENTS.md

Start Claude Code at the repository root. If your client does not expand the import,
read [AGENTS.md](AGENTS.md) first.

- In cloud sessions, the SessionStart hook runs `scripts/agent_env.sh`.
- For proposal changes, the Write/Edit hook reminds you to run `revisor-proposta`.
  Use the Agent tool or `just proposal-review`. The reviewer reports problems. You fix them.
  Record the review before you stop. The Stop hook checks the record.
- Keep the attribution and session trailers that the harness adds. Keep the PR footer.
  Never put model names or session links in code, comments, PR titles or documents.
