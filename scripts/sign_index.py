#!/usr/bin/env python3
"""usage: scripts/sign_index.py <index folder> <private key file> : sign a Paperboat index (pb#256)

Writes SHA256SUMS (one "<sha256>  <path>" line for index.toml and each packages/<name>/<version>.toml, sorted) and
SHA256SUMS.sig, made with `ssh-keygen -Y sign -n paperboat-index` and the Ed25519 key: what paperboat checks against
the key it has recorded for the index. A link anywhere in the index is refused. The index's CI runs this with its
INDEX_SIGNING_KEY secret; the tests with a throwaway key. Stdlib and OpenSSH only.
"""

import hashlib
import subprocess
import sys
from pathlib import Path


def files(root: Path) -> list[Path]:
    out = [root / "index.toml"]
    for d in sorted((root / "packages").iterdir()) if (root / "packages").is_dir() else []:
        if d.is_symlink():
            raise SystemExit(f"{d} is a link: refused")
        if d.is_dir():
            out += sorted(p for p in d.iterdir() if p.suffix == ".toml")
    for p in out:
        if p.is_symlink():
            raise SystemExit(f"{p} is a link: refused")
    return out


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(__doc__.split("\n")[0], file=sys.stderr)
        return 2
    root, key = Path(argv[0]), Path(argv[1])
    lines = [f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(root).as_posix()}" for p in files(root)]
    sums = root / "SHA256SUMS"
    sums.write_text("\n".join(lines) + "\n")
    sig = root / "SHA256SUMS.sig"
    sig.unlink(missing_ok=True)
    subprocess.run(["ssh-keygen", "-q", "-Y", "sign", "-f", str(key), "-n", "paperboat-index", str(sums)], check=True)
    print(f"signed {len(lines)} files in {root}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
