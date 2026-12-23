"""Run real scene tests against three servers. Require solver evidence, not a settings string."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
PX = "PhysX 5 (Experimental)"


def exercise(editor, backend, fixture):
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as temp:
        folder = Path(temp)
        shutil.copyfile(fixture, folder / "scene.gd")
        (folder / "project.godot").write_text(
            f'config_version=5\n[physics]\n3d/physics_engine="{backend}"\ncommon/physics_ticks_per_second=60\n',
            encoding="utf-8",
        )
        run = subprocess.run(
            [editor, "--headless", "--path", temp, "--fixed-fps", "60", "--quit-after", "600", "--script", "res://scene.gd"],
            env=dict(os.environ, REBOT_PHYSX_TRACE="1"), capture_output=True, timeout=90, text=True, encoding="utf-8",
            errors="replace",
        )
        output = run.stdout + run.stderr
        print(backend, fixture.name, output[-1800:], flush=True)
        if run.returncode or any(term in output for term in ("ERROR:", "WARNING:", "fallback", "PxError", "invalid parameter")):
            raise RuntimeError("Scene failed or backend fell back")
        reports = re.findall(r"REBOT_PHYSX actors=(\d+) steps=(\d+) contacts=(\d+) joints=(\d+) cooked=(\d+)", output)
        if backend == PX and not any(int(s) > 60 and int(c) > 0 for a, s, c, j, k in reports):
            raise RuntimeError("No PhysX contact evidence")
        if fixture.name == "physics_parity.gd":
            report = json.loads(next(line[13:] for line in output.splitlines() if line.startswith("REBOT_PARITY ")))
            if not (report["contacts"] and report["entered"] == report["exited"] == 1 and report["backend"] == backend
                    and 0.35 < report["motion_fraction"] < 0.48 and 0.32 < report["rest_y"] < 0.46 and report["ticks"] == 180
                    and all(report[k] for k in ["sleep", "mask", "ray", "moved", "floor", "server_sync"])):
                raise RuntimeError(report)
        else:
            if output.count("REBOT_MATRIX round=") != 2 or "REBOT_MATRIX_DONE" not in output:
                raise RuntimeError("Incomplete scene reload")
            if backend == PX and not any(int(j) > 0 and int(k) >= 2 and int(s) > 100 for a, s, c, j, k in reports):
                raise RuntimeError("No pinned/cooked PhysX actor evidence")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("editor", type=Path)
    args = cli.parse_args()
    for name in (PX, "GodotPhysics3D", "Jolt Physics"):
        for scene in (ROOT / "modules/mono/tests/rebot/physics_parity.gd", Path(__file__).with_name("server_scene.gd")):
            exercise(args.editor.resolve(strict=True), name, scene)
    print("REBOT_PHYSX_OK backends=3 scenes=6")
