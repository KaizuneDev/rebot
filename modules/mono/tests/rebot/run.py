"""Exercise Rebot with the built editor, in an isolated throwaway project."""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from xml.sax.saxutils import quoteattr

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

    def run(*args: str, marker: str = "", expect_failure: bool = False) -> None:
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
        if expect_failure:
            if result.returncode == 0 or marker not in result.stdout:
                raise RuntimeError(f"Expected {marker} compiler error: {result.stdout}")
            print(f"REBOT: expected rejection with {marker}")
            return
        print(result.stdout)
        result.check_returncode()
        if marker not in result.stdout or "ERROR:" in result.stdout:
            raise RuntimeError(f"Failed check: {marker}")

    run(str(editor), "--headless", "--editor", "--quit-after", "180", marker="REBOT: language checks passed")
    shutil.copyfile(FIXTURES / "game_object.gd", project / "game_object.gd")
    run(str(editor), "--headless", "--script", "res://game_object.gd", marker="REBOT_OBJECT_OK")
    wrapper = FIXTURES.parents[3] / "misc/scripts/rebot_wrap_scene.gd"
    args = (str(editor), "--headless", "--script", str(wrapper), "--", "res://legacy.tscn", "Migrated")
    original = (project / "legacy.tscn").read_bytes()
    run(*args, marker="REBOT_WRAP_OK")
    wrapped = project / "Migrated/wrapper.tscn"
    saved = wrapped.read_bytes()
    run(*args, marker="REBOT_WRAP_REFUSED", expect_failure=True)
    if saved != wrapped.read_bytes() or original != (project / "legacy.tscn").read_bytes():
        raise RuntimeError("Migration overwrote an existing scene")
    csproj = project / "RebotCheck.csproj"
    if 'Sdk="Rebot.SDK/' not in csproj.read_text(encoding="utf-8"):
        raise RuntimeError("Editor generated a project with the wrong SDK family")
    if "<EnableRebotBehaviours>true</EnableRebotBehaviours>" not in csproj.read_text(encoding="utf-8"):
        raise RuntimeError("New C# project did not opt in to the component SDK")

    packages = editor.parent / "GodotSharp" / "Tools" / "nupkgs"
    (project / "NuGet.Config").write_text(
        "<configuration><packageSources><clear/>"
        f'<add key="local" value={quoteattr(str(packages))}/>'
        '<add key="nuget.org" value="https://api.nuget.org/v3/index.json"/>'
        "</packageSources><packageSourceMapping>"
        '<packageSource key="local"><package pattern="Rebot.*"/></packageSource>'
        '<packageSource key="nuget.org"><package pattern="Microsoft.*"/></packageSource>'
        "</packageSourceMapping></configuration>",
        encoding="utf-8",
    )
    # A project without the new property must still own its namespace. The test
    # defines the same type so that an unexpected SDK compile item fails the build.
    generated = csproj.read_text(encoding="utf-8")
    legacy = project / "Existing.cs"
    legacy.write_text("namespace RebotEngine { public class RebotBehaviour {} }", encoding="utf-8")
    csproj.write_text(generated.replace("<EnableRebotBehaviours>true</EnableRebotBehaviours>", ""), encoding="utf-8")
    run("dotnet", "build", "RebotCheck.csproj", "--verbosity", "quiet")
    legacy.unlink()
    csproj.write_text(generated, encoding="utf-8")
    invalid = project / "BadRange.cs"
    invalid.write_text(
        "using RebotEngine; public partial class BadRange : RebotBehaviour { [RebotRange(5, 1)] public float X; }",
        encoding="utf-8",
    )
    run("dotnet", "build", csproj.name, "-v:q", marker="REB0101", expect_failure=True)
    invalid.unlink()
    templates = sorted((FIXTURES.parents[1] / "editor/script_templates/Node").glob("rebot_*.cs"))
    if len(templates) != 10:
        raise RuntimeError("Missing Rebot templates")
    for template in templates:
        name = template.stem.title().replace("_", "")
        source = template.read_text(encoding="utf-8").replace("_CLASS_", name).replace("_BINDINGS_NAMESPACE_", "Godot")
        (project / f"{name}.cs").write_text(source, encoding="utf-8")
    for filename in ("RebotProbe.cs", "RebotCheck.cs"):
        shutil.copyfile(FIXTURES / filename, project / filename)
    (project / "check.tscn").write_text(
        "[gd_scene format=3]\n"
        '[ext_resource type="Script" path="res://RebotCheck.cs" id="1"]\n'
        '[ext_resource type="Script" path="res://RebotProbe.cs" id="2"]\n'
        '[node name="Main" type="Node"]\nscript = ExtResource("1")\n'
        '[node name="Off" type="Node" parent="."]\nscript = ExtResource("2")\nEnabled = false\n'
        "Speed = 8.25\n_lives = 7\nLevel = 4\n",
        encoding="utf-8",
    )
    run("dotnet", "build", "RebotCheck.csproj", "--verbosity", "quiet")
    run(
        str(editor),
        "--headless",
        "--fixed-fps",
        "60",
        "--quit-after",
        "450",
        "res://check.tscn",
        marker="REBOT: lifecycle checks passed",
    )


if __name__ == "__main__":
    binary = Path(sys.argv[1]).resolve(strict=True)
    with tempfile.TemporaryDirectory(dir=binary.parent) as directory:
        check(binary, Path(directory))
