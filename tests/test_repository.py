import unittest
from tools.validate_layout import ROOT, validate
from tools.check_tracked_artifacts import find_violations


class RepositoryTests(unittest.TestCase):
    def test_required_sources(self):
        self.assertEqual(validate(ROOT), [])

    def test_exclude_local_material_and_outputs(self):
        clean = ["source/native/dodge_native.cpp", "source/tuning/mod.manifest", "source/fomod/fomod/ModuleConfig.xml"]
        forbidden = ["output/test.zip", "source/generated.asi", "docs/MASTER.md", "publishing/text/Description.txt", "references/GameData.xml", "local/settings.json"]
        self.assertEqual(find_violations(clean + forbidden), sorted(forbidden))

if __name__ == "__main__":
    unittest.main()
