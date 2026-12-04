"""Agent instructions ship in the SDK and reference real files/public APIs."""
from pathlib import Path
import re
import unittest

ROOT=Path(__file__).resolve().parents[2]


class DocumentationTests(unittest.TestCase):
    def test_exported_markdown_links_and_public_calls(self):
        sdk=ROOT/'out/sdk'
        self.assertTrue((sdk/'AGENTS.md').is_file(),'Build/export the complete SDK first')
        api=(sdk/'include/cicfw/ui.h').read_text(encoding='utf-8')
        signatures=set(re.findall(r'\b(cicfw_ui_\w+)\s*\(',api))
        docs=[sdk/'AGENTS.md',*(sdk/'docs').glob('*.md'),sdk/'templates/graphical/AGENTS.md']
        self.assertGreaterEqual(len(docs),8)
        for doc in docs:
            text=doc.read_text(encoding='utf-8')
            self.assertTrue(set(re.findall(r'\b(cicfw_ui_\w+)\s*\(',text))<=signatures,str(doc))
            for destination in re.findall(r'\]\(([^)]+)\)',text):
                if '://' in destination or destination.startswith('#'):continue
                target=(doc.parent/destination.split('#')[0]).resolve()
                self.assertTrue(target.is_relative_to(sdk.resolve()),destination)
                self.assertTrue(target.is_file(),str(doc)+': '+destination)
        quick=(sdk/'docs/quickstart.md').read_text(encoding='utf-8')
        for command in ('new','check','build','preview','package'):
            self.assertIn('SDK/cfw.py '+command,quick)


if __name__=='__main__':unittest.main()
