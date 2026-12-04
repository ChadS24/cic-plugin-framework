"""SDK integrity and real shared-library consumption (no bundled LVGL in app)."""
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))


class LvglSdkTests(unittest.TestCase):
    def test_changed_build_inputs_invalidate_other_platform_library(self):
        import build_lvgl
        with tempfile.TemporaryDirectory() as t:
            sdk=Path(t);library=sdk/'lib/sh4'/build_lvgl.SONAME
            library.parent.mkdir(parents=True);library.write_bytes(b'old')
            (sdk/'lvgl-sdk.json').write_text(json.dumps({'build_inputs':'old'}))
            build_lvgl.invalidate_stale_libraries(sdk,'old')
            self.assertTrue(library.exists())
            build_lvgl.invalidate_stale_libraries(sdk,'new')
            self.assertFalse(library.exists())

    def test_sdk_manifest_rejects_changed_header(self):
        import build_lvgl
        with tempfile.TemporaryDirectory() as t:
            sdk = Path(t)
            (sdk / 'include').mkdir()
            (sdk / 'include/lvgl.h').write_bytes(b'header')
            build_lvgl.write_manifest(sdk, 'revision', False, 'contract')
            self.assertEqual(build_lvgl.verify_sdk(sdk)['contract'], 'contract')
            (sdk / 'include/lvgl.h').write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'hash'):
                build_lvgl.verify_sdk(sdk)

    def test_sdk_manifest_rejects_path_escape(self):
        import build_lvgl
        with tempfile.TemporaryDirectory() as t:
            sdk = Path(t)
            (sdk / 'lvgl-sdk.json').write_text(json.dumps({
                'files': {'../outside': '0' * 64}}))
            with self.assertRaisesRegex(ValueError, 'path'):
                build_lvgl.verify_sdk(sdk)


if __name__ == '__main__':
    unittest.main()
