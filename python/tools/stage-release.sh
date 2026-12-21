#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail

fail() { echo "stage-release: $*" >&2; exit 1; }
[[ $# == 1 || $# == 2 ]] || fail "usage: $0 OUTPUT_DIRECTORY [vMAJOR.MINOR.PATCH]"
output=$1
tag=${2:-}
version=""
revision=HEAD
if [[ -n "$tag" ]]; then
  [[ $tag =~ ^v(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-rc[1-9][0-9]*)?$ ]] || fail "invalid release tag: $tag"
  revision="$(git rev-parse --verify "refs/tags/$tag^{commit}")" || fail "tag $tag does not exist"
  git merge-base --is-ancestor "$revision" refs/remotes/origin/main || fail "$tag is outside origin/main"
  if [[ ${GITHUB_EVENT_NAME:-} == create ]]; then
    [[ "$revision" == "$(git rev-parse "$GITHUB_SHA^{commit}")" ]] || fail "tag does not match the create event"
  fi
  version=${tag#v}
fi

mkdir -- "$output"
git archive "$revision" python scripts/ww3-gpu.sh switches/switch_lab_ompg \
  kokkos/src/fortran_iface/parts.d kokkos/src/fortran_iface/presets.txt |
  tar -x -C "$output"

if [[ -n "$version" ]]; then
  # Keep the version change in the staged source, including when retrying an immutable tag.
  python3 - "$output/python" "$version" <<'PY'
import re
import sys
from pathlib import Path

root = Path(sys.argv[1])
version = sys.argv[2]
pattern = re.compile(r'(?m)^(name = "ww3-gpu-python"\nversion = ")[^"\n]+(")$')
for name in ("Cargo.toml", "Cargo.lock"):
    path = root / name
    updated, count = pattern.subn(lambda m: f"{m[1]}{version}{m[2]}", path.read_text())
    if count != 1:
        raise SystemExit(f"{name}: expected exactly one ww3-gpu-python version")
    path.write_text(updated)

notes = root / "CHANGELOG.md"
notes.write_text(re.sub(r"(?m)^## (?:Unreleased|\d+\.\d+\.\d+(?:-rc[1-9][0-9]*)?)$", f"## {version}", notes.read_text(), count=1))
PY
fi
