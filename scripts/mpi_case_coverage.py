#!/usr/bin/env python3
"""List MPI regtest command templates and their Kokkos selection metadata."""
import argparse
import csv
import io
import re
import shlex
import sys
from pathlib import Path

LINE = re.compile(r'''echo\s+["']\$rtst\s+(.+?)["']\s*>>\s*matrix\.body''')


def parse(text):
    rows = []
    for line_no, line in enumerate(text.splitlines(), 1):
        match = LINE.search(line)
        if not match:
            continue
        try:
            args = shlex.split(match.group(1))
        except ValueError:
            continue
        switches, ranks, test = [], [], ""
        i = 0
        while i < len(args):
            if args[i] == "-s" and i + 1 < len(args):
                switches.append(args[i + 1]); i += 2
            elif args[i] in ("-p", "-n", "-t") and i + 1 < len(args):
                ranks.append(f"{args[i]} {args[i + 1]}"); i += 2
            else:
                if args[i] not in ("$ww3",):
                    test = args[i]
                i += 1
        if not test:
            continue
        words = sorted(set(" ".join(switches).replace("_", " ").split()))
        mpi = any("MPI" in s for s in switches) or "MPI" in words
        rows.append({"line": str(line_no), "test": test,
                     "switches": ";".join(switches), "switch_words": ";".join(words),
                     "ranks": ";".join(ranks), "candidate_parts": "resident (static map; conditional)",
                     "opt_in_flags": "WW3GPU_LAB_SWITCH; WW3GPU_OMP_NESTED (where applicable)",
                     "excluded_reason": "" if mpi else "not an MPI switch template"})
    return rows


FIELDS = ("line", "test", "switches", "switch_words", "ranks", "candidate_parts", "opt_in_flags", "excluded_reason")


def render(rows):
    out = io.StringIO(newline="")
    writer = csv.DictWriter(out, fieldnames=FIELDS, delimiter="\t", lineterminator="\n")
    writer.writeheader(); writer.writerows(rows)
    return out.getvalue()


def self_test():
    fixture = '''echo "$rtst -s PR1_MPI -s UQ -p $mpi -n $np $ww3 ww3_tp2.1" >> matrix.body
echo "$rtst -s PR1 -w work $ww3 ww3_tp1.1" >> matrix.body
'''
    rows = parse(fixture)
    assert len(rows) == 2 and rows[0]["test"] == "ww3_tp2.1"
    assert rows[0]["ranks"] == "-p $mpi;-n $np"
    assert not rows[0]["excluded_reason"] and rows[1]["excluded_reason"]
    print("mpi_case_coverage self-test: PASS (2 miniature matrix rows)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--matrix", type=Path, default=Path("WW3/regtests/bin/matrix.base"))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test(); return 0
    rows = parse(args.matrix.read_text())
    if not rows:
        parser.error(f"no matrix command templates found in {args.matrix}")
    sys.stdout.write(render(rows))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
