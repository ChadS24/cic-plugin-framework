"""Dependency input safety and package policy; no network or vehicle access."""
import hashlib
import io
import sys
import tarfile
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import fetch_lvgl


class FetchTests(unittest.TestCase):
    def test_bad_hash_is_rejected_before_extraction(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'bad.tar.gz'
            path.write_bytes(b'not the pinned dependency')
            with self.assertRaisesRegex(ValueError, 'SHA256'):
                fetch_lvgl.extract(path, Path(tmp) / 'out')
            self.assertFalse((Path(tmp) / 'out').exists())

    def archive(self, name, link=False):
        data = io.BytesIO()
        with tarfile.open(fileobj=data, mode='w:gz') as tar:
            member = tarfile.TarInfo('lvgl-' + fetch_lvgl.LOCK['commit'] + '/' + name)
            if link:
                member.type = tarfile.SYMTYPE
                member.linkname = '../../outside'
                tar.addfile(member)
            else:
                member.size = 1
                tar.addfile(member, io.BytesIO(b'x'))
        return data.getvalue()

    def reject_fixture(self, data, message):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'fixture.tar.gz'
            path.write_bytes(data)
            with patch.dict(fetch_lvgl.LOCK, sha256=hashlib.sha256(data).hexdigest()):
                with self.assertRaisesRegex(ValueError, message):
                    fetch_lvgl.extract(path, Path(tmp) / 'out')
            self.assertFalse((Path(tmp) / 'outside').exists())

    def test_traversal_is_rejected_even_with_matching_hash(self):
        self.reject_fixture(self.archive('../outside'), 'unsafe')

    def test_links_are_rejected(self):
        self.reject_fixture(self.archive('src/escape', link=True), 'links')


if __name__ == '__main__':
    unittest.main()
