"""Build the two research manuscripts from the same frozen evidence."""
import csv
import re
import subprocess
import sys
import zipfile
from collections import Counter
from pathlib import Path
from statistics import median

PUB = Path("pubs")
DATA = Path("notebooks/profiling")
SHARED = PUB / "shared"
OUT = Path("build/publications")
PIN = "7ec90c1ba2eca654ae47853a132576d4e8112a75"
TARGETS = {"ocean-modelling": "paper", "thesis": "projeto-final"}


def read(path):
    with path.open() as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def run(*args):
    return subprocess.check_output(args, text=True)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def timing(rows):
    result = {}
    for name, threads in [("MetOcean 7.14 OpenMP", "32"), ("Kokkos Hybrid", "8")]:
        group = sorted((r for r in rows if r["runtime"] == name), key=lambda r: r["trial"])
        require([r["trial"] for r in group] == ["1", "2", "3"], name)
        require(all(r["threads"] == threads for r in group), "thread count")
        wall = [float(r["wall_s"]) for r in group]
        adjusted = [w - float(r["cooling_s"]) for r, w in zip(group, wall)]
        require(all(0 < a <= w < float("inf") for a, w in zip(adjusted, wall)), "time")
        result[name] = wall, adjusted
    require(len(rows) == 6, "trial count")
    for key in ("wind_sha256", "grid_sha256", "namelist_sha256"):
        values = {r[key] for r in rows}
        require(len(values) == 1 and re.fullmatch("[a-f0-9]{64}", values.pop()), key)
    return result


def plot(times, pt):
    import matplotlib.pyplot as plt
    fig, axes = plt.subplots(1, 2, figsize=(6.2, 2.7), layout="constrained")
    for ax, (name, (wall, adj)), color in zip(axes, times.items(), ["#994624", "#006e73"]):
        ax.scatter([1, 2, 3], wall, s=52, facecolors="white", edgecolors=color)
        ax.scatter([1, 2, 3], adj, s=13, color=color)
        ax.axhline(median(adj), color=color, linestyle="--", linewidth=1)
        ax.set_title(name, fontsize=10, loc="left", color=color)
        ax.set_xticks([1, 2, 3])
        ax.set_xlabel("Execução" if pt else "Trial", fontsize=9)
        ax.set_ylabel("s", rotation=0)
        ax.set_xlim(.65, 3.35)
        ax.tick_params(labelsize=8)
        ax.spines[["right", "top"]].set_visible(False)
        ax.grid(axis="y", alpha=.18)
    fig.savefig(OUT / ("trials-pt.pdf" if pt else "trials.pdf"))
    plt.close(fig)


def profile_chart(times, stages, total):
    import matplotlib.pyplot as plt
    records = read(SHARED / "profile.tsv")
    short = []
    long = []
    for key in ("srce.batch", "xyp3", "ktp3"):
        values = [r for r in records if r["stage"] == key]
        require([r["trial"] for r in values] == ["1", "2", "3"], key)
        short.append(100 * median(float(r["seconds"]) for r in values) / median(times["Kokkos Hybrid"][0]))
        long.append(100 * stages[key+".call"] / total)
    for key, val in [("VA host-to-device copies", "1"), ("VA device-to-host copies", "0"),
                     ("W3OUTG bytes copied back D2H", "2250076"), ("W3SRCE spectra computed", "1687557")]:
        require([r["count"] for r in records if r["stage"] == key] == [val]*3, key)
    for pt in (False, True):
        fig, ax = plt.subplots(figsize=(6, 2.9), layout="constrained")
        for values, y, color, label in [(short, .18, "#006e73", "1 h"), (long, -.18, "#974421", "162 h")]:
            bars = ax.barh([2+y, 1+y, y], values, height=.31, color=color, label=label)
            ax.bar_label(bars, labels=[f"{v:.1f}%" for v in values], fontsize=9, padding=4)
        ax.set_yticks([2, 1, 0], ["Fontes", "Espacial", "Espectral"] if pt else
                      ["Source integration", "Spatial propagation", "Spectral propagation"])
        ax.set_xlim(0, 83)
        ax.legend(frameon=False, loc="lower right")
        ax.set_xlabel("Parcela do tempo do processo (%)" if pt else "Share of process time (%)")
        ax.spines[["right", "top", "left"]].set_visible(False)
        ax.tick_params(axis="y", length=0)
        fig.savefig(OUT / ("profile-pt.pdf" if pt else "profile.pdf"))
        plt.close(fig)
    require([round(x, 2) for x in short] == [69.44, 16.76, 9.82], "short profile changed")
    require([round(x, 2) for x in long] == [24.21, 47.47, 27.49], "long profile changed")
    print("one-hour shares", short, "long replay shares", long)


def evidence():
    OUT.mkdir(parents=True, exist_ok=True)
    rows = read(DATA / "global-heavy.tsv")
    times = timing(rows)
    cpu, hybrid = times.values()
    ratios = [median(a) / median(b) for a, b in zip(cpu, hybrid)]
    require([round(x, 2) for x in ratios] == [18.73, 18.68], "revise manuscripts")
    raw = read(SHARED / "raw.tsv")
    require({r["trial"] for r in raw} == {f"{x}-{i}" for x in ("gpu", "mos32")
                                        for i in range(1, 4)} and len(raw) == 6, "audit")
    require(all(r["output_sha256"] == rows[0]["grid_sha256"] for r in raw), "output")
    for pt in (False, True):
        plot(times, pt)
        lines = ["| " + ("Configuração | Ensaio | Total (s) | Pausa (s) | Ajustado (s)" if pt else
                         "Configuration | Trial | Wall (s) | Pause (s) | Adjusted (s)") + " |",
                 "|:---|---:|---:|---:|---:|"]
        for name, (wall, adj) in times.items():
            for i, (w, a) in enumerate(zip(wall, adj), 1):
                nums = f"{w:.3f} | {w-a:.3f} | {a:.3f}"
                lines.append(f"| {name} | {i} | " + (nums.replace(".", ",") if pt else nums) + " |")
        (OUT / ("table-pt.md" if pt else "table.md")).write_text("\n".join(lines))
    history = dict(line.split() for line in run("git", "log", "--format=%H %as", PIN).splitlines())
    timeline = []
    for event in read(SHARED / "chronology.tsv"):
        sha = run("git", "rev-parse", event["commit"]).strip()
        timeline.append(f"**{history[sha]}** · [`{sha[:8]}`](https://github.com/h0ffmann/ww3-gpu/commit/{sha})  \n{event['event']}")
    (OUT / "history.md").write_text("\n\n".join(timeline))
    traces = read(SHARED / "traces.tsv")
    require(len({r["sha256"] for r in traces}) == len(traces) == 52, "trace inventory")
    require({r["sha256"] for r in read(PUB / "preprint/public-traces.tsv")} <=
            {r["sha256"] for r in traces}, "older traces")
    roles = Counter(r["role"] for r in traces)
    require(roles == {"discovery": 38, "verification": 7, "writing": 6, "experiments": 1},
            "review trace classification")
    require(sum(int(r["turns"] or 0) for r in traces) == 1065 and
            sum(not r["turns"] for r in traces) == 5, "review turn coverage")
    require(len({r["id"] for r in traces}) == len(traces), "duplicate trace id")
    directory = []
    for role in roles:
        entries = [r for r in traces if r["role"] == role]
        directory.append(f"**{role} ({len(entries)}).** " + ", ".join(
            "[{}]({})".format(r["id"], r["view"]) for r in entries) + ".")
    (OUT / "directory.md").write_text("\n\n".join(directory))
    merges = run("git", "log", "--first-parent", "--format=%H%x09%as%x09%s", "caefbd3.." + PIN)
    changes = re.findall(r"(?m)^([a-f0-9]+)\t(\S+)\tMerge pull request #(\d+) ", merges)
    require(len(changes) == 20 and len(history) == 1534, "history cutoff")
    (OUT / "merges.tsv").write_text("sha\tdate\tpr\n" + "".join("\t".join(c)+"\n" for c in changes))
    report = run("python3", "pubs/preprint/evidence.py")
    for path in ("claims.tsv", "experiments.tsv"):
        for row in read(SHARED / path):
            require(Path(row["source"]).is_file(), row["source"])
    stages = {r["stage"]: float(r["seconds"]) for r in read(DATA / "marola-stages.tsv")}
    total = float(read(DATA / "marola-rtx4090.tsv")[-1]["wall_s"])
    profile_chart(times, stages, total)
    editions = read(SHARED / "editions.tsv")
    require([int(r["version"]) for r in editions] == list(range(1, 13)), "editions")
    require(len({r["sha256"] for r in editions[1:4]}) == 1, "revision history")
    table = ["| Edição | Páginas | SHA-256 (prefixo) |", "|:---|---:|:---|"]
    for r in editions:
        table.append("| [v{}]({}) | {} | `{}` |".format(r["version"], r["pdf"], r["pages"], r["sha256"][:16]))
    (OUT / "editions.md").write_text("\n".join(table))
    print("wall, adjusted", ratios, "history", len(history), "roles", roles)
    print("long replay, inclusive %", {k: round(100*v/total, 2) for k,v in stages.items() if k.endswith(".call")})
    print("initialization", [median(float(r["init_s"]) for r in raw if r["trial"].startswith(x))
                             for x in ["mos32", "gpu"]])
    (OUT / "inventory.txt").write_text(report + str(roles) + "\n")


def build(target):
    folder = PUB / target
    pt = target == "thesis"
    name = TARGETS[target]
    md = "\n\n".join(p.read_text() for p in [folder/"metadata.md", *sorted((folder/"chapters").glob("*.md"))])
    for item in re.findall(r"<!-- include: ([\w-]+) -->", md):
        md = md.replace(f"<!-- include: {item} -->", (OUT / (item+".md")).read_text())
    require(not re.search(r"(?i)\b(rust|chaceon|(?-i:TODO|TBD))\b|<!-- include:", md), "scope")
    source = OUT / (name+".md")
    source.write_text(md)
    work = OUT / name
    work.mkdir(exist_ok=True)
    tex = work / (name+".tex")
    args = ["pandoc", str(source), "-s", "--citeproc", "--fail-if-warnings",
            "--bibliography=pubs/shared/references.bib", "--number-sections",
            "--include-in-header=pubs/shared/style.tex", "-o", str(tex)]
    if pt:
        args += ["--top-level-division=chapter", "--include-before-body=pubs/thesis/format/front.tex"]
    subprocess.run(args, check=True)
    for _ in range(3):
        with (work/"compile.txt").open("w") as log:
            subprocess.run(["xelatex", "-no-shell-escape", "-halt-on-error", "-interaction=nonstopmode",
                            "-output-directory="+str(work), str(tex)], stdout=log, check=True)
    log = (work/(name+".log")).read_text()
    require(not re.search(r"Missing character|undefined references|Overfull .[hv]box", log), work)
    pdf = work / (name+".pdf")
    body = run("pdftotext", str(pdf), "-")
    require(not re.search(r"(?i)\b(rust|chaceon|(?-i:TODO|TBD))\b|\?\?|\[@", body), "PDF text")
    require(all(t in body for t in (["18,68", "18,73", "Referências"] if pt else
                                    ["18.68", "18.73", "References"])), "missing results")
    (folder/pdf.name).write_bytes(pdf.read_bytes())
    with zipfile.ZipFile(OUT / (name+"-source.zip"), "w", zipfile.ZIP_DEFLATED) as archive:
        archive.write(tex, tex.name)
        archive.write(source, source.name)
        archive.write(pdf, pdf.name)
        for path in sorted(set(re.findall(r"\\includegraphics(?:\[.*?\])?\{([^}]+\.pdf)\}", tex.read_text()))):
            archive.write(path)
        for path in [SHARED/"references.bib", SHARED/"raw.tsv", SHARED/"profile.tsv",
                     DATA/"global-heavy.tsv", DATA/"marola-stages.tsv", DATA/"marola-rtx4090.tsv",
                     DATA/"metocean714.tsv", DATA/"gfs-timing.tsv"]:
            archive.write(path)
        if pt:
            for file in ("editions.tsv", "traces.tsv", "chronology.tsv"):
                archive.write(SHARED/file)
            archive.write(OUT/"merges.tsv")
        else:
            archive.write(folder/"highlights.md", "highlights.md")
        archive.writestr("BUILD.txt", f"Review copy. Run xelatex -no-shell-escape {tex.name} three times from this directory.\n"
                         "Use TeX Live with TeX Gyre, Latin Modern and DejaVu fonts.\n"
                         "The assembled Markdown is provided for review. Edit chapter sources in ww3-gpu.\n")
    print(target, body.count("\f"), "pages")


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "all"
    evidence()
    for target in TARGETS:
        if mode in ("all", "check", target):
            build(target)
