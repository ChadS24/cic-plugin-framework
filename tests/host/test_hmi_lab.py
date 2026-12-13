"""Contract of the independent BMW applications, without an emulator."""
from pathlib import Path
import sys
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from build_hmi_lab import CASES, HDD, RO, SOURCE, fixture, validate


class Lab(unittest.TestCase):
    def test_player_models(self):
        from build_player_lab import artwork, icon
        self.assertEqual(len({icon(k) for k in ('back','next','play','pause')}), 4)
        root = ET.parse(SOURCE / 'player.xml')
        page = root.find('.//toolbarHmiState')
        self.assertEqual(page.get('id'), '10')
        self.assertEqual([b.get('action') for b in page.findall('toolbarComponents/button')],
                         ['113', '114', '115'])
        models = {n.get('id') for n in root.find('pluginApp/models')}
        actions = {n.get('id') for n in root.find('pluginApp/actions')}
        for node in page.iter():
            if 'model' in node.attrib:
                self.assertIn(node.get('model'), models)
            if 'action' in node.attrib:
                self.assertIn(node.get('action'), actions)
        self.assertEqual(root.find('.//raGaugeModel').get('modelType'), 'Progress')
        self.assertTrue(artwork().startswith(bytes.fromhex('89504e470d0a1a0a')))

    def test_isolated_paths_and_shared_actions(self):
        for case, external in CASES.items():
            seen = set()
            for name in ('HLA', 'HLB'):
                xml = (SOURCE / (name + '.xml')).read_bytes()
                files = fixture(name, b'test', xml, name in external)
                self.assertTrue(seen.isdisjoint(files))
                seen.update(files)
                base = f'{RO}/{name}/{name}'
                manifest = ET.fromstring(files[base + '.manifest'])
                self.assertEqual(manifest.findtext('name'), name)
                self.assertEqual(manifest.findtext('file'), base + '.so')
                self.assertEqual(manifest.findtext('config/dependencies/pluginAppConnector/id'), '0')
                desc = manifest.findtext('config/parameters/DescFile')
                self.assertEqual(files[desc], xml)
                self.assertEqual(desc.startswith(HDD + '/'), name in external)
                self.assertIn((name + ' XML').encode(), xml)
            self.assertEqual(len(seen), 6, case)

    def test_invalid_page(self):
        xml = (SOURCE / 'HLA.xml').read_bytes()
        for old, new in [(b'HLA', b'HLB'), (b'id="11"', b'id="10"'),
                         (b'action="113"', b'action="114"'), (b'model="102"', b'model="103"')]:
            with self.assertRaises(ValueError):
                validate(xml.replace(old, new), 'HLA')


if __name__ == '__main__':
    unittest.main()
