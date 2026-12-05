#!/usr/bin/env python3
"""Summarize MPI command templates and guards in WW3 matrix.base (no WW3 run)."""
import argparse
import csv
import io
import re
import shlex
import sys
import tempfile
from pathlib import Path

COMMAND = re.compile(r'''echo\s+["']\$rtst\s+(.+?)["']\s*>>\s*matrix\.body''')
TEST = re.compile(r"\b(ww3_[a-zA-Z0-9_.]+|mww3_test_[0-9]+)\s*$")
COND = re.compile(r'''\[\s*["']\$(\w+)["']\s*(=|!=)\s*['"]([^'"]+)['"]\s*\]''')


def guards_before(text, line_no):
    guards = []
    for line in text.splitlines()[:line_no - 1]:
        stripped = line.strip()
        if stripped == "fi" or stripped.startswith("fi;"):
            if guards:
                guards.pop()
        elif stripped == "else":
            if guards:
                guards[-1] = "UNRESOLVED(else branch)"
        elif stripped.startswith("if "):
            expr = stripped[3:].removesuffix("; then").removesuffix(";then").removesuffix("; then")
            terms = COND.findall(expr)
            residue = COND.sub("", expr).replace("&&", "").strip()
            guards.append(" && ".join(f"{v}{op}{value}" for v, op, value in terms)
                          if terms and not residue else "UNRESOLVED(" + expr + ")")
    return guards


def switch_inventory(root, test, switch, input_name="input"):
    case = root / "WW3" / "regtests" / test
    candidates = list((case / input_name).rglob("switch_" + switch))
    if not candidates and input_name != "input":
        candidates = list((case / "input").rglob("switch_" + switch))
    if len(candidates) != 1:
        return "", "switch file missing or ambiguous"
    tokens = candidates[0].read_text(errors="replace").split()
    return ";".join(sorted(set(tokens))), ""


def part_metadata(root):
    parts = {}
    for path in (root / "kokkos/src/fortran_iface/parts.d").glob("*.txt"):
        text = path.read_text()
        opt = "opt-in" in " ".join(line for line in text.splitlines() if line.startswith("#"))
        for part in re.findall(r"^PART\s+(\w+)", text, re.M):
            parts[part] = "opt-in" if opt else "preset/all"
    return parts


def parse(text, root=None):
    root = Path(root or ".")
    metadata = part_metadata(root)
    rows = []
    for line_no, line in enumerate(text.splitlines(), 1):
        match = COMMAND.search(line)
        if not match:
            continue
        command = match.group(1)
        test_match = TEST.search(command)
        if not test_match:
            continue
        test = test_match.group(1)
        args = shlex.split(command)
        switches, ranks, input_name = [], [], "input"
        for i, arg in enumerate(args[:-1]):
            if arg == "-s":
                switches.append(args[i + 1])
            elif arg == "-i":
                input_name = args[i + 1]
            elif arg in ("-p", "-n", "-t"):
                ranks.append(f"{arg} {args[i + 1]}")
        guards = guards_before(text, line_no)
        switch_words, missing = [], []
        for switch in switches:
            words, error = switch_inventory(root, test, switch, input_name)
            if words:
                switch_words.extend(words.split(";"))
            if error:
                missing.append(f"{switch}: {error}")
        words = sorted(set(switch_words))
        mpi = bool(ranks) and ("DIST" in words or any("MPI" in s for s in switches))
        guard_text = " AND ".join(guards) if guards else "unguarded"
        unknown = any(g.startswith("UNRESOLVED") for g in guards)
        state = "not-mpi" if not mpi else ("unknown-guard" if unknown else "conditional")
        part_hits = []
        for word, parts in {
            "ST4": ["SDS4", "SIN4", "SPR4", "ST4_TABLES"],
            "PR3": ["XYP3", "KTP3"],
            "NL1": ["SRCE"],
            "PDLIB": ["PDLIB"], "ULEV": ["ULEV"], "IC4": ["IC4"],
            "FLX": ["FLX1", "FLX2", "FLX3", "FLX4", "FLX5", "FLX_TABLES"],
        }.items():
            if word in words:
                part_hits.extend(parts)
        if "MPI" in words or "DIST" in words:
            part_hits.extend(["OUTG", "IOPE", "UPDV"])
        candidates = sorted(set(part_hits))
        optins = sorted(f"WW_KOKKOS_{p}" for p in candidates if metadata.get(p) == "opt-in")
        flags = optins + (["WW3GPU_LAB_SWITCH"] if "ST4" in words else [])
        if "OMPH" in words or "OMPG" in words:
            flags.append("WW3GPU_OMP_NESTED")
        exclusion = "; ".join(missing) if missing else ("not MPI rank command" if not mpi else "")
        rows.append({"line": str(line_no), "test": test, "switches": ";".join(switches),
                     "switch_words": ";".join(words), "ranks": ";".join(ranks),
                     "guards": guard_text, "matrix_status": state,
                     "candidate_parts": ";".join(candidates) or "none from recognized switch words",
                     "opt_in_flags": ";".join(flags), "exclusion_or_unresolved": exclusion})
    return rows


FIELDS = ("line", "test", "switches", "switch_words", "ranks", "guards", "matrix_status", "candidate_parts", "opt_in_flags", "exclusion_or_unresolved")


def render(rows):
    out = io.StringIO(newline="")
    writer = csv.DictWriter(out, fieldnames=FIELDS, delimiter="\t", lineterminator="\n")
    writer.writeheader(); writer.writerows(rows)
    return out.getvalue()


def repo_root(path):
    for parent in Path(path).resolve().parents:
        if (parent / "kokkos").is_dir() and (parent / "WW3").is_dir():
            return parent
    raise ValueError(f"could not locate repository root from {path}")


def self_test():
    fixture = '''if [ "$dist" = 'y' ]
then
  if [ "$prop2D" = 'y' ]
  then
    echo "$rtst -s ST4 -s PR3 -p $mpi -n $np $ww3 ww3_case" >> matrix.body
  fi
fi
if [ "$feature" = 'y' ] && unsupported "$x"
then
  echo "$rtst -s MPI -p $mpi -n $np $ww3 ww3_case" >> matrix.body
fi
'''
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        switch = root / "WW3/regtests/ww3_case/input/switch_ST4"
        switch.parent.mkdir(parents=True)
        switch.write_text("DIST MPI ST4 NL1 PR3\n")
        (root / "WW3/regtests/ww3_case/input/switch_PR3").write_text("PR3 UQ\n")
        parts = root / "kokkos/src/fortran_iface/parts.d"
        parts.mkdir(parents=True)
        (parts / "st4.txt").write_text("# ST4 implementation; opt-in\nPART SDS4\n")
        (parts / "prop3.txt").write_text("# Propagation implementation; opt-in\nPART XYP3\nPART KTP3\n")
        rows = parse(fixture, root)
    assert len(rows) == 2
    assert rows[0]["guards"] == "dist=y AND prop2D=y" and rows[0]["matrix_status"] == "conditional"
    assert rows[1]["matrix_status"] == "unknown-guard" and "UNRESOLVED" in rows[1]["guards"]
    assert rows[0]["ranks"] == "-p $mpi;-n $np"
    assert rows[0]["switch_words"] == "DIST;MPI;NL1;PR3;ST4;UQ"
    assert rows[0]["candidate_parts"] == "IOPE;KTP3;OUTG;SDS4;SIN4;SPR4;SRCE;ST4_TABLES;UPDV;XYP3"
    assert rows[0]["opt_in_flags"] == "WW_KOKKOS_KTP3;WW_KOKKOS_SDS4;WW_KOKKOS_XYP3;WW3GPU_LAB_SWITCH"
    assert "MPI: switch file missing or ambiguous" in rows[1]["exclusion_or_unresolved"]
    print("mpi_case_coverage self-test: PASS (nested and unresolved guards)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--matrix", type=Path, default=Path("WW3/regtests/bin/matrix.base"))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test(); return 0
    rows = parse(args.matrix.read_text(), repo_root(args.matrix))
    if not rows:
        parser.error(f"no matrix command templates found in {args.matrix}")
    sys.stdout.write(render(rows))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
