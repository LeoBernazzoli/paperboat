#!/usr/bin/env python3
"""usage: scripts/check_index.py <index folder> [--base <git rev>] [--platform <indexes.toml>] : the checks a Paperboat
index's CI runs (pb#256)

Each add-on's pinned git source must still be what its tag points at (a tag gone or moved fails: the install
would be refused). With --base (the index is a git repository, e.g. a PR's base), a packages/<name>/<version>.toml
that already existed at that revision must be unchanged: a published version is never rewritten, add a new one.
With --platform (a paperboat release's indexes.toml), an index.toml that declares a [signing] key must find that same
key recorded for it there: a Paperboat without it refuses the index, so the key ships in a release first.
That `paperboat index add` reads the index cleanly is checked by the CI itself. Exits 1 on any failure.
"""

import re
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


# One Ed25519 key, its .pub comment allowed (printable, one line) and dropped: as paperboat reads it (kSshEd25519).
KEY = re.compile(r"(ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI[A-Za-z0-9+/]{43})( [ -~]*)?")


def bare(key: str) -> str | None:
    m = KEY.fullmatch(key)
    return m.group(1) if m else None


assert bare("ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI" + "A" * 43 + " a comment") == "ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI" + "A" * 43
assert bare("ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAI" + "A" * 43 + "\nssh-ed25519 x") is None


def unreleased_key(root: Path, platform: Path) -> list[str]:
    index = tomllib.loads((root / "index.toml").read_text())
    declared = index.get("signing", {}).get("key", "")
    if not declared:
        return []
    shipped = [i["key"] for i in tomllib.loads(platform.read_text()).get("index", []) if i.get("name") == index.get("name") and i.get("key")]
    for what, key in [("index.toml's [signing] key", declared)] + [(f"{platform}'s key", k) for k in shipped[:1]]:
        if bare(key) is None:
            return [f"{what} isn't one Ed25519 public key (ssh-ed25519 AAAA…, a comment after it at most)"]
    if shipped and bare(shipped[0]) == bare(declared):
        return []
    return [f"index.toml declares [signing] key {bare(declared)[:40]}…, but {platform} doesn't record it for {index.get('name')}: "
            "a Paperboat without it would refuse this index. Ship the key in a paperboat release first."]


def main(argv: list[str]) -> int:
    opts = dict(zip(argv[1::2], argv[2::2]))
    if len(argv) % 2 != 1 or not set(opts) <= {"--base", "--platform"}:
        print(__doc__.splitlines()[0], file=sys.stderr)
        return 2
    root = Path(argv[0])
    bad = pins(root) + (rewritten(root, opts["--base"]) if "--base" in opts else [])
    bad += unreleased_key(root, Path(opts["--platform"])) if "--platform" in opts else []
    print(*bad, sep="\n", file=sys.stderr) if bad else print("index ok")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
