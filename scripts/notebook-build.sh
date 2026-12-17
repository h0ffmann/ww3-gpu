#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

uv lock --check --project notebooks --python 3.12
uv build notebooks --out-dir build/notebooks/dist
uv sync --locked --project notebooks --python 3.12
uv run --locked --project notebooks --python 3.12 python -m mypy --strict notebooks/src
