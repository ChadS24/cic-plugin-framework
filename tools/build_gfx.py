#!/usr/bin/env python3
"""Build standalone LVGL demo or run real LVGL against a host framebuffer.

No deployment. QNX link stubs are excluded from both the package and zip.
"""
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

from build import ROOT, Tool, stub_lib
from check_elf import Elf, EM_SH
from fetch_lvgl import LOCK, prepare

GF_LIB = 'libgf.so.1'
LMGR_LIB = 'libproject_qnxapp_collect_srvlayermanager_client.so'
PROVIDERS = {
    GF_LIB: {'gf_dev_attach', 'gf_dev_detach', 'gf_display_attach', 'gf_display_detach',
             'gf_surface_attach_by_sid', 'gf_surface_get_info', 'gf_surface_free',
             'gf_surface_attach', 'gf_context_create', 'gf_context_free', 'gf_context_set_surface',
             'gf_draw_begin', 'gf_draw_end', 'gf_draw_flush', 'gf_draw_blit2',
             'gf_draw_rect', 'gf_context_set_fgcolor'},
    LMGR_LIB: {'lmgrComponentConnect', 'lmgrComponentDisconnect', 'lmgrRegisterDisplayable',
               'lmgrUnregisterDisplayable', 'lmgrGetVfb', 'lmgrUpdateVfb', 'lmgrShowDisplayables'},
}
OWN = ['src/gfx/pixels.c', 'src/gfx/lmgr.c', 'src/gfx/demo.c', 'src/gfx/splash.c']


def check_executable(path):
    elf = Elf(path)
    if (elf.cls, elf.endian, elf.machine, elf.type) != (1, 1, EM_SH, 2):
        raise ValueError('gfx must be ELF32 little-endian SH ET_EXEC')
    import struct
    entry, = struct.unpack_from('<I', elf.d, 24)
    if not entry:
        raise ValueError('gfx entrypoint is zero')
    allowed = {'libc.so.2', 'libm.so.2'} | set(PROVIDERS)
    needed = set(elf.needed())
    if not needed <= allowed or not set(PROVIDERS) <= needed:
        raise ValueError(f'unexpected/missing NEEDED libraries: {sorted(needed)}')
    return sorted(needed)


def compile_sources(host, dependency, sources):
    out = ROOT / ('out/gfx-host' if host else 'out/gfx-build')
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-std=gnu99', '-Os', '-Wall', '-DLV_CONF_INCLUDE_SIMPLE',
             '-I' + str(ROOT / 'src/gfx'), '-I' + str(ROOT / 'src'), '-I' + str(dependency)]
    if not host:
        flags += ['-m4', '-ml', '-D_QNX_SOURCE']
    own = OWN + ([] if host else ['src/gfx/qnx_backend.c', 'src/gfx/main.c'])
    all_sources = [ROOT / s for s in own] + sources
    if host:
        all_sources += [ROOT / 'tests/host/test_gfx_demo.c']
    tool = None if host else Tool()
    diagnostics = []
    objects = []
    for i, source in enumerate(all_sources):
        obj = out / f'{i:03d}_{source.stem}.o'
        args = flags + ['-c', str(source), '-o', str(obj)]
        if host:
            result = subprocess.run(['gcc', *args], capture_output=True, text=True)
            diagnostics.append(result.stdout + result.stderr)
            if result.returncode:
                raise RuntimeError(f'{source}:\n{result.stdout}{result.stderr}')
        else:
            diagnostics.append(tool.run('ntosh-gcc-3.3.5', args))
        objects.append(obj)
        if i % 30 == 0:
            print(f'compile {i + 1}/{len(all_sources)}: {source.name}', flush=True)
    (out / 'compile.log').write_text(''.join(diagnostics), encoding='utf-8')
    response = out / 'objects.rsp'
    response.write_text('\n'.join('"' + p.as_posix() + '"' for p in objects))
    binary = out / ('test_gfx_demo.exe' if host else 'cicfw-gfx')
    if host:
        subprocess.run(['gcc', '@' + str(response), '-lm', '-o', str(binary)], check=True)
        (ROOT / 'out/host').mkdir(exist_ok=True)
        subprocess.run([str(binary)], cwd=ROOT, check=True)
    else:
        stubs = out / 'stubs'
        stubs.mkdir(exist_ok=True)
        libs = [stub_lib(tool, stubs, name, symbols) for name, symbols in PROVIDERS.items()]
        # This GCC 3.3 driver does not expand @response files. Relative paths
        # keep the command below the Windows command-line limit.
        print(tool.run('ntosh-gcc-3.3.5', ['-m4', '-ml',
                                          *[p.relative_to(ROOT).as_posix() for p in objects], *libs,
                                          '-lm', '-o', binary]))
        tool.run('ntosh-strip', [binary])
        print('ELF checks:', ', '.join(check_executable(binary)))
    return binary


def package(binary, dependency):
    package_dir = ROOT / 'out/gfx-package/CICFW_GFX'
    package_dir.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(binary, package_dir / 'cicfw-gfx')
    for name in ('run.sh', 'restore.sh'):
        shutil.copyfile(ROOT / 'packaging/gfx' / name, package_dir / name)
    shutil.copyfile(ROOT / 'docs/develop/lvgl-standalone.md', package_dir / 'README.md')
    shutil.copyfile(dependency / 'LICENCE.txt', package_dir / 'LVGL-LICENCE.txt')
    shutil.copyfile(ROOT / 'tools/lvgl.lock.json', package_dir / 'lvgl.lock.json')
    expected = {'cicfw-gfx', 'run.sh', 'restore.sh', 'README.md', 'LVGL-LICENCE.txt', 'lvgl.lock.json'}
    if {p.name for p in package_dir.iterdir()} != expected:
        raise ValueError('unexpected files in gfx package (stale output? inspect out/gfx-package)')
    receipt = ['CICFW LVGL demo: BUILD/HOST ONLY, not a vehicle test',
               f'LVGL {LOCK["version"]}, commit {LOCK["commit"]}',
               'ELF: SH4/32/LE/ET_EXEC; imports: ' + ', '.join(check_executable(binary)),
               'flash added: 0 bytes; no BMW libraries, firmware or link stubs included']
    for p in sorted(package_dir.iterdir()):
        data = p.read_bytes()
        receipt.append(f'{len(data):8d} {hashlib.sha256(data).hexdigest()} {p.name}')
    receipt_path = ROOT / 'out/gfx-package/receipt.txt'
    receipt_path.write_text('\n'.join(receipt) + '\n', encoding='utf-8')
    zip_path = ROOT / 'out/cicfw-gfx-demo.zip'
    with zipfile.ZipFile(zip_path, 'w', compression=zipfile.ZIP_DEFLATED) as z:
        for p in sorted(package_dir.iterdir()):
            info = zipfile.ZipInfo('CICFW_GFX/' + p.name, date_time=(1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = (0o100755 if p.name == 'cicfw-gfx' or p.suffix == '.sh' else 0o100644) << 16
            z.writestr(info, p.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
        info = zipfile.ZipInfo('receipt.txt', date_time=(1980, 1, 1, 0, 0, 0))
        info.create_system = 3
        info.external_attr = 0o100644 << 16
        z.writestr(info, receipt_path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
    print('\n'.join(receipt))
    print('Package:', zip_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host-test', action='store_true')
    args = parser.parse_args()
    dependency, sources = prepare()
    print(f'LVGL {LOCK["version"]}: {LOCK["commit"]}', flush=True)
    binary = compile_sources(args.host_test, dependency, sources)
    if not args.host_test:
        package(binary, dependency)


if __name__ == '__main__':
    main()
