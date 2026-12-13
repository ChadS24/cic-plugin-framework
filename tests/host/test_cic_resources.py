import csv
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
try:
    import cic_resources as cic
except ModuleNotFoundError as exc:
    if exc.name != 'PIL':
        raise
    cic = None


def rows(name):
    with (ROOT / 'docs' / name).open(encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f, delimiter=';'))


class Catalog(unittest.TestCase):
    def test_snapshot(self):
        images = rows('iconos.csv')
        ids = {int(i['imageId']) for i in images}
        self.assertEqual(len(images), 2821)
        self.assertEqual(len(ids), len(images))
        self.assertEqual(len({i['primero'] for i in images}), 2707)
        refs = [i for i in images if i['referencias']]
        self.assertEqual(len(refs), 34)
        self.assertEqual(sum(len(i['referencias'].split(' | ')) for i in refs), 60)
        for i in images:
            k = int(i['imageId'])
            self.assertEqual(int(i['handle']), 0x10000000 + k)
            self.assertEqual(int(i['hex'], 16), int(i['handle']))
            self.assertEqual(int(i['ficha']), k - 55000)
            self.assertIn(int(i['primero']), ids)
        rules = rows('componentes.csv')
        self.assertEqual(len(rules), 45)
        self.assertEqual(len({int(r['linea']) for r in rules if int(r['linea'])}), 45)
        self.assertEqual(sum(r['tipo'] == 'pluginApp' for r in rules), 12)
        for r in rules:
            if r['tipo'] == 'pluginApp':
                for key in ('activo', 'inactivo'):
                    self.assertIn(int(r[key]), ids)
            else:
                self.assertTrue(r['clase'] and r['peer'])

    @unittest.skipUnless(cic, 'Pillow required')
    def test_decoder(self):
        stream = bytes.fromhex('03000000 e1 414243 2492492540 ff')
        self.assertEqual(cic.unpack(stream), b'ABC')
        with self.assertRaises(ValueError):
            cic.unpack(stream + b'x')
        with self.assertRaises(ValueError):
            list(cic.resources(b'bad'))
        with self.assertRaises(ValueError):
            cic.bitmap(2, 1, 4, b'x')
        self.assertEqual(cic.bitmap(1, 1, 4, b'x').getpixel((0, 0)), (255, 255, 255, 120))
        for fmt in (8, 9):
            self.assertEqual(cic.bitmap(1, 1, fmt, b'abcd').getpixel((0, 0)), (99, 98, 97, 100))


if __name__ == '__main__':
    unittest.main()
