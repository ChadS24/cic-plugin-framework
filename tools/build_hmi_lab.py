"""Build isolated BMW application fixtures for an emulator. Never deploy."""
import hashlib
import json
from pathlib import Path
import tempfile
import xml.etree.ElementTree as ET
import zipfile

from build import ROOT, Tool, CXXFLAGS, PROVIDERS, stub_lib, link, check_elf

SOURCE = ROOT / 'examples/hmi-lab'
RO = '/usr/Hmi/data/ro/Plugins'
HDD = '/mnt/hbdebug/cicfw/hmi-lab'
CASES = {'control': (), 'mixed': ('HLB',), 'hdd': ('HLA', 'HLB')}


def validate(xml, name):
    root = ET.fromstring(xml)
    app = root.find('pluginApp')
    if app is None or app.get('text') != name:
        raise ValueError('wrong application identity')
    ids = [e.get('id') for e in root.iter() if 'id' in e.attrib]
    if len(set(ids)) != len(ids):
        raise ValueError('duplicate ID inside ' + name)
    controls = app.find("./hmiStates/hmiState[@id='10']/components")
    if controls is None or controls.find("./label[@model='102']") is None:
        raise ValueError('missing result label')
    if app.find("./models/raDataModel[@id='102']") is None:
        raise ValueError('missing result model')
    if ([e.get('action') for e in controls.findall('button')] != ['113', '114']
            or {e.get('id') for e in app.findall('actions/raAction')} != {'113', '114'}):
        raise ValueError('wrong action bindings')


def fixture(name, binary, xml, on_hdd):
    validate(xml, name)
    base = f'{RO}/{name}/{name}'
    desc = f'{HDD}/{name}/hmi.xml' if on_hdd else base + '.xml'
    manifest = ET.parse(ROOT / 'packaging/flash/CFW.manifest')
    manifest.find('name').text = name
    manifest.find('file').text = base + '.so'
    manifest.find('config/parameters/DescFile').text = desc
    return {base + '.manifest': ET.tostring(manifest.getroot(), encoding='utf-8',
                                            xml_declaration=True),
            base + '.so': binary, desc: xml}


def main():
    out = ROOT / 'out/hmi-lab'
    out.mkdir(parents=True, exist_ok=True)
    tool = Tool()
    apps = {}
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        work = Path(tmp)
        libs = [stub_lib(tool, work, lib, names) for lib, names in PROVIDERS.items()]
        for name in ('HLA', 'HLB'):
            obj = work / (name + '.o')
            tool.run('ntosh-g++-3.3.5', CXXFLAGS + [f'-DPROBE_ID={name}',
                     '-c', SOURCE / 'probe.cpp', '-o', obj])
            so = link(tool, work / (name + '.so'), name + '.so', [obj], libs)
            errors = check_elf.check_bootstrap(so, PROVIDERS)
            if errors:
                raise ValueError(errors)
            apps[name] = so.read_bytes(), (SOURCE / (name + '.xml')).read_bytes()
    for case, remote in CASES.items():
        files = {}
        for name, pair in apps.items():
            files.update(fixture(name, *pair, name in remote))
        receipt = {p: hashlib.sha256(data).hexdigest() for p, data in files.items()}
        archive = out / (case + '.zip')
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
            for path, data in files.items():
                z.writestr('rootfs' + path, data)
            z.writestr('sha256.json', json.dumps(receipt, indent=2))
        with zipfile.ZipFile(archive) as z:
            for path, digest in receipt.items():
                if hashlib.sha256(z.read('rootfs' + path)).hexdigest() != digest:
                    raise ValueError(path)
        print(case, archive, 'SH4 + XML + SHA256 OK')


if __name__ == '__main__':
    main()
