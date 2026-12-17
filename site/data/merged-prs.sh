#!/usr/bin/env bash
# Rebuild the one-day sample from the repository root:
# bash site/data/merged-prs.sh > site/data/merged-prs-2026-12-16.tsv
# Keep author type so the site can exclude GitHub Bot authors. A User account cannot prove human authorship.
set -euo pipefail
if [[ ${1:-} == --stdin ]]; then
  cat
else
  gh api --paginate 'repos/h0ffmann/ww3-gpu/pulls?state=closed&per_page=100'
fi | jq -sr 'add | map(select(.merged_at >= "2026-12-16T00:00:00Z"
  and .merged_at < "2026-12-17T00:00:00Z"))
  | unique_by(.number)[] | [.number,.merged_at,.user.type] | @tsv'
