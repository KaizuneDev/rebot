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


MANAGED_NOTICES = {
    "jetbrains.lifetimes/2024.3.0/THIRD-PARTY-NOTICES.TXT": "f71aa1af8eba69cc194a93a4ebc3e574b16877068fa1d28d4e3651145d436a67",
    "jetbrains.rdframework/2024.3.0/THIRD-PARTY-NOTICES.TXT": "f71aa1af8eba69cc194a93a4ebc3e574b16877068fa1d28d4e3651145d436a67",
    "microsoft.codeanalysis.common/4.11.0/ThirdPartyNotices.rtf": "ef4678850e7e3aaf9297f07e5c4060d477854e545ccf8e2ef8452d65a7b2efaf",
    "microsoft.codeanalysis.csharp/4.11.0/ThirdPartyNotices.rtf": "ef4678850e7e3aaf9297f07e5c4060d477854e545ccf8e2ef8452d65a7b2efaf",
    "microsoft.visualstudio.solutionpersistence/1.0.52/NOTICE": "2d56342544395b1cc4bb98192a439031362265125a68b8062942383b8df4309a",
    "newtonsoft.json/13.0.1/LICENSE.md": "b98a397897ff55f76cddc380041507a95a896b2946e0188703bf0496793d6516",
}


def restricted_editor_file(name: str) -> bool:
    # The optional Visual Studio automation bridge alone uses these interop
    # assemblies. The package EULAs do not provide a general redistribution grant.
    return name.casefold().startswith("godottools.openvisualstudio.") or name.casefold() in {
        "envdte.dll",
        "microsoft.visualstudio.interop.dll",
    }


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


def package(export, runtime_notices, output, tools_cache):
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
    for key, expected in MANAGED_NOTICES.items():
        original = tools_cache / key
        if original.is_symlink() or hashlib.sha256(original.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Review changed notice before packaging: {key}")
        editor["managed-notices/" + key] = original
    # Carry the Windows template separately; never bundle the local editor data directory.
    templates = dict(licenses)
    for target in ("editor", "template_release"):
        for ending in ("exe", "console.exe"):
            name = f"godot.windows.{target}.x86_64.mono.{ending}"
            editor["bin/" + name] = BIN / name
            if target == "template_release":
                templates["bin/" + name] = BIN / name
    for path in relative_files(BIN / "GodotSharp"):
        if restricted_editor_file(path.name):
            continue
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
    parser.add_argument("--tools-cache", type=Path, default=Path.home() / ".nuget/packages")
    args = parser.parse_args()
    package(
        args.export.resolve(strict=True), args.runtime_notices.resolve(strict=True), args.destination, args.tools_cache
    )
