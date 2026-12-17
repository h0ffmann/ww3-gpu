#!/usr/bin/env bash
# branch_name — refuse a branch name that cannot be traced back to the work that asked for it.
#   bash scripts/branch_name.sh <branch>   exit 0 if allowed, 1 with the reason if not
#   bash scripts/branch_name.sh --self-test
# Use a repository issue when available and a short Git hash at the end.
set -euo pipefail

usage='use goal/<slug>-<hash> or goal/<issue>-<slug>-<hash> with a short Git hash at the end'

check() {
  local b="$1"
  if grep -Eiq '^(claude|codex|openai)(/|-project)' <<<"$b"; then
    echo "provider-specific branch: $usage" >&2
    return 1
  fi
  [[ "$b" == goal/* ]] || return 0
  if ! grep -Eq '^goal/([1-9][0-9]*-)?[a-z][a-z0-9]*(-[a-z0-9]+)*-[a-f0-9]{7,12}$' <<<"$b" ||
    grep -Eq '^goal/([1-9][0-9]*-)?[[:alnum:]]{8}-[0-9]{4}-|(/|-)[a-f0-9]{7,40}-' <<<"$b"; then
    echo "invalid goal branch: $usage" >&2
    return 1
  fi
}

if [ "${1:-}" = "--self-test" ]; then
  fail=0
  for b in goal/143-h100-access-e0e95de goal/forecast-research-e0e95de \
    kimi/kimi-retrieval dependabot/github_actions/x wfip-0004-matrix main; do
    check "$b" 2>/dev/null || { echo "self-test: '$b' refused, should pass" >&2; fail=1; }
  done
  for b in claude/project-thread-abc claude/143-h100-access claude-project-xyz Claude/x \
    goal/17dec026-4932-generated-openmp goal/abcdef12-example-0123456 codex/session goal/h100-access goal/143 goal/ke1RYpdP-branch goal/143-H100 goal/143-a--b; do
    check "$b" 2>/dev/null && { echo "self-test: '$b' passed, should be refused" >&2; fail=1; }
  done
  [ "$fail" -eq 0 ] && echo "branch_name self-test: ok"
  exit "$fail"
fi

[ $# -eq 1 ] || { echo "usage: $0 <branch> | --self-test" >&2; exit 64; }
check "$1"
