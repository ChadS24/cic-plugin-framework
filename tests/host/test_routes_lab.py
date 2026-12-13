import hashlib
import subprocess
import os
import shutil
from pathlib import Path
import json
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from build_routes_lab import routes, descriptor


class Routes(unittest.TestCase):
    def test_default_and_validation(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'plugin.ini'
            body = '[plugin]\nid=a\nname=Test & check\n'
            path.write_text(body)
            self.assertEqual(routes([path])[-1], ('R00', 'Multimedia', 'Test & check', 'a'))
            path.write_text(body + 'menu=Apps\n')
            self.assertEqual(routes([path])[-1][1], 'Multimedia')
            path.write_text(body + 'menu=Radio\n')
            self.assertEqual(routes([path])[-1], ('R00', 'Radio', 'Test & check', 'a'))
            self.assertRaises(ValueError, routes, [path, path])
            for bad in ['menu=Unknown', 'id=../foo']:
                path.write_text(body.replace('id=a', bad) if bad.startswith('id') else body + bad)
                self.assertRaises(ValueError, routes, [path])

    def test_xml(self):
        for menu in ('Settings', 'VehicleInformation', 'Multimedia'):
            app = ET.fromstring(descriptor(menu, 'A & B')).find('pluginApp')
            self.assertEqual(app.get('applicationType'), menu)
            self.assertEqual(app.get('text'), 'A & B')
            self.assertEqual(app.find("./hmiStates/hmiState[@id='10']/components/list").get('action'), '111')

    def test_package_cycle(self):
        shell = 'C:/Program Files/Git/bin/bash.exe' if os.name == 'nt' else shutil.which('sh')
        if not shell or not Path(shell).exists():
            self.skipTest('POSIX shell unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            usb = root / 'usb' / 'plugins' / 'example'
            usb.mkdir(parents=True)
            disk = root / 'cicfw'
            disk.mkdir()
            with zipfile.ZipFile(ROOT / 'out/hmi-lab/routes.zip') as z:
                (disk / 'pkg.sh').write_bytes(z.read('rootfs/mnt/hbdebug/cicfw/pkg.sh'))
            app = disk / 'apps' / 'example'
            for v in ('1', '2'):
                (usb / 'plugin.ini').write_text(f'[plugin]\nid=example\nname=Test\nversion={v}\ntype=exec\nexec=run\n')
                (usb / 'run').write_text('exit 0')
                subprocess.run([shell, 'cicfw/pkg.sh', 'install', 'usb/plugins/example',
                                'example', v], cwd=root, check=True)
                self.assertEqual((disk / 'pkg.status').read_text().strip(), 'ok install example ' + v)
                self.assertEqual((app / 'active').read_text().strip(), v)
                self.assertEqual((app / v / 'plugin.ini').read_bytes(), (usb / 'plugin.ini').read_bytes())
                self.assertEqual({p.name for p in app.iterdir()}, {v, 'active'})
            subprocess.run([shell, 'cicfw/pkg.sh', 'remove', 'example'], cwd=root, check=True)
            self.assertEqual((disk / 'pkg.status').read_text().strip(), 'ok remove example')
            self.assertFalse(app.exists())
            self.assertFalse((disk / 'pkg.lock').exists())

    def test_default_archives(self):
        for suffix in ('', '-control'):
            with zipfile.ZipFile(ROOT / f'out/hmi-lab/routes{suffix}.zip') as z:
                hashes = json.loads(z.read('sha256.json'))
                self.assertEqual(set(z.namelist()), {'routes.json', 'sha256.json'} |
                                 {'rootfs' + p for p in hashes})
                for path, digest in hashes.items():
                    self.assertEqual(hashlib.sha256(z.read('rootfs' + path)).hexdigest(), digest)
                demo = 'rootfs/mnt/hbdebug/cicfw/apps/native-demo/'
                version = z.read(demo + 'active').decode().strip()
                directory = demo + version + '/'
                self.assertIn('version=' + version, z.read(directory + 'plugin.ini').decode().splitlines())
                self.assertTrue(z.read(directory + 'native_demo.so').startswith(b'\x7fELF'))
                entries = json.loads(z.read('routes.json'))
                self.assertEqual([x[1] for x in entries], ['Multimedia'] * 3 if suffix else
                                 ['Settings', 'VehicleInformation', 'Multimedia'])
                self.assertEqual([x[3] for x in entries], ['@settings', 'native-demo', 'exec-demo'])
                self.assertNotIn('Apps', [x[2] for x in entries])
                self.assertTrue(z.read('rootfs/mnt/hbdebug/cicfw/apps/exec-demo/1/demo').startswith(b'\x7fELF'))
                for name, menu, title, key in entries:
                    base = f'rootfs/usr/Hmi/data/ro/Plugins/{name}/{name}'
                    manifest = ET.fromstring(z.read(base + '.manifest'))
                    self.assertEqual(manifest.findtext('file'), base[6:] + '.so')
                    xml = z.read('rootfs' + manifest.findtext('config/parameters/DescFile'))
                    self.assertEqual(xml, descriptor(menu, title))
                    self.assertIn(key.encode() + bytes(1), z.read(base + '.so'))


if __name__ == '__main__':
    unittest.main()
