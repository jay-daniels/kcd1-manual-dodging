#!/usr/bin/env python3
"""Reject accidentally tracked generated packages, build outputs and credentials."""
from __future__ import annotations
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = (".zip", ".pak", ".fomod", ".7z", ".rar", ".tar", ".tar.gz", ".tgz", ".dll", ".asi", ".exe", ".pdb", ".lib", ".obj", ".log", ".pfx", ".pem", ".key")
GENERATED_DIRS = {"output", "dist", "build", "testpakete", "releases", "node_modules"}
SECRET_FILES = {"secrets.json", "local.settings.json"}


def find_violations(paths: list[str]) -> list[str]:
    violations = []
    for path in paths:
        parts = path.replace("\\", "/").lower().split("/")
        name = parts[-1]
        if any(part in GENERATED_DIRS for part in parts[:-1]) or parts[0] in {"references", "local", "docs", "publishing", "development"} or name.endswith(SUFFIXES) or name in SECRET_FILES or (name.startswith(".env") and name != ".env.example"):
            violations.append(path)
    return sorted(violations)


def main() -> int:
    result = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z", "--cached"], capture_output=True, check=False)
    if result.returncode:
        print("ERROR: git ls-files failed:", result.stderr.decode(errors="replace"), file=sys.stderr)
        return 2
    paths = [item.decode("utf-8", errors="surrogateescape") for item in result.stdout.split(b"\0") if item]
    bad = find_violations(paths)
    if bad:
        for path in bad: print("ERROR: tracked generated or sensitive file:", path, file=sys.stderr)
        print("Keep generated outputs local. If an archive or binary is a necessary licensed source input, document its provenance and add a narrow reviewed exception to this check.", file=sys.stderr)
        return 1
    print(f"OK: {len(paths)} tracked entries; no prohibited artifacts")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
