"""Run real scene tests against three servers. Require solver evidence, not a settings string."""

import argparse
import json
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PX = "PhysX 5 (Experimental)"


def exercise(editor, backend, fixture, hz=60):
    with tempfile.TemporaryDirectory(dir=ROOT / "bin") as temp:
        folder = Path(temp)
        shutil.copyfile(fixture, folder / "scene.gd")
        (folder / "project.godot").write_text(
            f'config_version=5\n[physics]\n3d/physics_engine="{backend}"\ncommon/physics_ticks_per_second={hz}\n',
            encoding="utf-8",
        )
        run = subprocess.run(
            [
                editor,
                "--headless",
                "--path",
                temp,
                "--fixed-fps",
                str(hz),
                "--quit-after",
                "600",
                "--script",
                "res://scene.gd",
            ],
            env=dict(os.environ, REBOT_PHYSX_TRACE="1"),
            capture_output=True,
            timeout=90,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        output = run.stdout + run.stderr
        print(backend, fixture.name, output[-1800:], flush=True)
        recovery = fixture.name == "space_recovery.gd"
        warnings = [line for line in output.splitlines() if "WARNING:" in line]
        if recovery:
            if (
                len(warnings) != 2
                or not all(
                    any(msg in line for line in warnings)
                    for msg in ("Unsupported PhysX collider", "using GodotPhysics3D for this space")
                )
                or "REBOT_RECOVERED" not in output
            ):
                raise RuntimeError("Expected a diagnosed fallback and restoration")
        if (
            run.returncode
            or (warnings and not recovery)
            or any(term in output for term in ("ERROR:", "fallback", "PxError", "invalid parameter"))
        ):
            raise RuntimeError("Scene failed or backend fell back")
        reports = re.findall(r"REBOT_PHYSX actors=(\d+) steps=(\d+) contacts=(\d+) joints=(\d+) cooked=(\d+)", output)
        if fixture.name == "link_roundtrip.gd":
            required = (
                "REBOT_LINK type=PxDistanceJoint",
                "REBOT_LINK type=PxFixedJoint",
                "REBOT_LINK_OK breaks=2",
                "REBOT_PHYSX_DEVICE active=CPU gpu_compiled=false",
            )
            if not all(item in output for item in required) or not re.search(
                r"REBOT_FRAME solve_us=\d+ awake=1 sleeping=0 anchors=1", output
            ):
                raise RuntimeError("Missing native links, debugger samples or break events")
            return
        if fixture.name == "joint_load.gd":
            if output.count("REBOT_LOAD ") != 5 or "REBOT_LOAD_OK joints=5" not in output:
                raise RuntimeError("A joint did not report its load, break once and recover")
            return
        if fixture.name == "joint_break.gd":
            if (
                "REBOT_BREAK_OK" not in output
                or "REBOT_JOINT type=PxSphericalJoint" not in output
                or "REBOT_JOINT type=PxRevoluteJoint" not in output
            ):
                raise RuntimeError("Inherited joints did not break or recover natively")
            return
        if fixture.name == "stepping.gd":
            if "REBOT_STEPPING_OK" not in output or not re.search(r"REBOT_STEPPING tick=\d+ last_step=0\.0083", output):
                raise RuntimeError("Solver hold, single step or speed control failed")
            return
        if fixture.name == "gear_link.gd":
            # Both couplings must be native SDK joints driven by a native revolute motor.
            required = (
                "REBOT_LINK type=PxGearJoint",
                "REBOT_LINK type=PxRackAndPinionJoint",
                "REBOT_JOINT type=PxPrismaticJoint",
                "REBOT_GEAR omega_a=",
                "REBOT_RACK omega=",
                "REBOT_COUPLING_OK",
            )
            if not all(item in output for item in required) or output.count("REBOT_JOINT type=PxRevoluteJoint") < 3:
                raise RuntimeError("Missing native gear or rack-and-pinion evidence")
            return
        if fixture.name == "drive_roundtrip.gd":
            # The coincident colliders have connected-body collision disabled.
            if (
                "REBOT_DRIVE first=" not in output
                or output.count("REBOT_JOINT type=PxD6Joint") < 3
                or not any(int(s) >= 90 and int(j) == 1 for a, s, c, j, k in reports)
                or any(int(c) != 0 for a, s, c, j, k in reports)
            ):
                raise RuntimeError("Native drive, collision suppression or live rebuild missing")
            return
        if backend == PX and not any(int(s) > 60 and int(c) > 0 for a, s, c, j, k in reports):
            raise RuntimeError("No PhysX contact evidence")
        if recovery:
            return
        if fixture.name == "pair_filter.gd":
            if "REBOT_FILTER ticks=240 trigger=2/2" not in output:
                raise RuntimeError("Runtime pair filtering did not restore contacts and trigger events")
        elif fixture.name == "ccd_stress.gd":
            stats = json.loads(next(line[10:] for line in output.splitlines() if line.startswith("REBOT_CCD ")))
            if (
                stats["hz"] != hz
                or stats["shots"] != 128
                or stats["contacted"] != 128
                or stats["invalid"]
                or stats["tunneled"]
            ):
                raise RuntimeError(stats)
        elif fixture.name == "parity_extended.gd":
            expected = [
                "REBOT_EXTENDED ticks=185",
                "m=2.0 center=(0.1, 0.0, 0.0) moments=(2.0, 3.0, 4.0)",
                "m=3.0 center=(0.1, 0.0, 0.0) moments=(4.0, 5.0, 6.0)",
            ]
            for kind in ("Fixed", "Spherical", "Prismatic", "Revolute", "D6"):
                expected.append(f"REBOT_JOINT type=Px{kind}Joint")
            if not all(item in output for item in expected) or not any(int(j) == 6 for a, s, c, j, k in reports):
                raise RuntimeError("Missing native joint or mass property evidence")
        elif fixture.name == "physics_parity.gd":
            report = json.loads(next(line[13:] for line in output.splitlines() if line.startswith("REBOT_PARITY ")))
            if not (
                report["contacts"]
                and report["entered"] == report["exited"] == 1
                and report["backend"] == backend
                and 0.35 < report["motion_fraction"] < 0.48
                and 0.32 < report["rest_y"] < 0.46
                and report["ticks"] == 180
                and all(report[k] for k in ["sleep", "mask", "ray", "moved", "floor", "server_sync"])
            ):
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
        for scene in (
            ROOT / "modules/mono/tests/rebot/physics_parity.gd",
            Path(__file__).with_name("server_scene.gd"),
            Path(__file__).with_name("pair_filter.gd"),
        ):
            exercise(args.editor.resolve(strict=True), name, scene)
    for fixture in (
        "parity_extended.gd",
        "space_recovery.gd",
        "drive_roundtrip.gd",
        "link_roundtrip.gd",
        "gear_link.gd",
        "stepping.gd",
        "joint_break.gd",
    ):
        exercise(args.editor.resolve(), PX, Path(__file__).with_name(fixture))
    # GodotPhysics3D does not report joint loads, so break limits have no effect there.
    for name in (PX, "Jolt Physics"):
        exercise(args.editor.resolve(), name, Path(__file__).with_name("joint_load.gd"))
    for rate in (30, 60, 120):
        exercise(args.editor.resolve(), PX, Path(__file__).with_name("ccd_stress.gd"), rate)
    print("REBOT_PHYSX_OK backends=3 scenes=20")
