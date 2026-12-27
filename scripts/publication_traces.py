"""Refresh public aiXiv metadata. Never store transcripts or local session data."""
import csv
import hashlib
import re
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from subprocess import check_output

from bs4 import BeautifulSoup

BASE = "https://aixiv.online"
OUT = Path("pubs/shared")


def fetch(path):
    return check_output(["curl", "-fsSL", "--retry", "2", BASE + path])


def trace(link):
    path = link["href"].removesuffix("/view")
    record = link.parent
    meta = record.get_text(" ", strip=True)
    digest = hashlib.sha256(fetch(path)).hexdigest()
    prefix = re.search(r"sha256:\s*([0-9a-f]+)", meta)[1]
    if not digest.startswith(prefix):
        raise ValueError(path)
    turns = re.search(r"(\d+) turns?", meta)
    chips = [s.get_text(strip=True) for s in record.select(".chip")]
    return [path.split("/")[-1], *chips[:2], " ".join(chips[2:]),
            turns[1] if turns else "", digest, BASE + path + "/view"]


if __name__ == "__main__":
    page = BeautifulSoup(fetch("/abs/2611.01104v12"), "html.parser")
    links = page.select('li a[href^="/trace/"][href$="/view"]')
    if not links:
        raise ValueError("No trace inventory")
    with ThreadPoolExecutor(4) as pool:
        rows = list(pool.map(trace, links))
    with (OUT / "traces.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow("id role agent model turns sha256 view".split())
        writer.writerows(rows)
    editions = []
    for version in range(1, 13):
        path = f"/pdf/2611.01104v{version}"
        pdf = fetch(path)
        pages = re.search(rb"Pages:\s+(\d+)", check_output(["pdfinfo", "-"], input=pdf))[1]
        editions.append([version, pages.decode(), hashlib.sha256(pdf).hexdigest(), BASE + path])
    with (OUT / "editions.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["version", "pages", "sha256", "pdf"])
        writer.writerows(editions)
