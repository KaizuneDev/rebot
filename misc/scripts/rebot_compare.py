"""Compare independently produced archive manifests. Never executes archive members."""

import argparse
import hashlib
import json
import re
from pathlib import Path


def load(folder):
    archives = {}
    for line in (folder / "qa/SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
        digest, name = line.split("  ", 1)
        if (
            name in archives
            or not re.fullmatch(r"[0-9a-f]{64}", digest)
            or not re.fullmatch(r"Rebot-[\w.-]+[.]zip", name)
        ):
            raise ValueError("Malformed or duplicate checksum")
        archives[name] = digest
    files = {}
    for component in json.loads((folder / "qa.cdx.json").read_text(encoding="utf-8"))["components"]:
        if component["type"] != "file":
            continue
        name = component["name"]
        if name in files or name.partition("/")[0] not in archives:
            raise ValueError("Unexpected archive member")
        values = [item["content"] for item in component["hashes"] if item["alg"] == "SHA-256"]
        if len(values) != 1 or not re.fullmatch(r"[0-9a-f]{64}", values[0]):
            raise ValueError("Invalid file hash")
        files[name] = values[0]
    if len(archives) != 4 or {name.partition("/")[0] for name in files} != set(archives):
        raise ValueError("Incomplete archive evidence")
    return archives, files


def compare(left, right):
    differences = []
    for category, a, b in zip(("archive", "member"), load(left), load(right)):
        for name in sorted(a.keys() | b.keys()):
            if a.get(name) != b.get(name):
                differences.append({"category": category, "name": name, "A": a.get(name), "B": b.get(name)})
        for label, data in (("A", a), ("B", b)):
            digest = hashlib.sha256(json.dumps(data, sort_keys=True).encode()).hexdigest()
            print(f"::notice title={category} {label}::{len(data)} records, map SHA256 {digest}")
    # Hosted runners limit notices per step. Emit the compact path summary
    # before the detailed records so uncached clients can diagnose drift.
    paths = [item["name"] for item in differences if item["category"] == "member"]
    summary = json.dumps(paths[:40]).replace("%", "%25")
    print(f"::notice title=Changed members::{len(paths)} differences: {summary[:4000]}")
    for record in differences[:30]:
        message = json.dumps(record, sort_keys=True).replace("%", "%25")
        print(f"::notice title=Byte mismatch::{message}")
    print(f"::notice title=Result::{len(differences)} differences")
    return differences


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left", type=Path)
    parser.add_argument("right", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    delta = compare(args.left, args.right)
    with args.output.open("x", encoding="utf-8") as target:
        json.dump(delta, target, indent=2)
    if delta:
        raise SystemExit("Independent archive/member comparison failed")
