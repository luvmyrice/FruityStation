#!/usr/bin/env python3
"""Puts the project's version into the app's param.json: 0.7.0-beta becomes 01.007.000. The PS5 and ProsperoStore compare
that number to find updates, so every release needs a higher one."""
import json, pathlib, re
HERE = pathlib.Path(__file__).resolve().parent
def content_version(v):
    a, b, c = map(int, re.match(r"(\d+)\.(\d+)\.(\d+)", v).groups())
    return f"{a + 1:02d}.{b:03d}.{c:03d}"
if __name__ == "__main__":
    p = HERE / "shell/FAKE20260/sce_sys/param.json"; d = json.loads(p.read_text()); d["contentVersion"] = content_version((HERE.parent / "VERSION").read_text())
    p.write_text(json.dumps(d, indent=2) + "\n"); print("contentVersion", d["contentVersion"])
