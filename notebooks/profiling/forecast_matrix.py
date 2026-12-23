"""One source of timings for both reports and the website."""
from __future__ import annotations

import csv
import math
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
LABELS = {"hybrid": HYBRID, "metocean": MOS}


def records(path: Path) -> list[dict[str, str]]:
    with path.open() as stream:
        return list(csv.DictReader((s for s in stream if not s.startswith("#")), delimiter="\t"))


def samples(hours: int) -> dict[str, list[float]]:
    if hours == 720:
        rows = records(BOOKS / "hindcast/results.tsv")
        data: dict[str, list[float]] = {label: [] for label in (HYBRID, MOS)}
        for key in ("hybrid", "metocean"):
            batch = [r for r in rows if r["runtime"] == key and r["repeat"] == "1"]
            if [int(r["member"]) for r in batch] != list(range(1, len(batch)+1)):
                raise ValueError("Incomplete or duplicated member sequence")
            if len({r["wind_sha256"] for r in batch}) != len(batch):
                raise ValueError("Repeated wind forcing")
            data[LABELS[key]] = [float(r["wall_s"]) for r in batch]
        gpu_path = BOOKS / "hindcast/cuda-results.tsv"
        if gpu_path.exists():
            refs = {int(r["member"]): r for r in rows
                    if r["runtime"] == "metocean" and r["repeat"] == "1"}
            gpu = records(gpu_path)
            if len(gpu) != 100 or any(r["runtime"] != "cuda" or r["repeat"] != "1" for r in gpu):
                raise ValueError("Expected one standalone CUDA run per historical window")
            times = []
            for member, row in enumerate(gpu, 1):
                if int(row["member"]) != member or any(
                    row[key] != refs[member][key] for key in ("wind_sha256", "grid_sha256")
                ):
                    raise ValueError(f"Unpaired CUDA hindcast for member {member}")
                seconds = float(row["wall_s"])
                if not math.isfinite(seconds) or seconds <= 0:
                    raise ValueError(f"Invalid CUDA wall time for member {member}")
                times.append(seconds)
            data = {HYBRID: data[HYBRID], DEVICE: times, MOS: data[MOS]}
        return data
    if hours not in (24, 168):
        raise ValueError("Expected 24, 168 or 720 hours")
    table = "metocean714-24h.tsv" if hours == 24 else "metocean714.tsv"
    rows = [r for r in records(HERE / table) if int(r["hours"]) == hours]
    if len(rows) != 3 or len({(r["grid_sha256"], r["netcdf_sha256"]) for r in rows}) != 1:
        raise ValueError("Expected three matching GFS output pairs")
    data = {}
    for label in (CPU, DEVICE, HYBRID):
        row, = [r for r in rows if r["runtime"] == label.split(" · ")[0]]
        runs = [float(row[f"run_{n}_s"]) for n in (1, 2, 3)]
        if (not all(math.isfinite(t) and t > 0 for t in runs)
                or median(runs) != float(row["median_s"]) or row["HS_mismatches"] != "0"
                or not row["grid_sha256"] or not row["netcdf_sha256"]):
            raise ValueError(f"Invalid paired measurements for {label}")
        data[label] = runs
    return data


def expected(hours: int) -> int:
    return {24: 3, 168: 3, 720: 100}[hours]


def result(values: list[float], hours: int) -> str:
    if len(values) != expected(hours):
        return f"{len(values)}/{expected(hours)} complete"
    return f"{median(values):.3f} s"


def show(hours: int) -> None:
    print("Runtime                         Samples     Median wall time")
    for name, values in samples(hours).items():
        print(f"{name:32} {len(values):5}     {result(values, hours)}")
    if hours == 720:
        for name, values in samples(hours).items():
            if values:
                print(f"{name}: {sum(values):,.2f} s summed across {len(values)} completed windows.")


def chart(hours: int, pt: bool = False) -> Figure:
    data = samples(hours)
    fig, ax = plt.subplots(figsize=(10.4, 1.45 + .73*len(data)), layout="constrained")
    cap = max((max(v) for v in data.values() if v), default=1)
    for i, (name, values) in enumerate(data.items()):
        color = {HYBRID: "#00695f", DEVICE: "#d56a19"}.get(name, "#285481")
        if len(values) == expected(hours):
            ax.barh(i, median(values), height=.48, color=color, alpha=.88)
            ax.vlines(values, i-.28, i+.28, color="#526677", lw=.7, alpha=.65)
            ax.vlines(median(values), i-.32, i+.32, color="#101820", lw=2.7)
        text = result(values, hours)
        if pt:
            text = text.replace("complete", "concluídos").replace(".", ",")
        ax.text(cap*1.04, i, text, va="center", weight="bold", color="#163349")
    if hours == 720:
        cooling = "MetOcean inclui pausas térmicas" if pt else "MetOcean includes cooling pauses"
        ax.set_xlabel(f"{cooling}  •  CUDA b29c13d  /  WW3 cd057c92  /  MetOcean 7b9081da")
    ax.set_yticks(range(len(data)), list(data))
    ax.invert_yaxis()
    ax.set_xlim(0, cap*1.4)
    ax.set_axisbelow(True)
    ax.grid(axis="x", color="#d9e3ea", lw=.7)
    ax.spines[:].set_visible(False)
    ax.tick_params(length=0, pad=8)
    title = {24: "24 h", 168: "7 d", 720: "30 d"}[hours]
    subtitle = "Mediana por previsão (s)" if pt else "Median seconds per forecast"
    if hours in (24, 168):
        subtitle += "  •  GFS 120 × 80  •  MetOcean 7.14  •  n = 3"
        ax.set_xlabel("ww3-gpu 445bb840   /   WW3 cd057c92   /   MetOcean 7b9081da")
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


def monthly_projection() -> tuple[Decimal, int, Decimal, Decimal]:
    """31 days, separate launches. Rate and FX are frozen benchmark assumptions."""
    row, = [r for r in records(HERE / "metocean714.tsv")
            if r["runtime"] == "100% GPU" and r["hours"] == "168"]
    seconds = median(Decimal(row[f"run_{n}_s"]) for n in (1, 2, 3))
    if seconds <= 0 or seconds != Decimal(row["median_s"]) or row["HS_mismatches"] != "0":
        raise ValueError("Unverified CUDA timing or wave-height mismatch")
    refs = records(HERE / "gfs-week-parity.tsv")
    for filename, key in (("out_grd.ww3", "grid_sha256"), ("ww3.field.nc", "netcdf_sha256")):
        expected = {r["reference_sha256"] for r in refs if r["check"] == filename}
        if not row[key] or expected != {row[key]}:
            raise ValueError(f"MetOcean reference mismatch for {filename}")
    launches = 4 * 31
    billed = launches * math.ceil(seconds)
    usd = Decimal("0.89") * billed / 3600
    return seconds * launches / 60, billed, usd, usd * Decimal("5.7691")


def costs() -> None:
    minutes, billed, usd, brl = monthly_projection()
    print("One RTX 4090 · 4 seven-day forecasts/day × 31 days · 124 launches")
    print(f"100% GPU · {minutes:.3f} solver minutes · {billed} billed seconds at US$0.89/h")
    print(f"Projected solver rental: US${usd:.2f} (R${brl:.2f}) per month, excluding overhead.")


def cpu_batches() -> dict[str, list[float]]:
    """Require matched wind, output and thread counts before computing speedup."""
    rows = records(HERE / "cpu-batches.tsv")
    if len(rows) != 9 or any(r["threads"] != "32" for r in rows):
        raise ValueError("Expected nine 32-thread CPU measurements")
    for key in ("wind_sha256", "grid_sha256"):
        hashes = {r[key] for r in rows}
        if len(hashes) != 1 or len(hashes.pop()) != 64:
            raise ValueError(f"Different CPU benchmark files: {key}")
    data = {}
    for variant in ("metocean", "default", "resized"):
        group = [r for r in rows if r["runtime"] == variant]
        times = [float(r["wall_s"]) for r in group]
        if sorted(r["repeat"] for r in group) != ["1", "2", "3"] or not all(
                math.isfinite(t) and t > 0 for t in times):
            raise ValueError(f"Invalid trials for {variant}")
        data[variant] = times
    return data


def cpu_figure() -> Figure:
    data = cpu_batches()
    fig, ax = plt.subplots(figsize=(11, 4), facecolor="#080f19")
    fig.subplots_adjust(left=.32, right=.96, bottom=.26, top=.71)
    ax.set_facecolor("#080f19")
    fig.text(.045, .86, "CPU only   /   12-hour South Atlantic GFS forecast",
             color="white", weight="bold", fontsize=17)
    fig.text(.045, .76, "Intel Core i9-14900   ·   32 OpenMP threads   ·   9,204 sea points   ·   median of three runs",
             color="#c8d9ea", fontsize=11)
    baseline = median(data["metocean"])
    ax.set_xlim(0, max(max(times) for times in data.values()) * 1.35)
    for y, (name, times) in enumerate(data.items()):
        value = median(times)
        ax.barh(y, value, height=.57, color="#6499bf" if not y else "#44d4b0")
        ax.scatter(times, [y] * 3, color="white", marker="|", s=230, zorder=3)
        label = f"{value:.2f} s"
        if y:
            label += f"   {baseline / value:.2f}×"
        ax.annotate(label, (max(times), y), xytext=(10, 0), textcoords="offset points",
                    va="center", color="white", weight="bold", fontsize=12)
    ax.set_yticks(range(3), ["MetOcean 7.14 OpenMP", "Kokkos   ·   1,024 / 1,024 MiB",
                             "Kokkos   ·   8,192 / 1,024 MiB"])
    ax.invert_yaxis()
    ax.set_xticks([])
    ax.tick_params(colors="white", pad=12, length=0, labelsize=11)
    ax.spines[:].set_visible(False)
    fig.text(.045, .14, "Ticks show individual wall times with no cooling pauses. All nine native output files matched.",
             color="#c8d9ea")
    fig.text(.045, .065, "Both CPU settings fit each operation in one batch. Speedups compare Kokkos with MetOcean 7.14 OpenMP.",
             color="#c8d9ea")
    return fig


def batch_figure() -> Figure:
    """Compare only the one-hour runs with identical native output."""
    rows = [r for r in records(HERE / "marola-rtx4090.tsv") if r["simulated_hours"] == "1"]
    hashes = {r["output_sha256"] for r in rows}
    if len(rows) != 5 or len(hashes) != 1 or len(hashes.pop()) != 64:
        raise ValueError("Expected five matching native grids")
    labels = [f"{int(r['propagation_mib']):,} / {int(r['source_terms_mib']):,}    ·    "
              + ("striped 256" if r["case"].startswith("stripe") else r["xyp3_team"]) for r in rows]
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.5), facecolor="#080f19")
    fig.subplots_adjust(left=.27, right=.97, bottom=.19, top=.72, wspace=.18)
    fig.text(.04, .88, "One simulated hour on a global 0.25° grid", color="white",
             fontsize=18, weight="bold")
    fig.text(.04, .79, "RTX 4090   /   50 frequencies × 36 directions   /   562,519 sea points",
             color="#c8d9ea", fontsize=11)
    fig.text(.04, .735, "Batch caps (MiB)  ·  team", color="#c8d9ea", fontsize=10)
    for ax, key, title in zip(axes, ("wall_s", "peak_solver_mib"),
                              ("Solver wall time (s)", "Peak solver VRAM (MiB)")):
        values = [float(r[key]) for r in rows]
        ax.set_facecolor("#080f19")
        ax.barh(range(len(rows)), values, height=.55, color=["#6499bf"] * 4 + ["#44d4b0"])
        ax.set_xlim(0, max(values) * 1.28)
        ax.set_yticks(range(len(rows)), labels if ax is axes[0] else [""] * len(rows))
        ax.invert_yaxis()
        ax.set_xticks([])
        ax.tick_params(colors="white", length=0, pad=10)
        ax.spines[:].set_visible(False)
        ax.set_title(title, loc="left", color="#c8d9ea", fontsize=11)
        for i, value in enumerate(values):
            label = f"{value:,.1f}" if key == "wall_s" else f"{value:,.0f}"
            ax.annotate(label, (value, i), xytext=(6, 0), textcoords="offset points",
                        va="center", color="white")
    fig.text(.04, .09, "Propagation / source-term caps. Last row also changes XYP3 scheduling. One trial per setting.",
             color="#c8d9ea")
    fig.text(.04, .035, "All five native outputs matched byte for byte. WW3 regtest pending.",
             color="#c8d9ea")
    return fig


def marola_projection() -> tuple[Decimal, int, Decimal, Decimal]:
    """Price 124 launches using one completed +6 to +168 h replay."""
    rows = records(HERE / "marola-rtx4090.tsv")
    full, = [r for r in rows if r["case"] == "full-seven-mos"]
    seconds = Decimal(full["wall_s"])
    if (full["simulated_hours"] != "162" or not seconds.is_finite() or seconds <= 0
            or len(full["output_sha256"]) != 64):
        raise ValueError("Incomplete global solver replay")
    billed = 4 * 31 * math.ceil(seconds)
    usd = Decimal("0.89") * billed / 3600
    return seconds, billed, usd, usd * Decimal("5.7691")


def marola_costs() -> None:
    seconds, billed, usd, brl = marola_projection()
    print("Native global 0.25° · 50 × 36 spectrum · RTX 4090 · 124 launches")
    print(f"Measured solver time: {seconds / 3600:.2f} h per forecast; {billed / 3600:,.2f} billed GPU hours per month.")
    print(f"Projected solver rental: US${usd:,.2f} (R${brl:,.2f}) per month, excluding overhead.")


def cost_figure() -> Figure:
    seconds, billed, usd, brl = marola_projection()
    fig = plt.figure(figsize=(12, 4.1), facecolor="#05090E")
    fig.text(.05, .86, "Monthly solver rental   /   one RTX 4090", color="white", fontsize=19, weight="bold")
    fig.text(.05, .74, "Native global 0.25°   ·   50 frequencies × 36 directions   ·   seven-day GFS   ·   124 starts/month",
             color="#c8d9ea", fontsize=12)
    for x, value, caption in ((.05, f"{seconds / 3600:.2f} h", "Measured solver time"),
                              (.33, f"{billed / 3600:,.2f} h", "Billed GPU hours per month"),
                              (.59, f"US${usd:,.2f}  /  R${brl:,.2f}", "Projected monthly cost")):
        fig.text(x, .51, value, parse_math=False, color="#44D4B0", fontsize=21, weight="bold")
        fig.text(x, .40, caption, color="white", fontsize=11)
    fig.text(.05, .26, "One measured replay   ·   +6 to +168 h   ·   8,192 / 1,024 MiB caps   ·   256 threads per team",
             color="#c8d9ea")
    fig.text(.05, .17, f"Time left per six-hour cycle before preparation and export: {(21600 - seconds) / 3600:.2f} h",
             color="#c8d9ea")
    fig.text(.05, .08, "US$0.89/h   ·   R$5.7691/USD   ·   excludes preparation, export, storage and transfers",
             parse_math=False, color="#c8d9ea")
    return fig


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
        ax.text(.2, 1.1, f"100% GPU   ·   RTX 4090   ·   {gfs_seconds(168)} s median   ·   Earlier NOAA physics benchmark",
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


def noaa_comparison() -> Figure:
    """Count distinct 32-bit words in every hourly HS record, before packing."""
    import tarfile
    from metocean_export import records as grid_records

    def read_grid(bundle: tarfile.TarFile, name: str, hours: int) -> bytes:
        stream = bundle.extractfile(name)
        if stream is None:
            raise ValueError(name)
        frames = grid_records(stream.read())
        if len(frames) != 1 + 3 * (hours + 1) or any(len(f) != 9204 * 4 for f in frames[3::3]):
            raise ValueError(f"Incomplete GFS grid: {name}")
        return b"".join(frames[3::3])

    data = BOOKS.parent / "docs/data"
    with tarfile.open(data / "gfs-main-12h.tar.xz") as main, tarfile.open(data / "noaa-develop-gfs.tar.xz") as dev:
        reference = read_grid(main, "./mos/out_grd.ww3", 12)
        candidates = [read_grid(main, "./main/out_grd.ww3", 12), read_grid(dev, "./12/out_grd.ww3", 12)]
    counts = []
    for candidate in candidates:
        counts.append([sum(reference[i:i+4] != candidate[i:i+4] for i in range(h*36816, (h+1)*36816, 4))
                       for h in range(13)])
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.5), layout="constrained")
    fig.patch.set_facecolor("#05090E")
    fig.suptitle("MetOcean 7.14 vs NOAA   /   differing wave heights per hour", color="white", fontsize=17)
    for ax, values, branch, color in zip(axes, counts, ("main 7823bd24", "develop c0eacbc4"), ("#FFB547", "#69C4EF"), strict=True):
        ax.set_facecolor("#05090E")
        ax.set_title(f"NOAA {branch}   ·   {sum(values):,} of 119,652", color=color, fontsize=12)
        ax.bar(range(13), values, color=color, width=.68)
        ax.set_xticks(range(13))
        ax.set_ylim(0, max(values) * 1.2)
        ax.tick_params(colors="#c8d9ea", length=0)
        ax.set_xlabel("Hour UTC, 15 January 2025", color="#c8d9ea", labelpad=8)
        ax.spines[:].set_visible(False)
        for h, v in enumerate(values):
            ax.annotate(str(v), (h, v), xytext=(0, 4), textcoords="offset points",
                        ha="center", fontsize=9, color="white")
    fig.supxlabel("Independent y-scales   ·   identical GFS winds   ·   MetOcean 7.14.mos-92e2cf6 with OpenMP fix 7b9081da",
                  fontsize=10, color="#c8d9ea")
    return fig


def verify_native_outputs(rows: list[dict[str, str]]) -> None:
    """Validate all native grids and the common NetCDF writer before reporting a match."""
    import tarfile
    from hashlib import sha256

    keys = {"Kokkos OpenMP": "omp", "Kokkos Hybrid": "hybrid", "100% GPU": "cuda"}
    expected: dict[str, str] = {}
    for row in rows:
        h = row["hours"]
        backend = keys[row["runtime"]]
        for name, field in (("out_grd.ww3", "grid_sha256"), ("ww3.field.nc", "netcdf_sha256")):
            reference = f"{h}/mos/{name}"
            digest = row[field]
            if not digest or expected.setdefault(reference, digest) != digest:
                raise ValueError(f"Conflicting reference hashes for {reference}")
            for repeat in (1, 2, 3):
                expected[f"{h}/{backend}/{repeat}/{name}"] = digest
    day = {row["hours"] for row in rows} == {"24"}
    horizons = {"24"} if day else {"12", "168"}
    if len(expected) != 20 * len(horizons) or {r["hours"] for r in rows} != horizons:
        raise ValueError("Expected three runtimes and three repeats per horizon")
    filename = "metocean714-24h.tar.xz" if day else "metocean714-gfs.tar.xz"
    with tarfile.open(BOOKS.parent / "docs/data" / filename, "r|xz") as archive:
        for entry in archive:
            path = entry.name.removeprefix("./")
            if path.endswith("/native.ww3"):
                raise ValueError("Legacy archive contains converted grids")
            if not path.endswith(("/out_grd.ww3", "/ww3.field.nc")):
                continue
            if not entry.isfile() or path not in expected:
                raise ValueError(f"Unexpected output {path}")
            stream = archive.extractfile(entry)
            if stream is None or sha256(stream.read()).hexdigest() != expected.pop(path):
                raise ValueError(f"Output mismatch in {path}")
    if expected:
        raise ValueError(f"Missing outputs: {sorted(expected)}")


def metocean_results() -> Figure:
    """Show the checked field bits separately from the output layout."""
    rows = records(HERE / "metocean714.tsv")
    verify_native_outputs(rows)
    noaa = records(HERE / "noaa-develop.tsv")
    fig, ax = plt.subplots(figsize=(12, 5.9), layout="constrained")
    fig.patch.set_facecolor("#05090E")
    ax.axis("off")
    ax.set_xlim(0, 12)
    ax.set_ylim(0, 6)

    def label(x: float, y: float, value: str, size: int = 11, color: str = "#d9e3ea") -> None:
        ax.text(x, y, value, fontsize=size, color=color, va="center")

    label(.15, 5.65, "MetOcean 7.14   /   South Atlantic GFS forecast", 18, "white")
    label(.15, 5.17, "15 Jan 2025, 00 UTC   ·   32 OpenMP threads   ·   one RTX 4090   ·   medians of three accelerated runs")
    label(.15, 4.79, "HS differences count unrounded wave heights across all hourly grids. Both horizons used identical wind inputs.", 10)
    columns = (.15, 2.82, 4.02, 5.4, 6.85, 8.42, 10.03)
    for x, title in zip(columns, ("Runtime", "12 h", "7 days", "HS Δ 12 h", "HS Δ 7 d", "Native grid", "NetCDF"), strict=True):
        label(x, 4.22, title, 10, "#8FA3AD")
    label(.15, 3.76, "MetOcean OpenMP")
    label(2.82, 3.76, "Reference   ·   7.14.mos-92e2cf6 with OpenMP fix 7b9081da")
    label(.15, 3.29, "NOAA develop")
    label(2.82, 3.29, "c0eacbc4")
    for i, name in enumerate(("Kokkos OpenMP", "Kokkos Hybrid", "100% GPU")):
        y = 2.82 - i * .47
        label(.15, y, name)
        for j, h in enumerate(("12", "168")):
            row, = [r for r in rows if r["runtime"] == name and r["hours"] == h]
            baseline, = [r for r in noaa if r["hours"] == h]
            seconds = median(float(row[f"run_{n}_s"]) for n in (1, 2, 3))
            if seconds != float(row["median_s"]) or row["HS_mismatches"] != "0":
                raise ValueError("Check MetOcean replay results")
            if any(row[k] != baseline["reference_" + k] for k in ("grid_sha256", "netcdf_sha256")):
                raise ValueError("MetOcean output hashes differ")
            if i == 0:
                label(columns[j + 3], 3.29, f"{int(baseline['HS_mismatches']):,}", 11, "#FFB547")
            label(columns[j + 1], y, f"{seconds:.2f} s")
            label(columns[j + 3], y, "0", 11, "#44D4B0")
        label(8.42, y, "Match", 11, "#44D4B0")
        label(10.03, y, "Match", 11, "#44D4B0")
    label(8.42, 3.29, "Differ", 11, "#FFB547")
    label(10.03, 3.29, "Differ", 11, "#FFB547")
    label(.15, 1.35, "Native grids checked before any conversion. All three use the MetOcean NetCDF writer. WW3 regtest pending.", 10)
    label(.15, .89, "Solver 445bb840   ·   Native writer b21ee710   ·   WW3 fork cd057c92   ·   Intel i9-14900", 10)
    label(.15, .43, "Significant wave height only   ·   119,652 values over 12 h   ·   1,555,476 values over 7 days", 10)
    return fig


if __name__ == "__main__":
    verify_native_outputs(records(HERE / "metocean714-24h.tsv"))
    comparison = noaa_comparison()
    comparison.savefig(BOOKS.parent / "docs/media/noaa-metocean-disparity.png", dpi=160)
    plt.close(comparison)
    cpu = cpu_figure()
    cpu.savefig(BOOKS.parent / "docs/media/cpu-batches.png", dpi=160)
    plt.close(cpu)
    batches = batch_figure()
    batches.savefig(BOOKS.parent / "docs/media/marola-batches.png", dpi=160)
    plt.close(batches)
    budget = cost_figure()
    budget.savefig(BOOKS.parent / "docs/media/rtx4090-monthly.png", dpi=160)
    plt.close(budget)
    current = metocean_results()
    current.savefig(BOOKS.parent / "docs/media/metocean714-gfs.png", dpi=160)
    plt.close(current)
    parity = output_parity()
    parity.savefig(BOOKS.parent / "docs/media/full-output-parity.png", dpi=160)
    plt.close(parity)
    weekly = output_parity(week=True)
    weekly.savefig(BOOKS.parent / "docs/media/gfs-week-parity.png", dpi=160)
    plt.close(weekly)
    costs()
    marola_costs()
    for hours in (24, 168, 720):
        show(hours)
        for pt in (False, True):
            figure = chart(hours, pt)
            stem = "atlantic-hindcast" if hours == 720 else "gfs-metocean714"
            name = f"{stem}-{hours}h" + ("-pt" if pt else "") + ".png"
            figure.savefig(BOOKS.parent / "docs/media" / name, dpi=175)
            plt.close(figure)


def ratios() -> None:
    data = cpu_batches()
    print("12 h • MetOcean 7.14 OpenMP, 32 threads / Kokkos median")
    for name in ("default", "resized"):
        print(f"{name}: {median(data['metocean'])/median(data[name]):.2f}×")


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
    gpu = samples(720).get(DEVICE, [])
    print(f"100% GPU vs MetOcean 7.14 • wind and native grid SHA-256 matches: {len(gpu)}/100")
    print("Kokkos Hybrid vs MetOcean 7.14 • archived comparison")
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
