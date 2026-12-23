"""Exercise Rebot with the built editor, in an isolated throwaway project."""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent


def check(editor: Path, work: Path) -> None:
    project = work / "game"
    plugin = project / "addons" / "check"
    plugin.mkdir(parents=True)
    shutil.copyfile(FIXTURES / "check_editor.gd", plugin / "check_editor.gd")
    (plugin / "plugin.cfg").write_text(
        '[plugin]\nname="Rebot Test"\ndescription=""\nauthor="Rebot"\nversion="1"\nscript="check_editor.gd"\n',
        encoding="utf-8",
    )
    (project / "project.godot").write_text(
        'config_version=5\n[application]\nconfig/name="RebotCheck"\n'
        '[editor_plugins]\nenabled=PackedStringArray("res://addons/check/plugin.cfg")\n',
        encoding="utf-8",
    )
    env = os.environ.copy()
    env.update(
        DOTNET_CLI_HOME=str(work / "home"),
        DOTNET_CLI_TELEMETRY_OPTOUT="1",
        DOTNET_NOLOGO="1",
        NUGET_PACKAGES=str(work / "packages"),
    )

    def run(*args: str, marker: str = "") -> None:
        result = subprocess.run(
            args,
            cwd=project,
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=120,
        )
        print(result.stdout)
        result.check_returncode()
        if marker not in result.stdout or "ERROR:" in result.stdout:
            raise RuntimeError(f"Failed check: {marker}")

    run(str(editor), "--headless", "--editor", "--quit-after", "180", marker="REBOT: language checks passed")
    if not (project / "RebotCheck.csproj").is_file():
        raise RuntimeError("The C# editor failed to generate a project")


if __name__ == "__main__":
    binary = Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory(dir=binary.parent) as directory:
        check(binary, Path(directory))
