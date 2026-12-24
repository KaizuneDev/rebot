"""Offline, fail-closed Rebot distribution inventory. Never uploads or installs files."""

import argparse
import hashlib
import io
import json
import re
import zipfile
from pathlib import Path
from xml.etree import ElementTree

from package_rebot_preview import MANAGED_NOTICES, restricted_editor_file
from rebot_manifest import ROOT, VERSION, digest, indexed_sources, inventory

PIN = "176bc52d9605cedf79a5631ca42a42716f5f6d9d"
LOCK = ROOT / "misc/scripts/rebot_sources.lock.json"
LICENSES = {"LICENSE.txt", "COPYRIGHT.txt", "AUTHORS.md", "THIRD_PARTY_NOTICES.txt", "REBOT_THIRD_PARTY_LICENSES.md"}


def source_snapshot():
    for name in LICENSES:
        if not (ROOT / name).read_bytes().strip():
            raise ValueError(f"Missing notices: {name}")
    if PIN not in (ROOT / "THIRD_PARTY_NOTICES.txt").read_text(encoding="utf-8"):
        raise ValueError("Incorrect physics notice")
    if PIN not in (ROOT / "misc/scripts/build_physx.ps1").read_text(encoding="utf-8"):
        raise ValueError("Unexpected PhysX build pin")
    return {"physx": PIN, "sources": inventory(), "index_sha256": indexed_sources()}


def nuget_info(name, version, cache):
    spec = cache / name.lower() / version / (name.lower() + ".nuspec")
    if spec.is_file():
        root = ElementTree.parse(spec)
    elif name == "Rebot.Engine" and version == VERSION:
        with zipfile.ZipFile(ROOT / "bin/GodotSharp/Tools/nupkgs" / f"{name}.{version}.nupkg") as package:
            root = ElementTree.fromstring(package.read(f"{name}.nuspec"))
    else:
        return {}
    license_element = root.find(".//{*}license")
    if license_element is None or not license_element.text:
        return {}
    label = license_element.text
    if license_element.get("type") == "expression":
        return {"licenses": [{"expression": label}]}
    return {"licenses": [{"license": {"name": "NuGet license file: " + label}}]}


def pe_properties(data):
    """PE header fields that identify a managed compilation without shipping its bytes.

    Roslyn's deterministic builds derive the COFF TimeDateStamp from the
    compilation hash, so two builds of the same inputs share it; a different
    stamp means different inputs, an equal stamp with different bytes means
    post-processing."""
    if len(data) < 0x40 or data[:2] != b"MZ":
        return []
    offset = int.from_bytes(data[0x3C:0x40], "little")
    if data[offset : offset + 4] != b"PE\0\0":
        return []
    stamp = int.from_bytes(data[offset + 8 : offset + 12], "little")
    return [
        {"name": "pe:timestamp", "value": f"0x{stamp:08x}"},
        {"name": "pe:size", "value": str(len(data))},
    ]


def archive_inventory(folder, cache):
    checks = {}
    for line in (folder / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
        code, name = line.split("  ", 1)
        if name in checks or not re.fullmatch("[0-9a-f]{64}", code):
            raise ValueError("Bad checksum list")
        checks[name] = code
    expected = {f"Rebot-{title}-{VERSION}.zip" for title in ("Editor-win64", "Runtime-win64", "Relay-win64", "SDK")}
    if checks.keys() != expected or {p.name for p in folder.glob("*.zip")} != expected:
        raise ValueError("Unexpected QA archive set")
    components = []
    managed = {}
    for name, code in sorted(checks.items()):
        path = folder / name
        if path.is_symlink() or digest(path) != code:
            raise ValueError(f"Digest mismatch: {name}")
        with zipfile.ZipFile(path) as package:
            names = package.namelist()
            if not LICENSES.issubset(names) or len(names) != len(set(n.casefold() for n in names)):
                raise ValueError(f"Missing notices or duplicate names: {name}")
            if PIN.encode() not in package.read("THIRD_PARTY_NOTICES.txt"):
                raise ValueError("Missing pinned PhysX notice")
            if name.startswith("Rebot-Editor-"):
                for key, expected_hash in MANAGED_NOTICES.items():
                    if hashlib.sha256(package.read("managed-notices/" + key)).hexdigest() != expected_hash:
                        raise ValueError(f"Editor notice mismatch: {key}")
            if "Relay-" in name:
                for item in ("dotnet-notices/LICENSE.TXT", "dotnet-notices/THIRD-PARTY-NOTICES.TXT"):
                    if not package.read(item).strip():
                        raise ValueError(item)
            for entry in sorted(names):
                item = Path(entry)
                if entry.startswith(("/", "\\")) or "\\" in entry or ".." in item.parts or ":" in entry:
                    raise ValueError(f"Invalid archive path: {entry}")
                if restricted_editor_file(item.name):
                    raise ValueError(f"Restricted Visual Studio automation component: {entry}")
                if item.name.lower().startswith((
                    "physxgpu",
                    "freeglut",
                    "avcodec-",
                    "libvlc",
                )) or item.suffix.lower() in (".key", ".pfx", ".pem"):
                    raise ValueError(f"Unexpected restricted input: {entry}")
                with package.open(entry) as stream:
                    fingerprint = hashlib.file_digest(stream, "sha256").hexdigest()
                components.append({
                    "type": "file",
                    "name": f"{name}/{entry}",
                    "hashes": [{"alg": "SHA-256", "content": fingerprint}],
                })
                if entry.endswith((".nupkg", ".snupkg")):
                    # Nested members let an A/B comparison name the file inside a package that moved.
                    with zipfile.ZipFile(io.BytesIO(package.read(entry))) as nested:
                        for inner in sorted(nested.namelist()):
                            if inner.startswith(("/", "\\")) or "\\" in inner or ".." in Path(inner).parts:
                                raise ValueError(f"Invalid nested path: {entry}/{inner}")
                            blob = nested.read(inner)
                            record = {
                                "type": "file",
                                "name": f"{name}/{entry}/{inner}",
                                "hashes": [{"alg": "SHA-256", "content": hashlib.sha256(blob).hexdigest()}],
                            }
                            if inner.endswith(".dll"):
                                record["properties"] = pe_properties(blob)
                            components.append(record)
                if entry.endswith(".deps.json"):
                    for key, dep in json.loads(package.read(entry))["libraries"].items():
                        component, version = key.rsplit("/", 1)
                        if component.casefold() in {"envdte", "microsoft.visualstudio.interop"}:
                            raise ValueError(f"Unresolved interop reference in {entry}: {component}")
                        record = {"type": "library", "name": component, "version": version}
                        if dep["type"] == "package":
                            record["purl"] = f"pkg:nuget/{component}@{version}"
                            record.update(nuget_info(component, version, cache))
                        managed[key] = record
    components.extend(managed[k] for k in sorted(managed))
    components.append({
        "type": "library",
        "name": "PhysX CPU",
        "version": "5.7.0",
        "externalReferences": [{"type": "vcs", "url": f"https://github.com/NVIDIA-Omniverse/PhysX/tree/{PIN}"}],
        "licenses": [{"license": {"id": "BSD-3-Clause"}}],
    })
    # The source inventory is distinct from observed archive members. Do not
    # imply that e.g. Linux development headers ship in the Windows player.
    for root in inventory():
        for sub in root.get("components", []):
            components.append({
                "type": "library",
                "group": "source/" + root["name"],
                "properties": [{"name": "rebot:evidence", "value": "vendored source, not proof of linkage"}],
                "name": sub["name"],
                "version": sub["version"],
                "externalReferences": [{"type": "website", "url": sub["upstream"]}],
                "licenses": [{"license": {"name": sub["declared_license"]}}],
            })
    return components


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--archives", type=Path)
    cli.add_argument("--cache", type=Path, default=ROOT / "bin/nuget-cache")
    cli.add_argument("--write-sbom", type=Path)
    cli.add_argument("--new-source-lock", action="store_true")
    cli.add_argument("--release", action="store_true")
    args = cli.parse_args()
    snapshot = source_snapshot()
    if args.new_source_lock:
        with LOCK.open("x", encoding="utf-8", newline="\n") as out:
            json.dump(snapshot, out, indent=2, sort_keys=True)
            out.write("\n")
    if json.loads(LOCK.read_text(encoding="utf-8")) != snapshot:
        raise SystemExit("Source inventory changed: review and approve the new dependencies")
    pending = [r["name"] for r in snapshot["sources"] if not r["ledger_license_labels"] or not r["reported_version"]]
    print("Unresolved vendor roots:", pending)
    if args.archives:
        components = archive_inventory(args.archives, args.cache)
        print("Checked archive sets and components:", len(components))
        if args.write_sbom:
            bom = {
                "bomFormat": "CycloneDX",
                "specVersion": "1.6",
                "version": 1,
                "metadata": {
                    "component": {"type": "application", "name": "Rebot Windows private QA", "version": VERSION}
                },
                "components": components,
            }
            with args.write_sbom.open("x", encoding="utf-8", newline="\n") as out:
                json.dump(bom, out, indent=2, sort_keys=True)
                out.write("\n")
        pending.extend(c["name"] for c in components if c.get("purl") and not c.get("licenses"))
    if args.release:
        if not args.archives or pending:
            raise SystemExit(f"Blocked: require archives and complete dependency declarations: {pending}")
        # A frozen inventory is NOT a grant of redistribution rights. Require
        # independent approval of the exact archive set; no automatic enrollment.
        approved = ROOT / "misc/scripts/approved-release-sha256.txt"
        if not approved.exists() or approved.read_bytes() != (args.archives / "SHA256SUMS.txt").read_bytes():
            raise SystemExit("Blocked: no reviewed redistribution approval for these exact bytes")


if __name__ == "__main__":
    main()
