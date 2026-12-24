"""Independent process per physics engine. No edits to project.godot in the checkout."""

import argparse
import json
import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def run(editor, backend):
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as directory:
        project = Path(directory)
        shutil.copyfile(HERE / "physics_parity.gd", project / "check.gd")
        (project / "project.godot").write_text(
            'config_version=5\n[application]\nconfig/name="Parity"\n[physics]\n'
            f'3d/physics_engine="{backend}"\ncommon/physics_ticks_per_second=60\n',
            encoding="utf-8",
        )
        result = subprocess.run(
            [
                editor,
                "--headless",
                "--verbose",
                "--fixed-fps",
                "60",
                "--quit-after",
                "201",
                "--path",
                project,
                "--script",
                "res://check.gd",
            ],
            cwd=project,
            text=True,
            encoding="utf-8",
            errors="replace",
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            timeout=150,
        )
        reports = [
            json.loads(line.removeprefix("REBOT_PARITY "))
            for line in result.stdout.splitlines()
            if line.startswith("REBOT_PARITY ")
        ]
        if result.returncode or len(reports) != 1 or "ERROR:" in result.stdout or "fallback" in result.stdout.lower():
            raise RuntimeError(result.stdout[-3500:])
        r = reports[0]
        print(json.dumps(r), flush=True)
        if not (
            r["ticks"] == 180
            and r["backend"] == backend
            and r["entered"] == r["exited"] == 1
            and r["contacts"] >= 1
            and r["ray"]
            and r["mask"]
            and r["floor"]
            and r["moved"]
            and r["server_sync"]
            and 0.35 < r["motion_fraction"] < 0.48
            and 0.32 <= r["rest_y"] <= 0.46
            and r["lowest_y"] > 0.2
        ):
            raise RuntimeError(f"{backend} outside parity envelope: {r}")
        return r


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("editor", type=Path)
    editor = parser.parse_args().editor.resolve(strict=True)
    pair = [run(editor, name) for name in ("Jolt Physics", "GodotPhysics3D")]
    if abs(pair[0]["rest_y"] - pair[1]["rest_y"]) > 0.06:
        raise SystemExit("Resting-height divergence > 6 cm")
    print("REBOT_PARITY_OK backends=2")
