"""Read saved global trial directories without launching a solver."""
import csv
import hashlib
import json
import re
import sys
from pathlib import Path


def audit(root):
    records = []
    reference = (root / "gpu-1/out_grd.ww3").read_bytes()
    with open("notebooks/profiling/global-heavy.tsv") as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            gpu = row["runtime"] == "Kokkos Hybrid"
            trial = ("gpu-" if gpu else "mos32-") + row["trial"]
            folder = root / trial
            for name, field in [("wind.ww3", "wind"), ("ww3_shel.nml", "namelist"),
                                ("out_grd.ww3", "grid"), ("mod_def.ww3", "definition")]:
                with (folder / name).open("rb") as f:
                    digest = hashlib.file_digest(f, "sha256").hexdigest()
                if field != "definition" and digest != row[field + "_sha256"]:
                    raise ValueError((trial, name))
            if (folder / "out_grd.ww3").read_bytes() != reference:
                raise ValueError(trial)
            if gpu:
                wall = float((folder / "finish").read_text()) - float((folder / "start").read_text())
                pause = 0
            else:
                data = json.loads((folder / "partition-times.json").read_text())
                wall, pause = data["wall_total_s"], data["cooling_total_s"]
            log = (folder / ("solver.log" if gpu else "ww3_shel.log")).read_text()
            init = re.search(r"Initialization time\s*:\s*([0-9.]+)", log)[1]
            if (round(wall, 3), round(pause, 3)) != (float(row["wall_s"]), float(row["cooling_s"])):
                raise ValueError((trial, wall, pause))
            records.append([trial, init, len(reference), digest, row["grid_sha256"]])
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["trial", "init_s", "output_bytes", "mod_def_sha256", "output_sha256"])
    writer.writerows(records)


if __name__ == "__main__":
    audit(Path(sys.argv[1]))
