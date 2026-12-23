"""Build private QA archives from a validated Windows build. Never publishes."""

import argparse
import hashlib
import shutil
import subprocess
import zipfile
from pathlib import Path
from xml.etree import ElementTree

ROOT = Path(__file__).resolve().parents[2]
BIN = ROOT / "bin"
# Source checks run before the managed build creates SdkPackageVersions.props.
VERSION = ElementTree.parse(ROOT / "examples/relay/Relay.csproj").getroot().attrib["Sdk"].split("/", 1)[1]
PACKAGES = ("Rebot.SDK", "Rebot.Generators", "Rebot.Engine", "Rebot.Editor")


def relative_files(folder):
    return [path for path in folder.rglob("*") if path.is_file()]


def archive(destination, members):
    with zipfile.ZipFile(destination, "x") as output:
        for name, path in sorted(members.items()):
            if path.is_symlink() or not path.is_file():
                raise ValueError(f"Invalid preview input: {path}")
            info = zipfile.ZipInfo(name)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            with output.open(info, "w") as target, path.open("rb") as source:
                shutil.copyfileobj(source, target, 1024 * 1024)
    with zipfile.ZipFile(destination) as check:
        if check.testzip() is not None:
            raise ValueError(f"Archive verification failed for {destination}")
        if sorted(check.namelist()) != sorted(members):
            raise ValueError("Unexpected archive file set")
        for name, path in members.items():
            with path.open("rb") as original, check.open(name) as packed:
                if hashlib.file_digest(original, "sha256").digest() != hashlib.file_digest(packed, "sha256").digest():
                    raise ValueError(f"Archive input mismatch: {name}")


def package(export, runtime_notices, output):
    generated = ElementTree.parse(ROOT / "modules/mono/SdkPackageVersions.props").findtext(".//RebotPackageVersion")
    if generated != VERSION:
        raise ValueError("Relay SDK pin and built SDK version disagree")
    if not VERSION or "-dev." not in VERSION:
        raise ValueError("Only local development versions are accepted")
    for name in ("Relay.exe", "Relay.pck", "Relay.console.exe"):
        if not (export / name).is_file():
            raise FileNotFoundError(name)
    if not any(export.rglob("Relay.dll")) or any(export.rglob("GodotSharpEditor.dll")):
        raise ValueError("Managed player dependency check failed")
    output.mkdir(parents=True, exist_ok=False)
    licenses = {
        name: ROOT / name
        for name in (
            "LICENSE.txt",
            "COPYRIGHT.txt",
            "AUTHORS.md",
            "THIRD_PARTY_LICENSES.md",
            "THIRD_PARTY_NOTICES.txt",
            "REBOT_THIRD_PARTY_LICENSES.md",
        )
    }
    sources = (
        subprocess
        .check_output(
            ["git", "ls-files", "-z", "--", "examples/relay", "REBOT_*.md", "README.md", "misc/logo"], cwd=ROOT
        )
        .decode()
        .split("\0")
    )
    editor = {name: ROOT / name for name in sources if name}
    editor.update(licenses)
    # Carry the Windows template separately; never bundle the local editor data directory.
    templates = dict(licenses)
    for target in ("editor", "template_release"):
        for ending in ("exe", "console.exe"):
            name = f"godot.windows.{target}.x86_64.mono.{ending}"
            editor["bin/" + name] = BIN / name
            if target == "template_release":
                templates["bin/" + name] = BIN / name
    for path in relative_files(BIN / "GodotSharp"):
        if path.suffix in (".dll", ".exe", ".xml", ".json"):
            editor[path.relative_to(ROOT).as_posix()] = path
    feed = BIN / "GodotSharp/Tools/nupkgs"
    sdk = dict(licenses)
    for identity in PACKAGES:
        path = feed / f"{identity}.{VERSION}.nupkg"
        with zipfile.ZipFile(path) as package_file:
            spec = ElementTree.fromstring(package_file.read(f"{identity}.nuspec"))
            if spec.findtext(".//{*}id") != identity or spec.findtext(".//{*}version") != VERSION:
                raise ValueError(f"Unexpected package metadata in {path}")
            for name in ("README.md", "LICENSE.txt"):
                package_file.getinfo(name)
        sdk[path.name] = path
        editor[path.relative_to(ROOT).as_posix()] = path
    game = dict(licenses)
    for path in relative_files(export):
        if path.suffix.lower() in (".exe", ".pck", ".dll", ".json", ".dat", ".bin", ".xml"):
            game[path.relative_to(export).as_posix()] = path
        elif path.suffix.lower() != ".pdb":
            raise ValueError(f"Review unexpected export file before bundling: {path}")
    for name in ("LICENSE.TXT", "THIRD-PARTY-NOTICES.TXT"):
        game["dotnet-notices/" + name] = runtime_notices / name
    for title, members in (("SDK", sdk), ("Relay-win64", game), ("Runtime-win64", templates), ("Editor-win64", editor)):
        archive(output / f"Rebot-{title}-{VERSION}.zip", members)
    with (output / "SHA256SUMS.txt").open("x", encoding="utf-8", newline="\n") as manifest:
        for path in sorted(output.glob("*.zip")):
            digest = hashlib.sha256()
            with path.open("rb") as stream:
                for block in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(block)
            manifest.write(f"{digest.hexdigest()}  {path.name}\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path, help="Verified Relay Windows export directory")
    parser.add_argument(
        "runtime_notices", type=Path, help="Matching Microsoft.NETCore.App.Runtime.win-x64 NuGet directory"
    )
    parser.add_argument("destination", type=Path, help="New private staging directory")
    args = parser.parse_args()
    package(args.export.resolve(strict=True), args.runtime_notices.resolve(strict=True), args.destination)
