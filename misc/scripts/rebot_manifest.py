"""Produce or verify an unsigned Windows QA inventory. Never installs or executes a package."""

import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import zipfile
from pathlib import Path
from xml.etree import ElementTree

from package_rebot_preview import BIN, PACKAGES, ROOT, VERSION


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def group_entries(group, section):
    """Expand the multi-project ledgers; never label a directory as one library."""
    if group == "linuxbsd_headers":
        section = (ROOT / "thirdparty/linuxbsd_headers/README.md").read_text(encoding="utf-8")
        blocks = re.split(r"^## (.+)$", section, flags=re.M)
    else:
        blocks = re.split(r"^- `([^`]+)`:?$", section, flags=re.M)
    entries = []
    for key, body in zip(blocks[1::2], blocks[2::2]):
        homepage = re.search(r"(?:Upstream: |\* )(https?://[^\s]+)", body)
        version = re.search(r"Version: (.+)$", body, re.M)
        license_name = re.search(r"License: (.+)$", body, re.M)
        if key == "X11":
            description = "; ".join(re.findall(r"^  \* (.+)$", body, re.M))
        elif key == "cubemap_coeffs.h" and "retrieved February 2020" in body:
            description = "coeffs_const_8 and coeffs_quad_32, February 2020 snapshot (no release number)"
        else:
            description = version[1] if version else None
        if not description or not homepage or not license_name:
            raise ValueError(f"Incomplete nested declaration: {group}/{key}")
        entries.append({
            "name": key,
            "version": description,
            "upstream": homepage[1],
            "declared_license": license_name[1],
        })
    if not entries:
        raise ValueError(f"Missing declarations under {group}")
    return entries


def indexed_sources():
    # Git blob IDs avoid platform-dependent CRLF changes. Reject unstaged
    # edits and untracked source files instead of attesting to different bytes.
    def git(*args):
        return subprocess.check_output(["git", *args], cwd=ROOT)

    if git("diff", "--name-only", "--", "thirdparty") or git(
        "ls-files", "--others", "--exclude-standard", "--", "thirdparty"
    ):
        raise ValueError("Unstaged or untracked vendor inputs; review before inventory")
    table = {}
    for entry in git("ls-files", "--stage", "-z", "--", "thirdparty").split(b"\0"):
        if not entry:
            continue
        info, path = entry.split(b"\t", 1)
        if not info.endswith(b" 0"):
            raise ValueError("Unmerged dependency")
        parts = path.split(b"/", 2)
        key = parts[1].decode() if len(parts) == 3 else "."
        table.setdefault(key, hashlib.sha256()).update(entry + b"\0")
    return {name: digest.hexdigest() for name, digest in sorted(table.items())}


def inventory():
    # Map only explicit directory declarations. Do not infer a license from
    # neighboring components, wildcard defaults, or repository visibility.
    records = {}
    ledger = (ROOT / "COPYRIGHT.txt").read_text(encoding="utf-8")
    for block in ledger.split("\n\n"):
        if not block.startswith("Files:"):
            continue
        pattern = re.split(r"\n\S", block, maxsplit=1)[0]
        license_line = re.search(r"^License: (.+)$", block, re.M)
        if license_line:
            for name in re.findall(r"thirdparty/([^/\s]+)/", pattern):
                records.setdefault(name, set()).add(license_line[1])
    upstream = (ROOT / "thirdparty/README.md").read_text(encoding="utf-8")
    sections = {}
    for entry in re.split(r"^## ", upstream, flags=re.M)[1:]:
        key, _, body = entry.partition("\n")
        sections[key.strip()] = body
    components = []
    for folder in sorted((ROOT / "thirdparty").iterdir(), key=lambda p: p.name):
        if not folder.is_dir() or folder.name.startswith("."):
            continue
        section = sections.get(folder.name, "")
        version = re.search(r"^- Version: (.+)$", section, re.M)
        link = re.search(r"^- Upstream: (.+)$", section, re.M)
        if folder.name in ("fonts", "linuxbsd_headers", "misc"):
            children = group_entries(folder.name, section)
            components.append({
                "name": folder.name,
                "components": children,
                "ledger_license_labels": sorted({entry["declared_license"] for entry in children}),
                "reported_version": "per component",
                "upstream": "per component",
            })
            continue
        components.append({
            "name": folder.name,
            "upstream": link[1] if link else None,
            "reported_version": version[1] if version else None,
            "ledger_license_labels": sorted(records.get(folder.name, [])),
        })
    return components


def reject_link(path):
    info = path.lstat()
    if stat.S_ISLNK(info.st_mode) or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        raise ValueError(f"Unexpected link in package: {path}")


def failed_walk(error):
    raise error


def describe(export):
    reject_link(export)
    files = {}
    for directory, dirs, names in os.walk(export, onerror=failed_walk):
        for entry in dirs + names:
            reject_link(Path(directory) / entry)
        for name in names:
            item = Path(directory) / name
            if not item.is_file() or name.lower() == "godotsharpeditor.dll":
                raise ValueError(f"Unexpected player file: {name}")
            files[item.relative_to(export).as_posix()] = digest(item)
    data = "data_Relay_windows_x86_64/"
    for name in [
        "Relay.exe",
        "Relay.console.exe",
        "Relay.pck",
        data + "Relay.dll",
        data + "GodotSharp.dll",
        data + "coreclr.dll",
        data + "hostfxr.dll",
        data + "hostpolicy.dll",
    ]:
        if name not in files or not (export / name).stat().st_size:
            raise ValueError(f"Invalid Windows export: {name}")
    libraries = json.loads((export / data / "Relay.deps.json").read_text(encoding="utf-8-sig"))["libraries"]
    config = json.loads((export / data / "Relay.runtimeconfig.json").read_text(encoding="utf-8-sig"))
    frameworks = config["runtimeOptions"]["includedFrameworks"]
    runtime = next(f["version"] for f in frameworks if f["name"] == "Microsoft.NETCore.App")
    if (
        f"Rebot.Engine/{VERSION}" not in libraries
        or f"runtimepack.Microsoft.NETCore.App.Runtime.win-x64/{runtime}" not in libraries
    ):
        raise ValueError("Mismatched runtime or Rebot version")
    packages = {}
    for identity in PACKAGES:
        package = BIN / "GodotSharp/Tools/nupkgs" / f"{identity}.{VERSION}.nupkg"
        with zipfile.ZipFile(package) as archive:
            spec = ElementTree.fromstring(archive.read(f"{identity}.nuspec"))
            if spec.findtext(".//{*}id") != identity or spec.findtext(".//{*}version") != VERSION:
                raise ValueError(package.name)
            archive.getinfo("LICENSE.txt")
            archive.getinfo("README.md")
            if archive.testzip() is not None:
                raise ValueError(package.name)
        packages[package.name] = digest(package)
    return {
        "schema": 1,
        "channel": "unsigned-local-qa",
        "target": "win-x64",
        "sdk": VERSION,
        "player_sha256": files,
        "development_package_sha256": packages,
        "managed_libraries": sorted(libraries),
        "frameworks": frameworks,
        "source_inventory_not_linkage": inventory(),
        "notices_sha256": {
            name: digest(ROOT / name) for name in ("LICENSE.txt", "COPYRIGHT.txt", "thirdparty/README.md")
        },
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    if args.manifest.resolve().is_relative_to(args.export.resolve()):
        parser.error("Store the inventory outside the export")
    report = describe(args.export)
    if args.verify:
        saved = json.loads(args.manifest.read_text(encoding="utf-8"))
        if saved != report:
            raise SystemExit("Inventory mismatch: do not distribute this build")
    else:
        with args.manifest.open("x", encoding="utf-8", newline="\n") as output:
            json.dump(report, output, indent=2, sort_keys=True)
            output.write("\n")
    print(
        f"{'Verified' if args.verify else 'Recorded'} {len(report['player_sha256'])} player files, "
        f"{len(report['development_package_sha256'])} packages, {len(report['source_inventory_not_linkage'])} source roots"
    )


if __name__ == "__main__":
    main()
