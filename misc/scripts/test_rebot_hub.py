"""Start the Windows Project Hub in disposable portable profiles, never the user's profile."""

import argparse
import json
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

KEY = "_default_project_path"
LEGACY = "filesystem/directories/default_project_path"


def portable(editor, folder):
    folder.mkdir(exist_ok=True)
    (folder / "_sc_").touch()
    for path in [editor, editor.with_name(editor.name.replace(".console.exe", ".exe"))]:
        shutil.copy2(path, folder / path.name)
    shutil.copytree(editor.parent / "GodotSharp", folder / "GodotSharp")
    return folder / editor.name


def check(editor, root):
    index = 0

    def launch(label, expected, config=None, empty=False, previous=None):
        nonlocal index
        index += 1
        profile = previous or root / str(index)
        data = profile / "editor_data"
        if not previous:
            profile.mkdir()
            for file in editor.parent.glob("*.exe"):
                os.link(file, profile / file.name)
            (profile / "_sc_").touch()
            shutil.copytree(editor.parent / "GodotSharp", profile / "GodotSharp", copy_function=os.link)
        if config is not None or empty:
            data.mkdir(exist_ok=True)
        if config is not None:
            content = '[gd_resource type="EditorSettings" format=3]\n\n[resource]\n'
            content += "interface/editor/fonts/main_font_size = 17\n"
            for key, value in config.items():
                content += f"{key} = {json.dumps(value, ensure_ascii=False)}\n"
            (data / "editor_settings-4.9.tres").write_text(content, encoding="utf-8")
        result = subprocess.run(
            [profile / editor.name, "--headless", "--project-manager", "--quit-after", "5"],
            cwd=profile,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            encoding="utf-8",
            errors="replace",
            timeout=90,
        )
        if result.returncode or "ERROR:" in result.stdout or "<null>" in result.stdout:
            raise RuntimeError(f"{label}: {result.stdout}")
        persisted = (data / "editor_settings-4.9.tres").read_text(encoding="utf-8")
        match = re.search(r'^_default_project_path = (".*")$', persisted, re.MULTILINE)
        target = expected or data / "Rebot/Projects"
        if not match or Path(json.loads(match[1])) != target or not target.is_dir():
            raise RuntimeError(f"{label}: wrong location: {match}, wanted {target}")
        if config is not None and "interface/editor/fonts/main_font_size = 17" not in persisted:
            raise RuntimeError("Unrelated preference was lost")
        if list(target.glob(".rebot-check-*")):
            raise RuntimeError("Write test leaked temporary data")
        print(f"PASS: {label}", flush=True)
        return profile

    first = launch("no profile", None)
    launch("empty configuration directory", None, empty=True)
    launch("restart", None, previous=first)
    launch("existing profile missing key", None, {})
    launch("null path", None, {KEY: None})
    launch("wrong type", None, {KEY: 12})
    launch("invalid relative path", None, {KEY: "<null>"})
    launch("invalid name", None, {KEY: str(root / "bad?name")})
    collision = root / "not a directory"
    collision.write_text("not disposable", encoding="utf-8")
    launch("existing file", None, {KEY: str(collision)})
    if collision.read_text(encoding="utf-8") != "not disposable":
        raise RuntimeError("Existing data modified")
    chosen = root / "Nuovi progetti" / "Città 東京"
    profile = launch("create Unicode path with spaces", chosen, {KEY: str(chosen)})
    launch("existing configured path", chosen, previous=profile)
    changed = root / "new projects"
    launch("changed location", changed, {KEY: str(changed)}, previous=profile)
    launch("changed location after restart", changed, previous=profile)
    launch("legacy path migration", chosen, {LEGACY: str(chosen)})
    launch("current path wins", chosen, {LEGACY: str(changed), KEY: str(chosen)})

    def recovery_profile(name):
        folder = root / name
        folder.mkdir()
        for file in editor.parent.glob("*.exe"):
            os.link(file, folder / file.name)
        (folder / "_sc_").touch()
        shutil.copytree(editor.parent / "GodotSharp", folder / "GodotSharp", copy_function=os.link)
        data = folder / "editor_data"
        data.mkdir()
        return folder, data

    def recover(folder):
        result = subprocess.run(
            [folder / editor.name, "--headless", "--project-manager", "--quit-after", "5"],
            cwd=folder,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            encoding="utf-8",
            errors="replace",
            timeout=90,
        )
        if (
            result.returncode
            or "<null>" in result.stdout
            or 'setting "_default_project_path" does not exist' in result.stdout
        ):
            raise RuntimeError(result.stdout)
        return result.stdout

    blocked, data = recovery_profile("unavailable")
    for name in ("Rebot", "Projects"):
        (data / name).write_text("keep", encoding="utf-8")
    diagnostic = recover(blocked)
    if "ERROR:" in diagnostic or any((data / name).read_text() != "keep" for name in ("Rebot", "Projects")):
        raise RuntimeError(f"Hub did not tolerate unavailable storage: {diagnostic}")
    print("PASS: no available directory; no files replaced", flush=True)

    broken, data = recovery_profile("broken")
    original = b'[gd_resource type="EditorSettings" format=3]\n[resource]\n_default_project_path = ['
    settings = data / "editor_settings-4.9.tres"
    settings.write_bytes(original)
    diagnostic = recover(broken)
    if not any(f.read_bytes() == original for f in data.glob(settings.name + ".recovery-*")):
        raise RuntimeError(f"No intact backup of damaged profile: {diagnostic}")
    print("PASS: damaged settings backed up", flush=True)
    launch("restart after damaged settings", None, previous=broken)
    if os.name == "nt":
        protected = root / "read only"
        protected.mkdir()
        account = subprocess.check_output(["whoami"], text=True).strip()
        subprocess.run(["icacls", protected, "/deny", f"{account}:(WD,AD)"], check=True)
        try:
            launch("read-only ACL fallback", None, {KEY: str(protected)})
        finally:
            subprocess.run(["icacls", protected, "/remove:d", account], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("editor", type=Path)
    args = parser.parse_args()
    binary = args.editor.resolve(strict=True)
    with tempfile.TemporaryDirectory(dir=binary.parent) as temporary:
        root = Path(temporary)
        check(portable(binary, root / "source"), root)
