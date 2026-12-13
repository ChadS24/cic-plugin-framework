#!/usr/bin/env python3
"""Cross-build SH4 del bootstrap (flash) y runtime de prueba (HDD).

Emite out/pkg/{flash,hdd} y out/receipt.txt. No despliega nada al vehículo.
Toolchain: QNX 6.3 ntosh-*-3.3.5 (QNX_HOST/QNX_TARGET), igual que cic-aa-plugin.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import check_elf  # noqa: E402
from encdec_sh import transform  # noqa: E402

# Bibliotecas reales en el coche: solo se generan stubs de enlace (nunca se empaquetan).
PROVIDERS = {
    'libCoreFramework.A.so': {
        '_ZN3bmw11BasicStringIcEC1EPKc',
        '_ZN3bmw11BasicStringIcED1Ev',
    },
    'libAppFramework.A.so': {
        '_ZN3bmw9PluginAppC1ERNS_11IDispatcherENS_11BasicStringIcEERKNS_6BundleES7_',
        '_ZN3bmw9PluginApp10addHandlerEjRKNS_8DelegateIbRKNS_6ParcelEvvvEE',
        '_ZN3bmw9PluginApp10addHandlerEjjRKNS_8DelegateIbRKNS_6ParcelEvvvEE',
        '_ZN3bmw9PluginApp11updateModelEjPKc',
    },
    'libecpp-ne.so.4': {'_Znwj'},
}
RUNTIME_SOURCES = ['src/runtime/runtime.c', 'src/runtime/cic_hmi.c', 'src/runtime/menu.c',
                   'src/runtime/catalog.c', 'src/runtime/plugin_ini.c', 'src/runtime/modules.c',
                   'src/runtime/requests.c', 'src/runtime/log.c']
CFLAGS = ['-m4', '-ml', '-fPIC', '-Os', '-I' + str(ROOT / 'include'), '-I' + str(ROOT / 'src')]
CXXFLAGS = CFLAGS + ['-fno-exceptions', '-fno-rtti', '-fcheck-new']


def exe(name):
    return name + '.exe' if os.name == 'nt' else name


class Tool:
    def __init__(self):
        self.host = Path(os.environ.get('QNX_HOST', 'C:/QNX630/host/win32/x86'))
        self.target = Path(os.environ.get('QNX_TARGET', 'C:/QNX630/target/qnx6'))
        self.bin = self.host / 'usr/bin'
        if not (self.bin / exe('ntosh-gcc-3.3.5')).exists():
            raise SystemExit(f'QNX SH toolchain not found in {self.bin} (set QNX_HOST)')
        self.env = os.environ.copy()
        self.env.update(QNX_HOST=str(self.host), QNX_TARGET=str(self.target))
        self.env['PATH'] = str(self.bin) + os.pathsep + self.env['PATH']
        self.libc = self.target / 'shle/lib/libc.so.2'
        self.libgcc = self.host / 'usr/lib/gcc-lib/sh-unknown-nto-qnx6.3.0/3.3.5/pic/libgcc.a'

    def run(self, tool, args):
        cmd = [str(self.bin / exe(tool))] + [str(a) for a in args]
        for _ in range(10):  # el toolchain cygwin falla a veces en fork
            r = subprocess.run(cmd, env=self.env, capture_output=True, text=True)
            if r.returncode == 0:
                return r.stdout + r.stderr
            if not any(k in r.stderr for k in ('fork', 'heap allocated', 'died')):
                break
            time.sleep(0.3)
        raise SystemExit(f'FAILED: {" ".join(cmd)}\n{r.stdout}{r.stderr}')


def stub_lib(t, out, soname, names):
    asm = out / (soname + '.s')
    asm.write_text('.text\n.align 2\n' + ''.join(
        f'.global {n}\n.type {n},@function\n{n}:\n .long 0\n' for n in sorted(names)))
    t.run('ntosh-as', ['-little', '-o', out / (soname + '.o'), asm])
    t.run('ntosh-ld', ['-EL', '-shared', '-soname', soname, '-o', out / soname, out / (soname + '.o')])
    return out / soname


def link(t, out_so, soname, objs, libs):
    t.run('ntosh-ld', ['-EL', '-shared', '-soname', soname, '-z', 'defs', '-o', out_so]
          + objs + libs + [t.libc, t.libgcc])
    t.run('ntosh-strip', [out_so])
    return out_so


def reserved_ids():
    import re
    text = (ROOT / 'src/bootstrap/reserved.h').read_text()
    v = {k: int(n) for k, n in re.findall(r'#define (CF_\w+)\s+(\d+)u', text)}
    actions = {v['CF_ACTION_OPEN']} | set(range(v['CF_ACTION_FIRST'], v['CF_ACTION_FIRST'] + v['CF_ACTION_COUNT']))
    data = {int(i): t for i, t in re.findall(r'^\s*\*\s+(\d{3})\s+(\S+)\s+(?:xml|bin)\s*$', text, re.M)}
    expect = set(range(v['CF_DATA_FIRST'], v['CF_DATA_FIRST'] + v['CF_DATA_COUNT']))
    if set(data) != expect:
        raise SystemExit(f'reserved.h CF_DATA_TYPES table {sorted(data)} != range {sorted(expect)}')
    start = v['CF_MODEL_NATIVE_FIRST']
    return actions, {v['CF_MODEL_STATUS']} | set(range(start, start + v['CF_MODEL_NATIVE_COUNT'])), data, v


def check_xml(path):
    """raAction/raDataModel del XML == IDs reservados del bootstrap."""
    import xml.etree.ElementTree as ET
    root = ET.parse(path).getroot()
    xa = {int(e.get('id')) for e in root.iter('raAction')}
    xm = {int(e.get('id')) for e in root.iter('raDataModel')}
    actions, models, data, ids = reserved_ids()
    xd = {int(e.get('id')): e.get('modelType') for e in root.iter('raDataRequestModel')}
    errs = []
    state = str(ids['CF_STATE_NATIVE'])
    event = str(ids['CF_EVENT_TO_NATIVE'])
    page = root.find(f".//toolbarHmiState[@id='{state}']")
    link = root.find(f".//actionEvent[@id='{event}']")
    if page is None or link is None or root.find(
            f".//hmiAction[@id='{link.get('action')}'][@target='{state}']") is None:
        errs.append('CFW.xml native page navigation missing')
    else:
        radio = str(ids['CF_MODEL_RADIO'])
        if root.find(f".//raBoolModel[@id='{radio}']") is None or page.find(
                f"./components/radiobutton[@model='{radio}']") is None:
            errs.append('CFW.xml native radio missing')
        refs = {int(e.get(k)) for e in page.iter()
                for k in ('model', 'textModel', 'tooltipModel') if k in e.attrib}
        images = {int(e.get('id')) for e in root.iter('imageIdModel')}
        if refs != (models - {ids['CF_MODEL_STATUS']}) | images | {
                int(radio), ids['CF_MODEL_APPLIST']}:
            errs.append('CFW.xml native model bindings invalid')
        if [b.get('action') for b in page.iter('button')] != ['113','115','116','117']:
            errs.append('CFW.xml native buttons invalid')
    if xd != data:
        errs.append(f'CFW.xml raDataRequestModel {sorted(set(xd.items()) ^ set(data.items()))} out of sync with reserved.h')
    if xa != actions:
        errs.append(f'CFW.xml raAction {sorted(xa ^ actions)} out of sync with reserved.h')
    if xm != models:
        errs.append(f'CFW.xml raDataModel {sorted(xm ^ models)} out of sync with reserved.h')
    return errs


def version():
    import re
    m = re.search(r'#define CF_VERSION_TEXT "CFW ([^"]+)"', (ROOT / 'src/runtime/runtime.c').read_text(encoding='utf-8'))
    return m.group(1) if m else '0'


SLOTS = ('R00', 'R01', 'R02', 'R03')
SLOT_MENUS = ('Multimedia', 'VehicleInformation', 'Settings', 'Navigation', 'Radio',
              'Phone', 'OnlineServices', 'Addressbook')


def descriptor(menu, title):
    """CFW.xml with the BMW section and entry title of one flash instance."""
    import xml.etree.ElementTree as ET
    root = ET.parse(ROOT / 'packaging/flash/CFW.xml').getroot()
    app = root.find('pluginApp')
    app.set('applicationType', menu)
    app.set('text', title)
    for state in app.find('hmiStates'):
        if state.get('text') == 'Apps':
            state.set('text', title)
    return b'<?xml version="1.0" encoding="utf-8"?>\n' + ET.tostring(root, encoding='utf-8') + b'\n'


def stage_usb(pkg, cfwtool):
    """Raíz del USB de instalación (como el de AA): copie_scr.sh codificado + CFW/ + plugins/.
    Copia también un zip en out/CFW-<versión>-usb.zip para extraer en la raíz de un FAT32."""
    import zipfile
    usb = pkg / 'usb'
    pay = usb / 'CFW'
    pay.mkdir(parents=True, exist_ok=True)
    for n in ('CFW.so', 'CFW.xml', 'CFW.manifest'):
        shutil.copyfile(pkg / 'flash/CFW' / n, pay / n)
    for n in ('runtime.so', 'pkg.sh', 'libcicfw-gfx.so', 'libcicfw-lvgl8.so.1', 'libcicfw-ui.so.1', 'LVGL-LICENCE.txt'):
        shutil.copyfile(pkg / 'hdd/cicfw' / n, pay / n)
    shutil.copyfile(cfwtool, pay / 'cfwtool')
    for p in (pkg / 'slots').iterdir():
        shutil.copyfile(p, pay / p.name)
    # Splash del instalador = binario LVGL (build_gfx.py) en modo --progress.
    gfx_bin = ROOT / 'out/gfx-package/CICFW_GFX/cicfw-gfx'
    if gfx_bin.is_file():
        shutil.copyfile(gfx_bin, pay / 'cfwsplash')
    else:
        print('AVISO: sin out/gfx-package (python tools/build_gfx.py): instalador sin splash')
    ver = version()
    script = (ROOT / 'packaging/installer/copie_scr.plain.sh').read_text(encoding='utf-8')
    script = script.replace('@VERSION@', ver).replace('\r\n', '\n').encode('utf-8')
    (usb / 'copie_scr.sh').write_bytes(transform(script))
    (usb / 'LEEME.TXT').write_bytes((
        'CFW ' + ver + ': extraer todo en la raiz de un USB FAT32.\r\n'
        'Insertar con el CIC ya arrancado. Informe: CFWINSTALL.TXT. Reinicia solo si cambia algo.\r\n'
        'Desinstalar: crear un archivo vacio CFW/uninstall (y CFW/uninstall_apps para borrar apps).\r\n'
        'Plugins: carpeta plugins/; se instalan desde Ajustes > Ajustes CFW.\r\n'
        'Cada plugin tiene su entrada en la seccion de plugin.ini (menu=); volver a\r\n'
        'insertar este USB tras instalar uno nuevo para crear su entrada (max. 4).\r\n'
        'Requiere REMOTE_HMI activo (como AAPlugin).\r\n').encode('ascii'))
    rel = ROOT / 'out' / f'CFW-{ver}-usb.zip'
    files = sorted(p for p in usb.rglob('*') if p.is_file())
    with zipfile.ZipFile(rel, 'w', zipfile.ZIP_DEFLATED) as z:
        for p in files:
            info = zipfile.ZipInfo(p.relative_to(usb).as_posix())
            info.compress_type = zipfile.ZIP_DEFLATED
            exe = p.name in ('cfwtool', 'cicfw-gfx') or p.suffix == '.sh'
            info.external_attr = (0o100755 if exe else 0o100644) << 16
            z.writestr(info, p.read_bytes())
    print(f'USB: {usb}  zip: {rel}')
    return usb


def check_usb(usb):
    errs = []
    need = ['copie_scr.sh', 'CFW/cfwtool', 'CFW/CFW.so', 'CFW/CFW.xml', 'CFW/CFW.manifest',
            'CFW/runtime.so', 'CFW/pkg.sh', 'CFW/libcicfw-gfx.so',
            'CFW/libcicfw-lvgl8.so.1', 'CFW/libcicfw-ui.so.1', 'CFW/LVGL-LICENCE.txt',
            'CFW/slot.xml', 'CFW/slot.manifest'] + [f'CFW/{n}.so' for n in SLOTS]
    for n in need:
        if not (usb / n).is_file():
            errs.append(f'usb missing {n}')
    plain = transform((usb / 'copie_scr.sh').read_bytes())
    if not plain.startswith(b'#!/bin/ksh') or b'@VERSION@' in plain or b'\r' in plain:
        errs.append('copie_scr.sh does not decode to the installer script')
    return errs


def main():
    from build_ui import build as build_components
    ui_so, lvgl_sdk = build_components()
    lvgl_so=lvgl_sdk/'lib/sh4/libcicfw-lvgl8.so.1'
    t = Tool()
    out = ROOT / 'out'
    b = out / 'build'
    stubs = b / 'stubs'
    for d in (b, stubs):
        d.mkdir(parents=True, exist_ok=True)

    loader_o = b / 'loader.o'
    t.run('ntosh-gcc-3.3.5', CFLAGS + ['-c', ROOT / 'src/bootstrap/loader.c', '-o', loader_o])
    # Ajustes CFW (Settings) + per-plugin slots generated by the USB installer.
    settings_h = b / 'settings_target.h'
    settings_h.write_text('#define CF_TARGET "@settings"\n', encoding='ascii')
    boot_o = b / 'bootstrap.o'
    t.run('ntosh-g++-3.3.5', CXXFLAGS + ['-DCF_ROUTES', '-include', settings_h,
          '-c', ROOT / 'src/bootstrap/bootstrap.cpp', '-o', boot_o])
    slot_o = b / 'bootstrap_slot.o'
    t.run('ntosh-g++-3.3.5', CXXFLAGS + ['-DCF_ROUTES', '-c', ROOT / 'src/bootstrap/bootstrap.cpp',
          '-o', slot_o])
    stub_libs = [stub_lib(t, stubs, so, names) for so, names in PROVIDERS.items()]
    input_o = b / 'input.o'
    t.run('ntosh-gcc-3.3.5', CFLAGS + ['-c', ROOT / 'src/runtime/input.c', '-o', input_o])
    input_map_o=b / 'input_map.o'
    t.run('ntosh-gcc-3.3.5',CFLAGS+['-c',ROOT / 'src/bootstrap/input_map.c','-o',input_map_o])
    cf_so = link(t, b / 'CFW.so', 'CFW.so', [boot_o, loader_o, input_o,input_map_o], stub_libs)
    slot_sos = [link(t, b / (n + '.so'), n + '.so', [slot_o, loader_o, input_o, input_map_o], stub_libs)
                for n in SLOTS]

    # Public graphics provider: no LVGL, no dependency on the demo executable.
    from build_gfx import PROVIDERS as GFX_PROVIDERS
    gfx_objs=[]
    for name in ('sdk', 'qnx_backend', 'lmgr', 'pixels'):
        obj=b / ('sdk_' + name + '.o')
        # CF_GFXDIAG: temporary car diagnosis of the white LVGL screen (apps only,
        # the installer splash from build_gfx.py is built without it).
        t.run('ntosh-gcc-3.3.5', CFLAGS + ['-std=gnu99', '-D_QNX_SOURCE', '-DCF_GFXDIAG',
              '-c', ROOT / ('src/gfx/' + name + '.c'), '-o', obj])
        gfx_objs.append(obj)
    gfx_stubs=[stub_lib(t,stubs,name,symbols) for name,symbols in GFX_PROVIDERS.items()]
    gfx_so=link(t,b / 'libcicfw-gfx.so','libcicfw-gfx.so',gfx_objs,gfx_stubs)

    rt_objs = []
    for n in RUNTIME_SOURCES:
        o = b / (Path(n).stem + '.o')
        t.run('ntosh-gcc-3.3.5', CFLAGS + ['-DCF_ROUTES', '-c', ROOT / n, '-o', o])
        rt_objs.append(o)
    rt_so = link(t, b / 'runtime.so', 'runtime.so', rt_objs, [])
    tool_o = b / 'cfwtool.o'
    t.run('ntosh-gcc-3.3.5', ['-m4', '-ml', '-Os', '-Wall', '-c', ROOT / 'src/tools/cfwtool.c', '-o', tool_o])
    cfwtool = b / 'cfwtool'
    t.run('ntosh-gcc-3.3.5', ['-m4', '-ml', tool_o, '-o', cfwtool])
    t.run('ntosh-strip', [cfwtool])
    demo_o = b / 'native_demo.o'
    t.run('ntosh-gcc-3.3.5', CFLAGS + ['-c', ROOT / 'examples/native-demo/native_demo.c', '-o', demo_o])
    demo_so = link(t, b / 'native_demo.so', 'native_demo.so', [demo_o], [])

    pkg = out / 'pkg'
    if pkg.exists():
        shutil.rmtree(pkg)
    flash, hdd = pkg / 'flash/CFW', pkg / 'hdd/cicfw'
    flash.mkdir(parents=True)
    hdd.mkdir(parents=True)
    shutil.copyfile(cf_so, flash / 'CFW.so')
    (flash / 'CFW.xml').write_bytes(descriptor('Settings', 'Ajustes CFW'))
    shutil.copyfile(ROOT / 'packaging/flash/CFW.manifest', flash / 'CFW.manifest')
    slots = pkg / 'slots'
    slots.mkdir()
    for n, so in zip(SLOTS, slot_sos):
        shutil.copyfile(so, slots / (n + '.so'))
    (slots / 'slot.xml').write_bytes(descriptor('Multimedia', '@TITLE@').replace(
        b'applicationType="Multimedia"', b'applicationType="@MENU@"'))
    (slots / 'slot.manifest').write_bytes((ROOT / 'packaging/flash/CFW.manifest').read_bytes()
        .replace(b'<name>CFW</name>', b'<name>@NAME@</name>')
        .replace(b'Plugins/CFW/CFW.', b'Plugins/@NAME@/@NAME@.'))
    shutil.copyfile(rt_so, hdd / 'runtime.so')
    shutil.copyfile(gfx_so,hdd / 'libcicfw-gfx.so')
    shutil.copyfile(gfx_so,lvgl_sdk / 'lib/sh4/libcicfw-gfx.so')
    shutil.copyfile(lvgl_so, hdd / 'libcicfw-lvgl8.so.1')
    shutil.copyfile(ui_so, hdd / 'libcicfw-ui.so.1')
    shutil.copyfile(lvgl_sdk / 'LVGL-LICENCE.txt', hdd / 'LVGL-LICENCE.txt')
    shutil.copyfile(ROOT / 'packaging/hdd/pkg.sh', hdd / 'pkg.sh')
    # USB de ejemplo: /plugins/lvgl-demo = paquete gfx (build_gfx.py) + plugin.ini.
    gfx = out / 'gfx-package/CICFW_GFX'
    if gfx.is_dir():
        demo = pkg / 'usb/plugins/lvgl-demo'
        shutil.copytree(gfx, demo)
        shutil.copyfile(ROOT / 'packaging/plugins/lvgl-demo/plugin.ini', demo / 'plugin.ini')

    nd = pkg / 'usb/plugins/native-demo'
    nd.mkdir(parents=True)
    shutil.copyfile(demo_so, nd / 'native_demo.so')
    shutil.copyfile(ROOT / 'examples/native-demo/plugin.ini', nd / 'plugin.ini')

    usb_files = stage_usb(pkg, cfwtool)

    errors = check_elf.check_bootstrap(flash / 'CFW.so', set(PROVIDERS))
    for n in SLOTS:
        errors += check_elf.check_bootstrap(pkg / 'slots' / (n + '.so'), set(PROVIDERS))
    slot_xml = pkg / 'slots/slot.xml'
    errors += check_xml(flash / 'CFW.xml')
    test_xml = b / 'slot-check.xml'
    test_xml.write_bytes(slot_xml.read_bytes().replace(b'@MENU@', b'Multimedia').replace(b'@TITLE@', b'X'))
    errors += ['slot.xml: ' + e for e in check_xml(test_xml)]
    errors += check_elf.check_runtime(hdd / 'runtime.so')
    gfx_elf=check_elf.Elf(hdd / 'libcicfw-gfx.so')
    errors += check_elf.common(gfx_elf)
    if not gfx_elf.symbols().get('cicfw_gfx_query'):
        errors.append('graphics SDK query not exported')
    if not set(gfx_elf.needed()) <= check_elf.SYSTEM_LIBS | set(GFX_PROVIDERS):
        errors.append('unexpected graphics SDK dependencies')
    errors += check_elf.check_module(nd / 'native_demo.so')
    total, lines = 0, []
    for p in sorted(pkg.rglob('*')):
        if p.is_file():
            data = p.read_bytes()
            if 'flash' in p.parts:
                total += len(data)
            lines.append(f'{len(data):8d}  {hashlib.sha256(data).hexdigest()}  {p.relative_to(pkg).as_posix()}')
    errors += check_usb(usb_files)
    if total > check_elf.FLASH_BUDGET:
        errors.append(f'flash total {total} > {check_elf.FLASH_BUDGET}')
    receipt = ['CIC framework build receipt (build only: NOT a car test)',
               *lines, f'flash total bytes: {total} / {check_elf.FLASH_BUDGET}',
               'checks: ' + ('OK' if not errors else 'FAIL'), *errors]
    (out / 'receipt.txt').write_text('\n'.join(receipt) + '\n')
    print('\n'.join(receipt))
    if not errors:
        import json
        from build_lvgl import write_manifest
        previous=json.loads((lvgl_sdk/'lvgl-sdk.json').read_text())
        write_manifest(lvgl_sdk,previous['revision'],previous['dirty_headers'],
                       previous['contract'],previous['build_inputs'])
        from export_sdk import export
        export()
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
