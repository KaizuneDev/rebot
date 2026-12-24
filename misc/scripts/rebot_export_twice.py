"""Export one project twice from isolated copies and compare the player bytes.

Each export restores the project with its own NuGet package root, imports
assets and runs the editor's "Windows Desktop" preset, so the comparison
covers the managed build, the package feed hash recorded in deps.json and the
scene repack in the .pck. Writes a JSON report and exits 1 on any difference.

    python misc/scripts/rebot_export_twice.py <editor.console.exe> examples/relay out.json
"""

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def export(editor: Path, source: Path, destination: Path, packages: Path) -> dict[str, str]:
    env = dict(os.environ, NUGET_PACKAGES=str(packages), DOTNET_CLI_TELEMETRY_OPTOUT="1")
    # Two levels below the repository root, where the project's NuGet.Config expects the feed.
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as temp:
        project = Path(temp)
        shutil.copytree(source, project, dirs_exist_ok=True, ignore=shutil.ignore_patterns(".godot"))
        subprocess.run(["dotnet", "build", "--verbosity", "quiet"], cwd=project, env=env, check=True)
        subprocess.run([editor, "--headless", "--path", project, "--import"], env=env, check=True, timeout=600)
        destination.mkdir(parents=True)
        subprocess.run(
            [editor, "--headless", "--path", project, "--export-release", "Windows Desktop", destination / "Relay.exe"],
            env=env,
            check=True,
            timeout=900,
        )
    digests = {}
    for path in sorted(destination.rglob("*")):
        if path.is_file():
            digests[path.relative_to(destination).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
    return digests


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("editor", type=Path)
    parser.add_argument("project", type=Path)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as temp:
        base = Path(temp)
        runs = [
            export(
                args.editor.resolve(strict=True),
                args.project.resolve(strict=True),
                base / f"player-{tag}",
                base / f"packages-{tag}",
            )
            for tag in ("A", "B")
        ]
    names = sorted(set(runs[0]) | set(runs[1]))
    differences = [name for name in names if runs[0].get(name) != runs[1].get(name)]
    report = {
        "editor": str(args.editor),
        "project": str(args.project),
        "members": len(names),
        "identical": len(names) - len(differences),
        "differences": {name: [runs[0].get(name), runs[1].get(name)] for name in differences},
    }
    args.report.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"REBOT_EXPORT_TWICE members={len(names)} differences={len(differences)}")
    for name in differences:
        print("  ", name)
    sys.exit(1 if differences else 0)


if __name__ == "__main__":
    main()
