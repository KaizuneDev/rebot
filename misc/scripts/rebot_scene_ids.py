"""Persist a stable `unique_id` on every node of the given text scenes.

Export repacks each scene, and nodes without an id get a fresh random one
(scene/resources/packed_scene.cpp, `_parse_node`), so an unassigned scene makes
every exported `.scn` and therefore the `.pck` differ between two builds of the
same commit. Ids are authored data: this writes them once, deterministically
from the scene path and node path, touching nothing else in the file.

    python misc/scripts/rebot_scene_ids.py assign examples/relay/*.tscn
    python misc/scripts/rebot_scene_ids.py check examples/relay
"""

import argparse
import hashlib
import re
import sys
from pathlib import Path

HEADER = re.compile(r'^\[node (?P<fields>.*)\]\s*$')
FIELD = re.compile(r'(\w+)=("(?:[^"\\]|\\.)*"|[^\s\]]+)')
TRAILING = (" node_paths=", " groups=")


def node_headers(text):
    for number, line in enumerate(text.split("\n")):
        match = HEADER.match(line)
        if match:
            fields = dict(FIELD.findall(match.group("fields")))
            yield number, line, fields


def stable_id(scene, name, parent, taken):
    seed = f"{scene}\n{name}\n{parent}".encode("utf-8")
    value = int.from_bytes(hashlib.sha256(seed).digest()[:4], "big") & 0x7FFFFFFF
    while value == 0 or value in taken:
        value = (value + 1) & 0x7FFFFFFF
    taken.add(value)
    return value


def assign(path, root):
    text = path.read_text(encoding="utf-8")
    newline = "\r\n" if "\r\n" in text else "\n"
    lines = text.split("\n")
    taken = {int(f["unique_id"]) for _, _, f in node_headers(text) if "unique_id" in f}
    added = 0
    for number, line, fields in node_headers(text):
        if "unique_id" in fields:
            continue
        scene = path.resolve().relative_to(root.resolve()).as_posix()
        value = stable_id(scene, fields.get("name", ""), fields.get("parent", ""), taken)
        body = line.rstrip("\r")
        cut = len(body) - 1
        for marker in TRAILING:
            if marker in body:
                cut = min(cut, body.index(marker))
        body = body[:cut] + f" unique_id={value}" + body[cut:]
        lines[number] = body + ("\r" if line.endswith("\r") else "")
        added += 1
    if added:
        path.write_text("\n".join(lines), encoding="utf-8", newline="")
    return added


def missing(path):
    text = path.read_text(encoding="utf-8")
    return [fields.get("name", "?") for _, _, fields in node_headers(text) if "unique_id" not in fields]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["assign", "check"])
    parser.add_argument("paths", nargs="+", type=Path, help="Scenes, or folders searched for *.tscn")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2], help="Repository root the ids are derived from")
    args = parser.parse_args()
    scenes = []
    for item in args.paths:
        scenes += sorted(item.rglob("*.tscn")) if item.is_dir() else [item]
    failures = 0
    for scene in scenes:
        if args.command == "assign":
            added = assign(scene, args.root)
            print(f"REBOT_SCENE_IDS {scene.as_posix()} assigned={added}")
        else:
            names = missing(scene)
            if names:
                failures += len(names)
                print(f"REBOT_SCENE_IDS_MISSING {scene.as_posix()} nodes={names}")
    if args.command == "check":
        print(f"REBOT_SCENE_IDS_CHECK scenes={len(scenes)} missing={failures}")
        sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
