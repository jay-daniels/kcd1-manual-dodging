import importlib.util
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('packager', ROOT / 'tools/Package-Release.py')
packager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(packager)


class FomodTests(unittest.TestCase):
    def test_exact_xml_declaration(self):
        for name in ('ModuleConfig.xml', 'info.xml'):
            data = (ROOT / 'source/fomod/fomod' / name).read_bytes()
            packager.verify_xml_encoding(data)
            with self.assertRaises(ValueError):
                packager.verify_xml_encoding(data.replace(b'encoding="utf-8"', b"encoding='utf-8'"))
            with self.assertRaises(ValueError):
                packager.verify_xml_encoding(b'\xef\xbb\xbf' + data)

    def test_loader_choice_is_independent_of_unavailable_detection(self):
        data = (ROOT / 'source/fomod/fomod/ModuleConfig.xml').read_bytes()
        files = {'00 Core/Bin/Win64/manual_dodging.asi': b'', '10 Loader/Bin/Win64/dinput8.dll': b''}
        files.update(packager.stamina_payload())
        packager.verify_fomod(data, files)

    def test_explicit_stamina_configs(self):
        configs = packager.stamina_payload()
        self.assertEqual(len(configs), 2)
        self.assertEqual(set(configs.values()), {b'[Stamina]\r\nEnabled=1\r\n', b'[Stamina]\r\nEnabled=0\r\n'})


if __name__ == '__main__':
    unittest.main()
