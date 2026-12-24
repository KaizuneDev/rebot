"""SPDX 2.3 member-level QA inventory. Unknown licensing stays NOASSERTION."""

import argparse
import hashlib
import io
import json
import zipfile
from datetime import datetime, timezone
from pathlib import Path

from rebot_manifest import ROOT, VERSION, digest
from rebot_release_check import archive_inventory


def checksums(data):
    return [
        {"algorithm": "SHA1", "checksumValue": hashlib.sha1(data, usedforsecurity=False).hexdigest()},
        {"algorithm": "SHA256", "checksumValue": hashlib.sha256(data).hexdigest()},
    ]


def package_origins(components, cache, runtime):
    mapping = {}
    for row in components:
        if not row.get("purl"):
            continue
        name = row["name"].lower()
        version = row["version"]
        for binary in (cache / name / version).rglob("*.dll"):
            mapping[digest(binary)] = row["purl"]
    for binary in runtime.rglob("*"):
        if binary.suffix.lower() in (".dll", ".exe"):
            mapping[digest(binary)] = "pkg:nuget/Microsoft.NETCore.App.Runtime.win-x64@" + runtime.name
    return mapping


def generate(folder, cache, runtime, revision, timestamp):
    components = archive_inventory(folder, cache)
    mapping = package_origins(components, cache, runtime)
    key = digest(folder / "SHA256SUMS.txt")
    bom = {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"Rebot private Windows QA {VERSION} (not approved)",
        "documentNamespace": f"https://github.com/KaizuneDev/rebot/spdx/{revision}/{key}",
        "creationInfo": {"creators": ["Tool: rebot-spdx-1"], "created": timestamp},
        "documentDescribes": [],
        "packages": [],
        "files": [],
        "relationships": [],
    }
    files = bom["files"]
    for index, archive in enumerate(sorted(folder.glob("*.zip"))):
        pid = f"SPDXRef-Archive-{index}"
        bom["documentDescribes"].append(pid)
        members = []
        with zipfile.ZipFile(archive) as package:
            for entry in sorted(package.namelist()):
                data = package.read(entry)
                fid = f"SPDXRef-File-{len(files)}"
                values = checksums(data)
                members.append(values[0]["checksumValue"])
                suffix = Path(entry).suffix.lower()
                record = {
                    "SPDXID": fid,
                    "fileName": "./" + entry,
                    "checksums": values,
                    "licenseConcluded": "NOASSERTION",
                    "licenseInfoInFiles": ["NOASSERTION"],
                    "copyrightText": "NOASSERTION",
                }
                if suffix in (".dll", ".exe", ".nupkg"):
                    record["fileTypes"] = ["ARCHIVE" if suffix == ".nupkg" else "BINARY"]
                    origin = mapping.get(values[1]["checksumValue"])
                    record["comment"] = origin or "Local output or unresolved origin; requires build provenance"
                files.append(record)
                bom["relationships"].append({
                    "spdxElementId": pid,
                    "relationshipType": "CONTAINS",
                    "relatedSpdxElement": fid,
                })
                if suffix == ".nupkg":
                    with zipfile.ZipFile(io.BytesIO(data)) as sdk:
                        if sdk.testzip() or len(set(sdk.namelist())) != len(sdk.namelist()):
                            raise ValueError("Corrupt SDK archive")
                        for child in sorted(sdk.namelist()):
                            child_id = f"SPDXRef-File-{len(files)}"
                            files.append({
                                "SPDXID": child_id,
                                "fileName": "./" + child,
                                "checksums": checksums(sdk.read(child)),
                                "copyrightText": "NOASSERTION",
                                "licenseConcluded": "NOASSERTION",
                                "licenseInfoInFiles": ["NOASSERTION"],
                                "comment": "Embedded in " + entry,
                            })
                            bom["relationships"].append({
                                "spdxElementId": child_id,
                                "relationshipType": "CONTAINED_BY",
                                "relatedSpdxElement": fid,
                            })
        verify_code = hashlib.sha1("".join(sorted(members)).encode(), usedforsecurity=False).hexdigest()
        bom["packages"].append({
            "SPDXID": pid,
            "name": archive.name,
            "versionInfo": VERSION,
            "downloadLocation": "NOASSERTION",
            "filesAnalyzed": True,
            "primaryPackagePurpose": "ARCHIVE",
            "checksums": checksums(archive.read_bytes()),
            "packageVerificationCode": {"packageVerificationCodeValue": verify_code},
            "licenseConcluded": "NOASSERTION",
            "licenseDeclared": "NOASSERTION",
            "licenseInfoFromFiles": ["NOASSERTION"],
            "copyrightText": "NOASSERTION",
            "sourceInfo": "Packaging revision " + revision,
        })
    return bom


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--cache", type=Path, default=ROOT / "bin/nuget-cache")
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--revision", required=True)
    options = parser.parse_args()
    now = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    data = generate(options.archives, options.cache, options.runtime.resolve(strict=True), options.revision, now)
    with options.output.open("x", encoding="utf-8", newline="\n") as target:
        json.dump(data, target, indent=2, sort_keys=True)
        target.write("\n")
