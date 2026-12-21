"""One source of timings for both reports and the website."""
from __future__ import annotations

import csv
from filecmp import cmp
from decimal import Decimal
from pathlib import Path
from statistics import median

import matplotlib.pyplot as plt
from matplotlib.figure import Figure

HERE = Path(__file__).resolve().parent
BOOKS = HERE.parent
CPU = "Kokkos OpenMP · 32"
HYBRID = "Kokkos Hybrid · 32 + RTX 4090"
DEVICE = "100% GPU · RTX 4090"
MOS = "MetOcean 7.14 OpenMP · 32"
NOAA = "NOAA OpenMP · 32"
ORDER = (CPU, HYBRID, DEVICE, MOS, NOAA)
LABELS = {"Kokkos OpenMP resident": CPU, "Kokkos CUDA resident": HYBRID,
          "NOAA Fortran": NOAA, "hybrid": HYBRID, "metocean": MOS}


def records(path: Path) -> list[dict[str, str]]:
    with path.open() as stream:
        return list(csv.DictReader((s for s in stream if not s.startswith("#")), delimiter="\t"))


def samples(hours: int) -> dict[str, list[float]]:
    if hours == 720:
        rows = records(BOOKS / "hindcast/results.tsv")
        data: dict[str, list[float]] = {label: [] for label in (HYBRID, DEVICE, MOS)}
        for key in ("hybrid", "metocean"):
            batch = [r for r in rows if r["runtime"] == key and r["repeat"] == "1"]
            if [int(r["member"]) for r in batch] != list(range(1, len(batch)+1)):
                raise ValueError("Incomplete or duplicated member sequence")
            if len({r["wind_sha256"] for r in batch}) != len(batch):
                raise ValueError("Repeated wind forcing")
            data[LABELS[key]] = [float(r["wall_s"]) for r in batch]
        return data
    folder = {24: "local-24h-32vcpu", 168: "local-seven-day"}[hours]
    data = {label: [] for label in ORDER}
    for r in records(BOOKS / "executed" / folder / "summary.tsv"):
        if r["build"] in LABELS:
            data[LABELS[r["build"]]] = list(map(float, r["runs s"].split()))
    for r in records(HERE / "metocean-openmp.tsv"):
        if int(r["hours"]) == hours:
            if r["identical"] != "True" or r["threads"] != "32":
                raise ValueError("MetOcean grid or worker check failed")
            data[MOS].append(float(r["wall_s"]))
    if hours == 168:
        for r in records(HERE / "week-cpu.tsv"):
            values = data[LABELS[r["runtime"]]]
            if (r["identical"] != "True" or r["threads"] != "32"
                    or int(r["repeat"]) != len(values)+1):
                raise ValueError("Invalid CPU run")
            values.append(float(r["wall_s"]))
    return data


def expected(hours: int) -> int:
    return {24: 3, 168: 10, 720: 100}[hours]


def result(values: list[float], hours: int) -> str:
    if len(values) != expected(hours):
        return f"{len(values)}/{expected(hours)} complete" if values else "Unmeasured"
    return f"{median(values):.3f} s"


def show(hours: int) -> None:
    print("Runtime                         Samples     Median wall time")
    for name, values in samples(hours).items():
        print(f"{name:32} {len(values):5}     {result(values, hours)}")
    if hours == 168:
        for runtime in ("Kokkos OpenMP resident", "NOAA Fortran"):
            rows = [r for r in records(HERE / "week-cpu.tsv") if r["runtime"] == runtime]
            if rows:
                pauses = median(float(r["cooling_s"]) for r in rows)
                print(f"{LABELS[runtime]} includes cooling (median pause total {pauses:.3f} s).")
    if hours == 720:
        for name, values in samples(hours).items():
            if values:
                print(f"{name}: {sum(values):,.2f} s summed across {len(values)} completed windows.")


def chart(hours: int, pt: bool = False) -> Figure:
    data = samples(hours)
    fig, ax = plt.subplots(figsize=(10.4, 1.25 + 0.73*len(data)), layout="constrained")
    cap = max((max(v) for v in data.values() if v), default=1)
    for i, (name, values) in enumerate(data.items()):
        color = "#00695f" if name == HYBRID else "#285481"
        if len(values) == expected(hours):
            ax.barh(i, median(values), height=.48, color=color, alpha=.88)
            ax.vlines(values, i-.28, i+.28, color="#526677", lw=.7, alpha=.65)
            ax.vlines(median(values), i-.32, i+.32, color="#101820", lw=2.7)
        text = result(values, hours)
        if name == DEVICE and not values:
            period = hours if hours in (24, 168) else 168
            seconds = str(gfs_seconds(period))
            status = (f"GFS · outra grade · {period} h · {seconds.replace('.', ',')} s" if pt
                      else f"GFS · different grid · {period} h · {seconds} s")
            ax.text(cap * .03, i, status, va="center", color="#854600",
                    bbox=dict(boxstyle="round,pad=.4", fc="#fff2d9", ec="none"))
        if pt:
            text = text.replace("Unmeasured", "Sem medição").replace("complete", "concluídos").replace(".", ",")
        ax.text(cap*1.04, i, text, va="center", weight="bold", color="#163349")
    if hours == 720:
        ax.set_xlabel("MetOcean inclui pausas térmicas" if pt else "MetOcean includes cooling pauses")
    labels = {DEVICE: DEVICE, HYBRID: HYBRID}
    ax.set_yticks(range(len(data)), [labels.get(name, name) for name in data])
    ax.invert_yaxis()
    ax.set_xlim(0, cap*1.4)
    ax.set_axisbelow(True)
    ax.grid(axis="x", color="#d9e3ea", lw=.7)
    ax.spines[:].set_visible(False)
    ax.tick_params(length=0, pad=8)
    title = {24: "24 h", 168: "7 d", 720: "30 d"}[hours]
    subtitle = "Mediana por previsão (s)" if pt else "Median seconds per forecast"
    if hours == 168:
        subtitle += "  •  NOAA e Kokkos CPU com pausas" if pt else "  •  NOAA and Kokkos CPU include cooling"
    if hours == 720:
        subtitle += "  •  100 janelas históricas" if pt else "  •  100 historical windows"
    ax.set_title(f"{title}   |   {subtitle}", loc="left", pad=12, weight="bold")
    return fig


def plot(hours: int) -> None:
    fig = chart(hours)
    plt.show()
    plt.close(fig)


def full_case() -> Decimal:
    rows = records(BOOKS.parent / "site/data/full-model-timing.tsv")
    row, = [r for r in rows if r["build"].startswith("100% GPU")]
    times = [Decimal(row[f"run_{i}_s"]) for i in (1, 2, 3)]
    elapsed = median(times)
    if elapsed != Decimal(row["median_s"]) or min(times) <= 0:
        raise ValueError("Invalid standalone full-case median")
    return elapsed


def gfs_seconds(hours: int) -> Decimal:
    row, = [r for r in records(HERE / "gfs-timing.tsv")
            if r["build"] == "100% GPU" and int(r["hours"]) == hours]
    values = [Decimal(row[f"run_{n}_s"]) for n in (1, 2, 3)]
    elapsed = median(values)
    if elapsed != Decimal(row["median_s"]) or min(values) <= 0:
        raise ValueError("Invalid GFS timing samples")
    return elapsed


def costs() -> None:
    print("One RTX 4090 · four seven-day forecasts per day · 124 launches in 31 days")
    print(f"100% GPU · GFS · {gfs_seconds(168)} s median per forecast")
    print("Monthly price withheld. Full output parity with MetOcean 7.14 has not passed.")


def output_parity(week: bool = False) -> Figure:
    """Keep native files, field bits and independent exports separate."""
    rows = records(HERE / ("gfs-week-parity.tsv" if week else "gfs-parity.tsv"))
    names = ["MetOcean 7.14 OpenMP", "NOAA OpenMP", "Kokkos OpenMP", "Kokkos Hybrid", "100% GPU"]
    if week:
        names = names[1:]
    columns = [("wind.ww3", "Wind"), ("HS", "HS mismatches"),
               ("out_grd.ww3", "Raw grid"), ("ww3.field.nc", "NetCDF"),
               ("export/out_grd.ww3", "Raw grid"), ("export/ww3.field.nc", "NetCDF")]
    fig, ax = plt.subplots(figsize=(12, 5.25), layout="constrained")
    ax.axis("off")
    fig.patch.set_facecolor("#05090E")
    ax.set_xlim(0, 14)
    ax.set_ylim(-.55, 8)
    ax.text(.2, -.28, "MetOcean 7b9081da (7.14.mos-92e2cf6 base)  ·  NOAA 03adda91  ·  WW3 cd057c92  ·  GPU 2dab5702", color="#b4c4d1", fontsize=9)
    duration = "7 day" if week else "12 h"
    ax.text(.2, 7.35, f"GFS wind   /   {duration} output bit parity", color="white", weight="bold", fontsize=17)
    frames = 169 if week else 13
    ax.text(.2, 6.77, f"MetOcean 7.14 OpenMP reference   ·   15 Jan 2025, 00 UTC   ·   {frames} hourly grids   ·   {frames * 9204:,} wave heights", color="#b4c4d1")
    ax.text(7.6, 6.05, "Native files", color="#c8d9ea", weight="bold")
    ax.text(10.65, 6.05, "MetOcean export", color="#c8d9ea", weight="bold")
    for x in (7.25, 10.4):
        ax.plot([x, x], [1.7, 6.25], color="#324552", lw=1)
    def checked(name: str, key: str) -> dict[str, str]:
        r, = [r for r in rows if r["runtime"] == name and r["check"] == key]
        if not r["sha256"] or not r["reference_sha256"] or r["verdict"] != (
                "identical" if r["sha256"] == r["reference_sha256"] else "different"):
            raise ValueError(f"Inconsistent verdict for {name} {key}")
        return r
    for i, name in enumerate(names):
        y = 4.7 - (.88 if week else .68) * i
        ax.text(.2, y, name, color="white")
        for (key, label), x in zip(columns, (3.55, 5.05, 7.55, 9, 10.75, 12.25), strict=True):
            if not i:
                ax.text(x, 5.4, label, color="white", weight="bold")
            r = checked(name, key)
            ok = r["verdict"] == "identical"
            text = f"{int(r['different_values']):,}" if key == "HS" else ("Match" if ok else "Differ")
            ax.text(x, y, text, color="#44D4B0" if ok else "#FFB547", weight="bold")
    if week:
        ax.text(.2, 1.1, f"100% GPU   ·   RTX 4090   ·   {gfs_seconds(168)} s median   ·   Monthly price withheld until parity passes",
                color="#FFB547", weight="bold")
        ax.text(.2, .38, "HS counts compare unrounded significant wave heights. The export preserves every wave-height bit.", color="#b4c4d1")
        return fig
    keys = ("wind.ww3", "out_grd.ww3", "ww3.field.nc")
    for i, name in enumerate(names[2:4]):
        ok = all(checked(name, "control/" + k)["verdict"] == "identical" for k in keys)
        ax.text(.2 + i*6.4, 1.1, f"{name} vs own Fortran control   •   " + ("Match" if ok else "Differ"),
                color="#44D4B0" if ok else "#FFB547", weight="bold")
    ax.text(.2, .38, "The first row is an independent repeat. The export changes the file layout and preserves every wave-height bit.", color="#b4c4d1")
    return fig


if __name__ == "__main__":
    parity = output_parity()
    parity.savefig(BOOKS.parent / "docs/media/full-output-parity.png", dpi=160)
    plt.close(parity)
    weekly = output_parity(week=True)
    weekly.savefig(BOOKS.parent / "docs/media/gfs-week-parity.png", dpi=160)
    plt.close(weekly)
    costs()
    for hours in (24, 168, 720):
        show(hours)
        for pt in (False, True):
            figure = chart(hours, pt)
            name = f"forecast-{hours}h" + ("-pt" if pt else "") + ".png"
            figure.savefig(BOOKS.parent / "docs/media" / name, dpi=175)
            plt.close(figure)


def ratios() -> None:
    data = samples(24)
    print("24 h • elapsed time divided by the hybrid median")
    for name in (CPU, MOS, NOAA):
        print(f"{name}: {median(data[name])/median(data[HYBRID]):.2f}×")
    print("MetOcean uses different arithmetic. Its grid differs from NOAA and Kokkos.")
    print("No inter-horizon ratio. The seven-day CPU timing protocol differs.")


def verify_hindcast() -> None:
    import hashlib
    import numpy as np

    root = BOOKS / "hindcast"
    digest = hashlib.sha256((root / "atlantic.npz").read_bytes()).hexdigest()
    if digest != "3ae33a18a7842d0e69d0b52becdbf57e95d61726815b7d2d652b0879c5f8d8a7":
        raise ValueError("Unexpected archive")
    with np.load(root / "atlantic.npz", allow_pickle=False) as archive:
        winds = archive["winds"]
        if winds.shape != (100, 2, 121, 8, 8) or not np.isfinite(winds).all():
            raise ValueError("Invalid archive")
        if len({hashlib.sha256(w.tobytes()).digest() for w in winds}) != 100:
            raise ValueError("Duplicate window")
    print("100 distinct windows • 121 wind records each • SHA-256", digest)
    rows = records(root / "results.tsv")
    fields: dict[str, str] = {}
    for row in rows:
        if fields.setdefault(row["member"], row["wind_sha256"]) != row["wind_sha256"]:
            raise ValueError("Different forcing for the same window")
    print(f"{len(rows)} successful solver runs with valid output. No standalone GPU grid.")
    audit = records(root / "comparison.tsv")
    if len(audit) != 100 or any(r["wind_equal"] != "True" for r in audit):
        raise ValueError("Missing or mismatched forcing")
    different = [r["member"] for r in audit if r["equal_valid_bits"] != "True"]
    print("Native grid byte matches:", sum(r["native_equal"] == "True" for r in audit), "/ 100")
    print("All nine NetCDF fields agree on valid bits:", 100 - len(different), "/ 100")
    print("Members with differences:", ", ".join(different))
    print("Largest absolute Hs difference (mm):", round(max(float(r["max_abs_hs"]) for r in audit)*1000, 6))


def verify_kokkos_fortran(root: Path | None) -> None:
    """Compare saved outputs for each same-executable Fortran and Kokkos pair."""
    if root is None:
        print("Set WW3_PARITY_RUNS to a saved run directory to compare its output files.")
        return
    if not root.is_dir():
        raise FileNotFoundError(root)
    cases = sorted({p.parent for p in root.rglob("kokkos") if p.is_dir()}
                   | {p.parent for p in root.rglob("fortran") if p.is_dir()})
    if not cases:
        print("No saved fortran/ or kokkos/ run directories found.")
        return
    counts = dict.fromkeys(("identical", "different", "unavailable"), 0)
    for case in cases:
        repeats = sorted(p for p in case.glob("kokkos*")
                         if p.is_dir() and (p.name == "kokkos" or
                             p.name.removeprefix("kokkos-").isdigit()))
        for candidate in repeats or [case / "kokkos"]:
            for name in ("out_grd.ww3", "ww3.field.nc"):
                reference = case / "fortran" / name
                output = candidate / name
                if any(not path.is_file() or not path.stat().st_size
                       for path in (reference, output)):
                    verdict = "unavailable"
                else:
                    verdict = "identical" if cmp(reference, output, shallow=False) else "different"
                counts[verdict] += 1
                print(f"{reference.relative_to(root)} vs {output.relative_to(root)}: {verdict}")
    print(", ".join(f"{verdict}: {count}" for verdict, count in counts.items()))
    if counts["different"]:
        raise AssertionError("Saved outputs differ byte for byte.")
