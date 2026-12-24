#!/usr/bin/env python3
"""Initialize a newly generated standalone mod repository exactly once."""
from __future__ import annotations
import argparse
import re
from pathlib import Path

MARKER = "<!-- MOD_TEMPLATE:UNINITIALIZED -->"
TEMPLATE_EVIDENCE = "docs/evidence/EV-004-single-mod-template.md"
TOKEN_FILES = ("README.md", "docs/TECHNICAL.md", "docs/DELIVERY.md")
ROOT = Path(__file__).resolve().parents[1]


def initialize(root: Path, name: str, game: str, slug: str, summary: str) -> None:
    if not (root / ".git").exists():
        raise ValueError("Create a Git checkout from the template first.")
    if not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", slug):
        raise ValueError("Slug must be lowercase words separated by hyphens.")
    if not all(v.strip() and "\n" not in v and "\r" not in v and "{" not in v and "}" not in v for v in (name, game, summary)):
        raise ValueError("Name, game and summary must be nonempty single-line text without braces.")
    readme = (root / "README.md").read_text(encoding="utf-8")
    if MARKER not in readme:
        raise ValueError("This project is already initialized; existing content is untouched.")
    plan_path = root / "docs/MASTER.md"
    if "TEMPLATE-004" not in plan_path.read_text(encoding="utf-8"):
        raise ValueError("Template plan changed; initialize explicitly rather than overwriting work.")
    evidence = root / TEMPLATE_EVIDENCE
    if evidence.exists() and "# EV-004 — Single-mod template" not in evidence.read_text(encoding="utf-8"):
        raise ValueError("Unexpected template evidence; refusing to remove it.")
    tokens = {"{MOD_NAME}": name.strip(), "{GAME_NAME}": game.strip(), "{MOD_SLUG}": slug, "{MOD_SUMMARY}": summary.strip()}
    prepared: dict[Path, str] = {}
    for relative in TOKEN_FILES:
        path = root / relative
        text = path.read_text(encoding="utf-8")
        for key, value in tokens.items():
            text = text.replace(key, value)
        if relative == "README.md":
            text = text.replace(MARKER + "\n\n", "")
            text = text.split("\nFor a newly created repository, initialize the placeholder metadata once:", 1)[0].rstrip() + "\n"
        prepared[path] = text
    prepared[plan_path] = f"# {name} — Development plan\n\n**Status:** Initialized; no implementation or game testing claimed.\n\n## Active work\n\n| ID | Task | Plan / evidence | Depends on |\n|---|---|---|---|\n\n## Deferred\n\nNone.\n\n## Ideas\n\nNone.\n\n## Completed\n\nNone.\n"
    for path, text in prepared.items():
        path.write_text(text, encoding="utf-8")
    if evidence.exists():
        evidence.unlink()
    keep = root / "docs/evidence/.gitkeep"
    keep.touch(exist_ok=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("name", "game", "slug", "summary"):
        parser.add_argument(f"--{name}", required=True)
    args = parser.parse_args()
    try:
        initialize(ROOT, args.name, args.game, args.slug, args.summary)
    except (ValueError, OSError) as exc:
        parser.exit(1, f"ERROR: {exc}\n")
    print("Initialized. Review the diff, define the first real task, and commit on its branch.")

if __name__ == "__main__":
    main()
