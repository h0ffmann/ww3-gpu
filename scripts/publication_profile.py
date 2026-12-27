"""Extract inclusive timings and inspect the two archived big-endian case layouts."""
import csv
import hashlib
import re
import struct
import sys
from pathlib import Path


def records(path):
    """Check both record markers before comparing payloads."""
    with path.open("rb") as stream:
        while marker := stream.read(4):
            size, = struct.unpack(">I", marker)
            payload = stream.read(size)
            if len(payload) != size or stream.read(4) != marker:
                raise ValueError(path)
            yield payload


def extract(root):
    groups = {}
    rows = []
    for prefix in ("gpu", "mos32"):
        for trial in range(1, 4):
            folder = root / f"{prefix}-{trial}"
            model = list(records(folder / "mod_def.ww3"))
            if groups.setdefault(prefix, model) != model:
                raise ValueError("model definition changed within group")
            if struct.unpack_from(">5i", model[0], 45) != (1440, 721, 562519, 36, 50):
                raise ValueError("dimensions")
            if struct.unpack(">4f", model[3]) != (0.25, 0.25, 0, -90):
                raise ValueError("geometry")
            with (folder / "ST4TABUHF2.bin").open("rb") as stream:
                table = hashlib.file_digest(stream, "sha256").hexdigest()
            if table != "376c35cd06d3f3f9838c3f7f87cecbb6157daf303f0a9f79801ac367e6f35fe9":
                raise ValueError("ST4 table")
            if prefix == "gpu":
                log = (folder / "solver.log").read_text()
                for stage in ("srce.batch", "xyp3", "ktp3", "outg"):
                    m = re.search(r"time " + re.escape(stage) + r"\.call: (\d+) calls, ([\d.]+) s", log)
                    rows.append([trial, stage, *m.groups()])
                for label in ("VA host-to-device copies", "VA device-to-host copies",
                              "W3OUTG bytes copied back D2H", "W3SRCE spectra computed"):
                    rows.append([trial, label, re.search(label + r": (\d+)", log)[1], "NA"])
    hybrid, cpu = groups.values()
    if hybrid[0][:35] + hybrid[0][45:] != cpu[0][:35] + cpu[0][45:] or hybrid[1:6] != cpu[1:6]:
        raise ValueError("grid fields differ")
    if hybrid[6][:-12] + hybrid[6][-8:] != cpu[6]:
        raise ValueError("time-step record differs beyond IC_NUMERICS")
    print("Header versions:", hybrid[0][35:45], cpu[0][35:45],
          "records:", len(hybrid), len(cpu), file=sys.stderr)
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["trial", "stage", "count", "seconds"])
    writer.writerows(rows)


if __name__ == "__main__":
    extract(Path(sys.argv[1]))
