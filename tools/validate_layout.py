#!/usr/bin/env python3
"""Check required Manual Dodging source and matching manifest metadata."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
REQUIRED = (
    "README.md", "CONTRIBUTING.md", "source/tuning/mod.manifest",
    "source/native/dodge_native.cpp", "source/INSTALLATION.txt", "source/CHANGELOG.txt",
    "source/fomod/fomod/ModuleConfig.xml", "source/fomod/fomod/info.xml",
    "source/fomod/vortex_override_instructions.json", "source/third_party/Ultimate_ASI_Loader_LICENSE.txt",
    "tools/Build-Release.ps1", "tools/Build-DirectionalTuning.py",
    "tools/Build-PerkLocalization.py", "tools/Package-Release.py", "tests/input_router.cpp",
)


def validate(root: Path) -> list[str]:
    errors = [f"Missing: {item}" for item in REQUIRED if not (root / item).is_file()]
    if errors: return errors
    try:
        manifest = ET.parse(root / "source/tuning/mod.manifest").getroot()
        version = manifest.findtext("info/version")
        if manifest.tag != "kcd_mod" or manifest.findtext("info/name") != "manualdodging" or not version:
            errors.append("Invalid mod manifest identity or version")
        info = ET.parse(root / "source/fomod/fomod/info.xml").getroot()
        if info.findtext("Version") != version: errors.append("FOMOD and manifest versions differ")
        module = ET.parse(root / "source/fomod/fomod/ModuleConfig.xml").getroot()
        if not (module.findtext("moduleName") or "").startswith(f"Manual Dodging {version} "):
            errors.append("FOMOD module name does not match manifest version")
    except ET.ParseError as exc:
        errors.append(f"Invalid XML: {exc}")
    return errors

if __name__ == "__main__":
    errors = validate(ROOT)
    for error in errors: print("ERROR:", error)
    if not errors: print("OK: required Manual Dodging sources and manifest version")
    raise SystemExit(bool(errors))
