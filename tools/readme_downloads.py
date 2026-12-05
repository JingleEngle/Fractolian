#!/usr/bin/env python3
"""Rewrite the download links in README.md from the packages in builds/.

The version in plugin.json is listed as the latest and must have all three
packages. Every other version found in builds/ is listed as an earlier one.
Only the lines between the downloads:start and downloads:end markers change.
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BASE = "https://raw.githubusercontent.com/JingleEngle/Fractolian/main/builds"
START = "<!-- downloads:start -->"
END = "<!-- downloads:end -->"
PLATFORMS = [
    ("win-x64", "Windows"),
    ("mac-arm64", "Mac with Apple Silicon (M1 or newer)"),
    ("mac-x64", "Mac with an Intel processor"),
]
PACKAGE = re.compile(r"^Fractolian-(\d+(?:\.\d+)*)-(win-x64|mac-arm64|mac-x64)\.vcvplugin$")


def link(version, platform, label):
    return f"[{label}]({BASE}/Fractolian-{version}-{platform}.vcvplugin)"


def main():
    latest = json.loads((ROOT / "plugin.json").read_text(encoding="utf-8"))["version"]
    found = {}
    for path in (ROOT / "builds").iterdir():
        match = PACKAGE.match(path.name)
        if match:
            found.setdefault(match.group(1), set()).add(match.group(2))
    missing = [p for p, _ in PLATFORMS if p not in found.get(latest, set())]
    if missing:
        sys.exit(f"builds/ has no {latest} package for: {', '.join(missing)}")

    lines = [f"Latest version: **{latest}**", ""]
    lines += [f"- {link(latest, p, label)}" for p, label in PLATFORMS]
    earlier = sorted(
        (v for v in found if v != latest),
        key=lambda v: tuple(int(n) for n in v.split(".")),
        reverse=True,
    )
    if earlier:
        lines += ["", "Earlier versions, in case you need to go back:", ""]
        for version in earlier:
            links = [link(version, p, label) for p, label in PLATFORMS if p in found[version]]
            lines.append(f"- {version}: {', '.join(links)}")

    readme = ROOT / "README.md"
    text = readme.read_text(encoding="utf-8")
    if text.count(START) != 1 or text.count(END) != 1:
        sys.exit("README.md needs exactly one downloads:start and one downloads:end marker")
    head, rest = text.split(START)
    tail = rest.split(END)[1]
    readme.write_text(f"{head}{START}\n" + "\n".join(lines) + f"\n{END}{tail}", encoding="utf-8")


if __name__ == "__main__":
    main()
