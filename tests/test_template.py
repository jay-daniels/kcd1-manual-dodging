import tempfile
import unittest
import shutil
from pathlib import Path
from tools.init_mod import initialize, ROOT, MARKER
from tools.validate_layout import validate
from tools.check_tracked_artifacts import find_violations


class TemplateTests(unittest.TestCase):
    def test_artifacts(self):
        paths = ["source/code.cpp", "source/Data/table.xml", "publishing/images/thumbnail.png", ".env.example", "source/old.ZIP", "output/test/a.txt", "source/Native.asi", "references/GameData.xml", ".env.local", "tests/run.log"]
        self.assertEqual(find_violations(paths), sorted(paths[4:]))

    def test_initialization_and_layout(self):
        # In a derived repository the one-time setup has already happened.
        if MARKER not in (ROOT / "README.md").read_text(encoding="utf-8"):
            self.assertEqual(validate(ROOT), [])
            return
        with tempfile.TemporaryDirectory() as temp:
            checkout = Path(temp) / "fixture"
            shutil.copytree(ROOT, checkout, ignore=shutil.ignore_patterns(".git", "__pycache__", "output", "dist"))
            (checkout / ".git").mkdir()
            self.assertEqual(validate(checkout), [])
            with self.assertRaises(ValueError):
                initialize(checkout, "Example", "Game", "bad slug", "Example mod.")
            initialize(checkout, "Example Mod", "Example Game", "example-mod", "Example mod.")
            self.assertEqual(validate(checkout), [])
            self.assertIn("# Example Mod", (checkout / "README.md").read_text(encoding="utf-8"))
            self.assertNotIn("TEMPLATE-004", (checkout / "docs/MASTER.md").read_text(encoding="utf-8"))
            self.assertFalse((checkout / "docs/evidence/EV-004-single-mod-template.md").exists())
            with self.assertRaises(ValueError):
                initialize(checkout, "Other", "Game", "other", "Other mod.")
            self.assertIn("# Example Mod", (checkout / "README.md").read_text(encoding="utf-8"))

if __name__ == "__main__":
    unittest.main()
