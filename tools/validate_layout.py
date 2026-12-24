#!/usr/bin/env python3
"""Validate the single-mod layout and relative Markdown links."""
from __future__ import annotations
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REQUIRED = ("README.md", "CONTRIBUTING.md", "docs/MASTER.md", "docs/TECHNICAL.md", "docs/DELIVERY.md", "docs/STRUCTURE.md", "docs/templates/EVIDENCE.md", ".github/pull_request_template.md", "tools/init_mod.py", "tools/check_tracked_artifacts.py", "source", "tests", "publishing/text", "publishing/images")
TOKENS = ("{MOD_NAME}", "{GAME_NAME}", "{MOD_SLUG}", "{MOD_SUMMARY}")
LINK = re.compile(r"\[[^\]\n]+\]\(([^)\s]+)\)")


def validate(root: Path) -> list[str]:
    errors = [f"Missing: {item}" for item in REQUIRED if not (root / item).exists()]
    for old in ("projects", "templates/project", "scripts/new-project.ps1"):
        if (root / old).exists(): errors.append(f"Obsolete template layout: {old}")
    if errors: return errors
    readme = (root / "README.md").read_text(encoding="utf-8")
    template = "<!-- MOD_TEMPLATE:UNINITIALIZED -->" in readme
    docs = [root / "README.md", root / "CONTRIBUTING.md", *sorted((root / "docs").rglob("*.md"))]
    for p in docs:
        content = p.read_text(encoding="utf-8-sig")
        if not template and any(token in content for token in TOKENS):
            errors.append(f"Uninitialized metadata: {p.relative_to(root)}")
        for link in LINK.findall(content):
            if link.startswith(("http://", "https://", "mailto:", "#")): continue
            target = link.split("#", 1)[0]
            if target and not (p.parent / target).exists(): errors.append(f"Broken link: {p.relative_to(root)} -> {target}")
    if not template and (root / "docs/evidence/EV-004-single-mod-template.md").exists():
        errors.append("Template-maintenance evidence was not cleared after initialization.")
    return errors

if __name__ == "__main__":
    errors = validate(ROOT)
    for error in errors: print("ERROR:", error)
    if not errors: print("OK: standalone layout, metadata state and Markdown links")
    raise SystemExit(bool(errors))
