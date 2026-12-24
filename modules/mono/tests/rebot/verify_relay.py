"""Check the real Relay editor dock, scene and optional Windows export in isolation."""

import argparse
import json
import os
import re
import shutil
import subprocess
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def run(directory, *args, marker=None):
    started = time.perf_counter()
    proc = subprocess.run(
        args,
        cwd=directory,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=360,
        encoding="utf-8",
        errors="replace",
    )
    elapsed = time.perf_counter() - started
    print(f"{Path(args[0]).name} {args[1]}: {elapsed:.2f} s", flush=True)
    if marker == "REBOT_RUNTIME_OK" and os.environ.get("REBOT_PHYSX_TRACE") == "1":
        if "REBOT_BODY_OK" not in proc.stdout or not re.search(
            r"REBOT_PHYSX actors=\d+ steps=\d+ contacts=[1-9]", proc.stdout
        ):
            raise RuntimeError(f"Missing native PhysX contacts: {proc.stdout[-2000:]}")
    if proc.returncode or "ERROR:" in proc.stdout or (marker and marker not in proc.stdout):
        print(proc.stdout[-6000:])
        raise RuntimeError(f"Failed {args}; return code {proc.returncode}; expected {marker}")
    for line in proc.stdout.splitlines():
        if "REBOT_" in line or "WARNING:" in line:
            print(line, flush=True)


def verify_shots(directory, executable):
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as tmp:
        out = Path(tmp) / "shot test"
        run(
            directory,
            executable,
            "--rendering-method",
            "forward_plus",
            "--rendering-driver",
            "vulkan",
            "--resolution",
            "1280x720",
            "--audio-driver",
            "Dummy",
            "--quit-after",
            "100",
            "--",
            f"--render-dir={out}",
            "--shot=47:48:cuts",
            "--shot=47:48:wide",
            "--shot=47:48:detail",
            "--shot=47:48:cuts",
            marker="REBOT_SHOTS_OK",
        )
        record = json.loads((out / "complete.json").read_text(encoding="utf-8"))
        if (record["fps"], record["frames"], record["width"], record["height"]) != (24, 8, 1280, 720):
            raise RuntimeError("Unexpected shot manifest")
        for frame, reference in [(47, "001-wide"), (48, "002-detail")]:
            frames = {p.parent.name: p.read_bytes() for p in out.glob(f"*/{frame:06}.png")}
            if frames["000-cuts"] != frames[reference] or frames["000-cuts"] != frames["003-cuts"]:
                raise RuntimeError(f"Non-repeatable image or incorrect camera at frame {frame}")
            if frames["001-wide"] == frames["002-detail"]:
                raise RuntimeError("Camera override had no effect")
        print("REBOT_CUT_OK wide=47 detail=48 repeat=byte-identical", flush=True)


def verify_visibility(directory, executable, vulkan):
    args = ("--fixed-fps", "60", "--quit-after", "110", "--", "--verify-lab")
    run(directory, executable, "--headless", *args, marker="REBOT_LAB_OK path=cpu")
    if vulkan:
        verify_shots(directory, executable)
        run(
            directory,
            executable,
            "--rendering-method",
            "forward_plus",
            "--rendering-driver",
            "vulkan",
            "--resolution",
            "1280x720",
            "--audio-driver",
            "Dummy",
            *args,
            marker="REBOT_LAB_OK path=gpu",
        )


def verify(editor: Path, destination: Path | None, vulkan=False, physx=False):
    if destination and destination.exists():
        raise FileExistsError("Choose an unused output directory, not a previous export")
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as temp:
        project = Path(temp)
        shutil.copytree(ROOT / "examples/relay", project, dirs_exist_ok=True, ignore=shutil.ignore_patterns(".godot"))
        if physx:
            with (project / "project.godot").open("a", encoding="utf-8") as cfg:
                cfg.write('\n[physics]\n3d/physics_engine="PhysX 5 (Experimental)"\n')
            os.environ["REBOT_PHYSX_TRACE"] = "1"
        run(project, "dotnet", "build", "Relay.csproj", "--verbosity", "quiet")
        run(project, editor, "--headless", "--import")
        run(
            project,
            editor,
            "--headless",
            "--fixed-fps",
            "24",
            "--quit-after",
            "12",
            "--",
            "--verify",
            marker="REBOT_RELAY_OK",
        )
        run(
            project,
            editor,
            "--headless",
            "--fixed-fps",
            "60",
            "--quit-after",
            "100",
            "--",
            "--verify-2d",
            marker="REBOT_2D_OK",
        )
        run(project, editor, "--headless", "--quit-after", "480", "--", "--verify-runtime", marker="REBOT_RUNTIME_OK")
        verify_visibility(project, editor, vulkan)
        if destination:
            destination.mkdir(parents=True)
            run(project, editor, "--headless", "--export-release", "Windows Desktop", destination / "Relay.exe")
            console = destination / "Relay.console.exe"
            if not (destination / "Relay.exe").is_file() or not console.is_file():
                raise RuntimeError("Expected a Windows player and console wrapper")
            run(
                destination,
                console,
                "--headless",
                "--fixed-fps",
                "24",
                "--quit-after",
                "12",
                "--",
                "--verify",
                marker="REBOT_RELAY_OK",
            )
            run(
                destination,
                console,
                "--headless",
                "--fixed-fps",
                "60",
                "--quit-after",
                "100",
                "--",
                "--verify-2d",
                marker="REBOT_2D_OK",
            )
            run(
                destination,
                console,
                "--headless",
                "--quit-after",
                "480",
                "--",
                "--verify-runtime",
                marker="REBOT_RUNTIME_OK",
            )
            verify_visibility(destination, console, vulkan)
        plugin = project / "addons/check"
        plugin.mkdir()
        shutil.copyfile(HERE / "check_relay_editor.gd", plugin / "check.gd")
        (plugin / "plugin.cfg").write_text(
            '[plugin]\nname="Relay QA"\ndescription=""\nauthor="Rebot"\nversion="1"\nscript="check.gd"\n',
            encoding="utf-8",
        )
        config = project / "project.godot"
        config.write_text(
            config.read_text(encoding="utf-8").replace(
                '"res://addons/rebot_timeline/plugin.cfg"',
                '"res://addons/rebot_timeline/plugin.cfg", "res://addons/check/plugin.cfg"',
            ),
            encoding="utf-8",
        )
        if vulkan:
            os.environ["REBOT_TEST_RENDER_UI"] = "1"
        run(
            project,
            editor,
            "--headless",
            "--editor",
            "--quit-after",
            "24000" if vulkan else "200",
            marker="REBOT_EDITOR_OK",
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("editor", type=Path)
    parser.add_argument("--export-to", type=Path)
    parser.add_argument("--vulkan", action="store_true", help="Require GPU visibility readbacks on Forward+ Vulkan")
    parser.add_argument("--graph", type=Path, help="Real debug capture with edges and texture transitions")
    parser.add_argument("--physx", action="store_true", help="Require PhysX in both tested processes")
    options = parser.parse_args()
    if options.graph:
        os.environ["REBOT_TEST_GRAPH"] = str(options.graph.resolve(strict=True))
    os.environ.setdefault("NUGET_PACKAGES", str(ROOT / "bin/m8-relay-cache"))
    verify(
        options.editor.resolve(strict=True),
        options.export_to.resolve() if options.export_to else None,
        options.vulkan,
        options.physx,
    )
