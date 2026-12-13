"""Two variants of the CIC native player for IDEmu only."""
from pathlib import Path
import hashlib
import json
import struct
import tempfile
import zipfile
import zlib
import xml.etree.ElementTree as ET
from build_hmi_lab import SOURCE, ROOT, Tool, PROVIDERS, stub_lib, link, check_elf, CXXFLAGS, RO, HDD


def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))


def artwork():
    # Original 160px sunset and layered headlands, lossless RGB.
    raw = bytearray()
    for y in range(160):
        raw.append(0)
        for x in range(160):
            rgb = (52+y*2, 48+y//2, 116) if y < 96 else (37, 119, 150)
            if (x-98)**2+(y-67)**2 < 30**2:
                rgb = (255, 202, 108)
            if y > 96 and y % 5 == 0 and abs(x-98) < (160-y)//3:
                rgb = (243, 145, 95)
            if y > 66+x*2//5+abs(x-28)//3:
                rgb = (28, 54, 91)
            if y > 101+(160-x)//3 or y > 132+x//4:
                rgb = (12, 27, 55)
            raw.extend(rgb)
    return (bytes.fromhex('89504e470d0a1a0a') +
            chunk(b'IHDR', struct.pack('>IIBBBBB',160,160,8,2,0,0,0)) +
            chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def icon(which):
    raw = bytearray()
    for y in range(40):
        raw.append(0)
        for x in range(40):
            u = 39-x if which == 'back' else x
            inside = 10 <= u <= 28 and abs(y-20) <= (28-u)*0.68
            if which == 'pause':
                inside = (10 <= u <= 16 or 22 <= u <= 28) and 8 <= y <= 31
            if which in ('back','next') and 28 <= u <= 31 and 8 <= y <= 31:
                inside = True
            raw.extend((255,255,255,255) if inside else (0,0,0,0))
    return (bytes.fromhex('89504e470d0a1a0a') +
            chunk(b'IHDR', struct.pack('>IIBBBBB',40,40,8,6,0,0,0)) +
            chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def main():
    out = ROOT / 'out/hmi-lab'
    out.mkdir(parents=True, exist_ok=True)
    t = Tool()
    providers = {k:set(v) for k,v in PROVIDERS.items()}
    providers['libAppFramework.A.so'].update(['_ZN3bmw9PluginApp11updateModelEji',
                                              '_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE'])
    providers['libCoreFramework.A.so'].add('_ZN3bmw5ImageC1EPKhj')
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        work = Path(tmp)
        (work/'cover.h').write_text('static const unsigned char art[]={' +
                                    ','.join(map(str, artwork())) + '};')
        with (work/'cover.h').open('a') as header:
            for which in ('back','pause','play','next'):
                header.write('static const unsigned char '+which+'Icon[]={' +
                             ','.join(map(str, icon(which))) + '};')
        libs = [stub_lib(t, work, lib, names) for lib,names in providers.items()]
        files = {}
        for name, title in [
                ('HLA','Sonora'),
                ('HLB','Portada'),
                ('HLC','Estudio'),
                ('HLD','Disco'),
                ('HLE','Artista'),
                ('HLF','Radio')]:
            base = f'{RO}/{name}/{name}'
            obj = work/(name+'.o')
            flags = []
            if name in ('HLA','HLC','HLE'):
                flags.append('-DART_KEYS')
            t.run('ntosh-g++-3.3.5', CXXFLAGS + flags + ['-I'+str(work), '-c',
                  SOURCE/'player.cpp', '-o', obj])
            so = link(t, work/(name+'.so'), name+'.so', [obj], libs)
            errors = check_elf.check_bootstrap(so, providers)
            if errors:
                raise ValueError(errors)
            page = ET.parse(SOURCE/'player.xml')
            page.find('pluginApp').set('text', title)
            state = page.find('.//toolbarHmiState')
            if '-DART_KEYS' in flags:
                for m in page.findall('.//imageIdModel'):
                    m.tag = 'raImageModel'
                    del m.attrib['imageId'], m.attrib['preinst']
            components = state.find('components')
            cover = components.find('image')
            components.remove(cover)
            components.insert(0,cover)
            if name in ('HLA','HLB','HLC','HLD'):
                pos = [(0,0,240,240),(260,0,370,52),(260,60,370,52),
                       (260,120,370,52),(260,180,340,58),(0,264,620,58)]
                for node,(x,y,width,height) in zip(components,pos):
                    props = ET.SubElement(node, 'properties')
                    for key,v in [(20,x),(21,y),(9,width),(10,height),(3,'true')]:
                        ET.SubElement(props,'property',id=str(key),value=str(v))
                if name in ('HLC','HLD'):
                    state.insert(0, ET.fromstring('<properties><property id="35" value="true"/></properties>'))
            else:
                props = ET.SubElement(cover,'properties')
                for k,v in [(9,160),(10,160),(3,'true')]:
                    ET.SubElement(props,'property',id=str(k),value=str(v))
            desc = base+'.xml' if name != 'HLB' else HDD+'/HLB/hmi.xml'
            manifest = ET.parse(ROOT/'packaging/flash/CFW.manifest')
            manifest.find('name').text = name
            manifest.find('file').text = base+'.so'
            manifest.find('config/parameters/DescFile').text = desc
            files[base+'.so'] = so.read_bytes()
            files[base+'.manifest'] = ET.tostring(manifest.getroot(), encoding='utf-8', xml_declaration=True)
            ET.indent(page)
            files[desc] = (b'<?xml version="1.0" encoding="utf-8"?>\n' +
                           ET.tostring(page.getroot(), encoding='utf-8') + b'\n')
        for path, data in files.items():
            if path.endswith('.manifest'):
                app = ET.fromstring(data)
                if app.findtext('file') not in files:
                    raise ValueError('Missing ELF for '+path)
                root = ET.fromstring(files[app.findtext('config/parameters/DescFile')])
                ids = [e.get('id') for e in root.iter() if 'id' in e.attrib and e.tag != 'property']
                if len(ids) != len(set(ids)):
                    raise ValueError('Duplicate ID in '+path)
                for key, group in [('model','models'), ('textModel','models'), ('action','actions')]:
                    known = {item.get('id') for item in root.find('pluginApp/'+group)}
                    for e in root.iter():
                        if key in e.attrib and e.get(key) not in known:
                            raise ValueError('Unknown '+key+' in '+path)
        with zipfile.ZipFile(out/'player.zip','w',zipfile.ZIP_DEFLATED) as z:
            for path,data in files.items():
                z.writestr('rootfs'+path,data)
            z.writestr('sha256.json', json.dumps(
                {k:hashlib.sha256(v).hexdigest() for k,v in files.items()}, indent=2))
    print('SH4 player lab:',out/'player.zip')


if __name__ == '__main__':
    main()
