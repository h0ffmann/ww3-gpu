@../AGENTS.md

## Oh My Pi

Start at the repository root so omp can find the extensions, commands and MCP configuration.
This file replaces the root client files. The import above loads the shared rules.

- Use the `task` tool for `revisor-proposta` and `security-reviewer`.
  Give each subagent the relevant section of `AGENT_REFERENCE.md`.
  Subagents receive `.omp/RULES.md` and omit files named `AGENTS.md`.
- Edit agents in `.claude/agents/`. Run `python3 scripts/omp_sync.py --write`, then `--check`.
- The proposal hooks require a review record. In a fresh container, run `scripts/agent_env.sh` yourself.
- omp loads `.agents/skills` and `.claude/commands`. Use the equivalent omp tool for each Claude tool.
  Claude plugins, ponytail mode, Context7 and ai-memory are unavailable. Consensus uses `.mcp.json`.
  Treat local memory as a hint. Check the records in [MEMORY.md](../MEMORY.md).
- Check the commit message and trailers yourself. The omp commit command does not enforce the project rules.

See [client behaviour](../CONTRIBUTING.md#working-with-oh-my-pi).
