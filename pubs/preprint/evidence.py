"""Recount the paper's frozen GitHub and aiXiv metadata without private logs."""

import csv
import subprocess
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
PIN = "caefbd3a2bbb3e2f15888cecf8d6f545b2a5022c"


def rows(filename: str) -> list[dict[str, str]]:
    with (HERE / filename).open(encoding="utf-8") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def main() -> None:
    history = subprocess.check_output(
        ["git", "rev-list", PIN], cwd=HERE, text=True
    ).splitlines()
    ancestors = set(history)
    prs = rows("merged-prs.tsv")
    assert len({r["number"] for r in prs}) == len(prs)
    for row in prs:
        assert int(row["reachable"]) == (row["merge_sha"] in ancestors)
    print("Merged", len(prs), Counter(r["method"] for r in prs))
    for subset in (prs, [r for r in prs if r["reachable"] == "1"]):
        counts = Counter(r["category"] for r in subset)
        print(len(subset), counts, "revert", counts["revert"])
    traces = rows("public-traces.tsv")
    assert len({r["sha256"] for r in traces}) == len(traces)
    for agent in sorted({r["agent"] for r in traces} | {"OpenCode"}):
        group = [r for r in traces if r["agent"] == agent]
        print(agent, len(group), sum(int(r["turns"]) for r in group))
    print((HERE.parents[1] / "site/data/port_score.tsv").read_text(encoding="utf-8"))


if __name__ == "__main__":
    main()
