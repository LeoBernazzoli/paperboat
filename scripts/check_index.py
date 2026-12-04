#!/usr/bin/env python3
"""usage: scripts/check_index.py <index folder> [--base <git rev>] : the checks a Paperboat index's CI runs (pb#256)

Each add-on's pinned git source must still be what its tag points at (a tag gone or moved fails: the install
would be refused). With --base (the index is a git repository, e.g. a PR's base), a packages/<name>/<version>.toml
that already existed at that revision must be unchanged: a published version is never rewritten, add a new one.
That `paperboat index add` reads the index cleanly is checked by the CI itself. Exits 1 on any failure.
"""

import subprocess
import sys
import tomllib
from pathlib import Path

from check_toolkits import tag_commits


def pins(root: Path) -> list[str]:
    bad, tags = [], {}
    for f in sorted(root.glob("packages/*/*.toml")):
        for a in tomllib.loads(f.read_text()).get("addon", []):
            s = a.get("source", {})
            if not isinstance(s, dict) or not {"git", "tag", "commit"} <= s.keys():
                continue
            if s["git"] not in tags:
                tags[s["git"]] = tag_commits(s["git"])
            have = tags[s["git"]].get(s["tag"])
            if have != s["commit"]:
                now = have[:12] if have else "gone"
                bad.append(f"{f.relative_to(root)}: {a.get('name')} {s['tag']} is {now}, pinned {s['commit'][:12]}")
    return bad


def rewritten(root: Path, base: str) -> list[str]:
    out = subprocess.run(["git", "-C", str(root), "diff", "--name-status", "--no-renames", base, "HEAD", "--", "packages"],
                         check=True, capture_output=True, text=True).stdout
    return [f"{path} is published: add a new version instead of changing it"
            for status, path in (line.split("\t", 1) for line in out.splitlines()) if status != "A"]


def main(argv: list[str]) -> int:
    if len(argv) not in (1, 3) or (len(argv) == 3 and argv[1] != "--base"):
        print(__doc__.splitlines()[0], file=sys.stderr)
        return 2
    root = Path(argv[0])
    bad = pins(root) + (rewritten(root, argv[2]) if len(argv) == 3 else [])
    print(*bad, sep="\n", file=sys.stderr) if bad else print("index ok")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
