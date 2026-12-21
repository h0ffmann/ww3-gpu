"""One source of timings for both reports and the website."""
from __future__ import annotations

import csv
from filecmp import cmp
from decimal import Decimal, ROUND_CEILING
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
            seconds = str(full_case())
            status = (f"Outro caso (12 h) · {seconds.replace('.', ',')} s" if pt
                      else f"Separate 12 h case · {seconds} s")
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


def gpu_costs() -> None:
    elapsed = full_case()
    print(f"12 h full case · 100% GPU · one RTX 4090 · {elapsed} s median · GPU rental only")
    print("Archived rates, excluding startup, export, CPU, storage and network")
    with (BOOKS / "executed/local-seven-day/gpu-rental-projection-brl.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["reservation"] != "per launch":
                continue
            tick = Decimal(row["billing increment (s)"])
            billed = (elapsed / tick).to_integral_value(rounding=ROUND_CEILING) * tick
            rates = [Decimal(row[f"USD/hour {bound}"]) for bound in ("low", "high")]
            costs = [billed * rate / 3600 for rate in rates]
            amounts = [f"US$ {x:.6f} (R$ {x * Decimal('5.7691'):.6f})" for x in costs]
            print(f"{row['provider']} · {billed:g} s billed · " + " to ".join(dict.fromkeys(amounts)))


def costs() -> None:
    gpu_costs()
    print("December 2026 scenario • RTX 4090 + 32 vCPUs • BRL • 31 days")
    print("100% GPU reserved 24/7: same rental budget as hybrid on the same host.")
    print("Provider                     Per day              Per month")
    path = BOOKS / "executed/local-seven-day/gpu-rental-projection-brl.csv"
    with path.open() as stream:
        for r in csv.DictReader(stream):
            if r["reservation"] != "24/7":
                continue
            amounts = []
            for period in ("day", "month"):
                pair = [f"R$ {float(r[f'combined BRL/{period} {bound}']):,.2f}".translate(
                    str.maketrans(",.", ".,")) for bound in ("low", "high")]
                amounts.append(pair[0] if pair[0] == pair[1] else "–".join(pair))
            print(f"{r['provider']:22} {amounts[0]:23} {amounts[1]}")
    print("Illustrative CPU charge R$ 0,10/vCPU-hour. Storage and network excluded.")



def output_parity() -> Figure:
    """Summarize complete-file comparisons. Never pool diagnostics with timed runs."""
    rows = records(HERE / "full-parity.tsv")
    names = list(dict.fromkeys(r["runtime"] for r in rows))
    required = {"100% GPU", "Kokkos OpenMP", "NOAA Fortran", "MetOcean MPI replay", "Kokkos Hybrid"}
    if not required.issubset(names):
        raise ValueError(f"Missing runtime checks: {required.difference(names)}")
    fig, ax = plt.subplots(figsize=(11, 5.3), layout="constrained")
    ax.axis("off")
    fig.patch.set_facecolor("#05090E")
    ax.set_xlim(0, 12)
    ax.set_ylim(-1.2, len(names) + 1.7)
    ax.text(.2, len(names) + .96, "12 h full case  |  Output bit parity", color="white",
            weight="bold", fontsize=16)
    ax.text(.2, len(names) + .25, "Reference: archived OpenMP Fortran   ·   Whole files and packed wave heights checked separately",
            color="#b4c4d1")
    colors = {"identical": "#44D4B0", "different": "#FFB547", "unavailable": "#b4c4d1"}
    for j, file in enumerate(("out_grd.ww3", "ww3.field.nc", "hs")):
        x = 3.8 + 2.76 * j
        ax.text(x, len(names) - .55, "Wave height bits" if file == "hs" else file, color="white", weight="bold")
        for i, name in enumerate(names):
            y = len(names) - 1.35 - i * .89
            if j == 0:
                ax.text(.2, y, name, color="white")
            group = [r for r in rows if r["runtime"] == name and r["file"] == file]
            if not group or len({r["verdict"] for r in group}) != 1:
                raise ValueError(f"Inspect the individual verdicts for {name} {file}")
            verdict = group[0]["verdict"]
            if name == DEVICE.split(" · ")[0] and (len(group) != 3 or verdict != "identical"):
                raise ValueError("Missing or differing CUDA output")
            if verdict != "unavailable" and any(
                not r["sha256"] or not r["fortran_sha256"] or
                (r["sha256"] == r["fortran_sha256"]) != (verdict == "identical")
                for r in group
            ):
                raise ValueError("Inconsistent output hashes")
            suffix = f" ({len(group)} runs)" if len(group) > 1 else ""
            ax.text(x, y, verdict.capitalize() + suffix, color=colors[verdict], weight="bold")
    ax.text(.2, -.76, "Replay and diagnostic checks are separate from the timing series. A field match does not imply a file match.",
            fontsize=9, color="#b4c4d1")
    return fig


if __name__ == "__main__":
    parity = output_parity()
    parity.savefig(BOOKS.parent / "docs/media/full-output-parity.png", dpi=160)
    plt.close(parity)
    gpu_costs()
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
