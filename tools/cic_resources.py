"""Local read-only index of CIC HIGH HMI resources. No firmware bundled."""
import hashlib
import csv
import json
import re
import argparse
import xml.etree.ElementTree as ET
from PIL import Image


def resources(blob):
    if blob[:2] != b'\x07\x03' or blob[6:10] != b'\xef\xbe\xad\xde':
        raise ValueError('unsupported database')
    offset, length = struct.unpack_from('>II', blob, 18)
    if offset + length != len(blob):
        raise ValueError('invalid directory bounds')
    table = unpack(blob[offset:])
    count, = struct.unpack_from('<I', table)
    if count*12+4 != len(table):
        raise ValueError('invalid directory')
    entries = {}
    for key, start, size in struct.iter_unpack('<III', table[4:]):
        ident, flag = key >> 16, key & 65535
        if flag not in (0, 2) or ident in entries or start+size > offset:
            raise ValueError('invalid resource entry')
        entries[ident] = (flag, start, size)
    high = sorted(i for i in entries if i >= 55000)
    if {i-55000 for i in high} != set(entries)-set(high):
        raise ValueError('unpaired identifiers')
    for ident in high:
        flag, start, size = entries[ident]
        meta, pos, n = entries[ident-55000]
        if meta or n != 5:
            raise ValueError('invalid metadata')
        h, w, fmt = struct.unpack_from('>HHB', blob, pos)
        data = blob[start:start+size]
        raw = unpack(data) if flag else data
        header = struct.unpack_from('<2s6HBB', raw)
        if header != (b'DM', w,h,0,0,w,h,fmt,2 if fmt == 8 else 1):
            raise ValueError(f'wrong DM header {ident}')
        yield ident, start, size, w, h, fmt, bytes(raw[16:])


def bitmap(w,h,fmt,pixels):
    if fmt not in (4,8,9) or len(pixels) != w*h*(1 if fmt == 4 else 4):
        raise ValueError('invalid bitmap')
    if fmt == 4:
        im = Image.new('RGBA',(w,h),'white')
        im.putalpha(Image.frombytes('L',(w,h),pixels))
        return im
    return Image.frombytes('RGBA',(w,h),pixels,'raw','BGRA')


import struct
from pathlib import Path


def unpack(data):
    """NRV2D, MSB first, with a little endian expanded byte count."""
    size, = struct.unpack_from('<I', data)
    if size > 8388608:
        raise ValueError('oversized resource')
    stream = iter(data[4:])
    mask = 0
    flags = 0

    def bit():
        nonlocal mask, flags
        if not mask:
            flags = next(stream)
            mask = 128
        val = int(bool(flags & mask))
        mask >>= 1
        return val

    out = bytearray()
    last = 1
    while True:
        while bit():
            if len(out) >= size:
                raise ValueError('literal overflow')
            out.append(next(stream))
        code = 1
        while True:
            code = 2*code + bit()
            if code > 0x1000002:
                raise ValueError('invalid prefix')
            if bit():
                break
            code = 2*(code-1) + bit()
        if code == 2:
            high = bit()
        else:
            value = (code-3)*256 + next(stream)
            if value == 0xffffffff:
                break
            high = 1 - (value & 1)
            last = (value >> 1) + 1
        count = 2*high + bit()
        if not count:
            count = 1
            while True:
                count = 2*count + bit()
                if count > size:
                    raise ValueError('invalid match')
                if bit():
                    break
            count += 2
        count += 1 + (last > 1280)
        if last > len(out) or len(out)+count > size:
            raise ValueError('match outside resource')
        start = len(out) - last
        chunk = out[start:start+count]
        out.extend((chunk*((count+len(chunk)-1)//len(chunk)))[:count])
    if len(out) != size or next(stream, None) is not None:
        raise ValueError('size mismatch')
    return out

BASE = 0x10000000
# Visual families, deliberately broad. Ranges refer to this extraction only.
GROUPS = [
    (55945,'Marcos y fondos'), (56029,'Vehículo y modos'), (56085,'Asientos y vehículo'),
    (56200,'Señales y avisos'), (56399,'Comunicación y entrada'), (56500,'Mandos y flechas'),
    (56583,'Mapa y POI'), (56739,'Servicios y fuentes'), (56942,'Navegación y tráfico'),
    (57003,'Menú y mensajes'), (57026,'Multimedia'), (57316,'Vehículo y testigos'),
    (57395,'Categorías y contactos'), (57722,'Controles y biseles'),
    (58029,'Fondos y paneles'), (58163,'Flechas e indicadores'),
    (58345,'Climatización y estado'), (58499,'Mapa y brújula'),
    (58682,'Controles y fondos'), (60069,'Servicios y vehículo'),
    (60452,'Paneles y estado'), (60524,'Multimedia y comunicación'),
    (60699,'Vehículo y transmisión'), (60835,'Climatización y paneles'),
    (61027,'Instrumentación'), (61245,'Indicadores y servicios'), (65535,'Climatización y vehículo')]


def read_xml(folder):
    refs, rules = {}, []
    for path in sorted(folder.rglob('*.xml')):
        root = ET.parse(path)
        source = path.relative_to(folder).as_posix()
        lines = path.read_text(encoding='utf-8-sig').splitlines()
        for rule in root.iter('rule'):
            control = rule.find('Control')
            kind = rule.get('type')
            variant = rule.get('applicationType') or rule.get('actionType') or rule.get('modelType') or 'base'
            entry = rule.find('.//entryPointEffect')
            rules.append(dict(tipo=kind, variante=variant,
                              clase=control.get('class') if control is not None else '',
                              peer=rule.findtext('Control/Peer/id',''),
                              lista=entry.get('entryListID') if entry is not None else '',
                              activo=int(entry.get('iconActiveID'))-BASE if entry is not None else '',
                              inactivo=int(entry.get('iconInactiveID'))-BASE if entry is not None else '',
                              linea=next((i for i,s in enumerate(lines,1)
                                         if '<rule ' in s and all(f'{k}="{v}"' in s for k,v in rule.attrib.items())),0)))
        context = ''
        for no, line in enumerate(lines,1):
            if '<rule ' in line:
                context = ' '.join(re.findall(r'(?:type|applicationType|modelType)="([^"]+)"',line))
            for key, raw in re.findall(r'\b(imageId|iconActiveID|iconInactiveID|active|inactive)="(\d+)"', line):
                num = int(raw)
                if not num or (key in ('active','inactive') and '<icon ' not in line):
                    continue
                ident = num-BASE if num >= BASE else num
                refs.setdefault(ident,[]).append(f'{source}:{no} {context} {key}={raw}')
    return refs,rules


def write_csv(path, records):
    with path.open('w',encoding='utf-8-sig',newline='') as fp:
        writer = csv.DictWriter(fp,fieldnames=list(records[0]),delimiter=';',lineterminator='\n')
        writer.writeheader()
        writer.writerows(records)


def main():
    import base64
    import io
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ro', type=Path, help='Hmi/data/ro')
    parser.add_argument('--out',type=Path,default=Path('out/cic-catalog'))
    args = parser.parse_args()
    db = (args.ro/'ResDB.bitmap').read_bytes()
    fingerprint = hashlib.sha256(db).hexdigest()
    refs,rules = read_xml(args.ro)
    names = {}
    for line in Path(__file__).with_name('cic_icon_names.txt').read_text(encoding='utf8').splitlines():
        if line and not line.startswith('#'):
            key,label = line.split(' ',1)
            names[int(key)] = label
    out = args.out
    out.mkdir(parents=True,exist_ok=True)
    records, previews, seen = [], {}, {}
    for ident,offset,size,w,h,fmt,pixels in resources(db):
        im = bitmap(w,h,fmt,pixels)
        digest = hashlib.sha256(struct.pack('<HHB',w,h,fmt)+pixels).hexdigest()
        first = seen.setdefault(digest,ident)
        if first == ident:
            buffer = io.BytesIO()
            im.thumbnail((144,110),Image.Resampling.LANCZOS)
            im.save(buffer,'PNG')
            previews[first] = base64.b64encode(buffer.getvalue()).decode('ascii')
        group = next(group for end,group in GROUPS if ident <= end)
        records.append(dict(imageId=ident, ficha=ident-55000, handle=BASE+ident,
                            hex=f'0x{BASE+ident:08X}', ancho=w, alto=h, formato=fmt,
                            grupo=group, nombre=names.get(ident,''), primero=first,
                            offset=offset, bytes=size, referencias=' | '.join(refs.get(ident,[]))))
    missing = (set(names)|set(refs)) - {item['imageId'] for item in records}
    if missing:
        print('IDs without bitmap:',sorted(missing))
    write_csv(out/'iconos.csv',records)
    write_csv(out/'componentes.csv',rules)
    template = Path(__file__).with_name('cic_catalog.html').read_text(encoding='utf8')
    data = json.dumps(dict(rows=records,pics=previews,rules=rules,sha=fingerprint),
                      ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    (out/'index.html').write_text(template.replace('/*DATA*/',data),encoding='utf8')
    print(f'{len(records)} images, {len(seen)} unique, {len(names)} labels, '
          f'{len(refs)} referenced IDs, {sum(map(len,refs.values()))} references, {len(rules)} rules')
    print(fingerprint)


if __name__ == '__main__':
    main()
