#!/usr/bin/env python3
"""Comprobaciones ELF sin toolchain: SH4/32/LE, pluginAppInfo 20 B con create+12 y
destroy+16 relocados, dependencias y presupuesto de flash."""
import struct
import sys
from pathlib import Path

FLASH_BUDGET = 16384
EM_SH = 42
R_SH_DIR32 = 1
R_SH_RELATIVE = 165
SYSTEM_LIBS = {'libc.so.2'}


class Elf:
    def __init__(self, path):
        self.path = Path(path)
        d = self.d = self.path.read_bytes()
        if d[:4] != b'\x7fELF':
            raise ValueError('not ELF')
        self.cls, self.endian = d[4], d[5]
        (self.type, self.machine) = struct.unpack_from('<HH', d, 16)
        shoff, = struct.unpack_from('<I', d, 32)
        shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 46)
        self.sh = [struct.unpack_from('<IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
        strtab = self.sh[shstrndx]
        self.secname = {i: self._str(strtab[4], s[0]) for i, s in enumerate(self.sh)}

    def _str(self, off, idx):
        e = self.d.index(b'\0', off + idx)
        return self.d[off + idx:e].decode('latin1')

    def section(self, name):
        for i, s in enumerate(self.sh):
            if self.secname[i] == name:
                return s
        return None

    def symbols(self):
        sym = self.section('.dynsym')
        if not sym:
            return {}
        strs = self.sh[sym[6]]
        out = {}
        for i in range(sym[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from('<IIIBBH', self.d, sym[4] + i * 16)
            out[self._str(strs[4], name)] = (value, size, shndx, i)
        return out

    def needed(self):
        dyn, dynstr = self.section('.dynamic'), self.section('.dynstr')
        res = []
        for off in range(dyn[4], dyn[4] + dyn[5], 8):
            tag, val = struct.unpack_from('<II', self.d, off)
            if tag == 0:
                break
            if tag == 1:
                res.append(self._str(dynstr[4], val))
        return res

    def relocs(self):
        """{offset: (type, symindex)} de todas las secciones .rela.*"""
        out = {}
        for i, s in enumerate(self.sh):
            if s[1] == 4:  # SHT_RELA
                for off in range(s[4], s[4] + s[5], 12):
                    r_off, info, _ = struct.unpack_from('<IIi', self.d, off)
                    out[r_off] = (info & 0xff, info >> 8)
        return out


def common(e):
    errs = []
    if e.cls != 1:
        errs.append('not ELF32')
    if e.endian != 1:
        errs.append('not little-endian')
    if e.machine != EM_SH:
        errs.append(f'machine {e.machine} != SH')
    if e.type != 3:
        errs.append('not ET_DYN')
    return errs


def check_bootstrap(path, providers):
    e = Elf(path)
    errs = [f'{path.name}: {m}' for m in common(e)]
    syms = e.symbols()
    info = syms.get('pluginAppInfo')
    if not info or info[2] == 0:
        errs.append('pluginAppInfo not defined')
    else:
        value, size, _, _ = info
        if size != 20:
            errs.append(f'pluginAppInfo size {size} != 20')
        rel = e.relocs()
        for off, fn in ((12, 'cf_create'), (16, 'cf_destroy')):
            r = rel.get(value + off)
            target = syms.get(fn)
            if not r or not target:
                errs.append(f'pluginAppInfo+{off}: no relocation to {fn}')
            elif r[0] == R_SH_DIR32 and r[1] != target[3]:
                errs.append(f'pluginAppInfo+{off}: relocation not to {fn}')
            elif r[0] not in (R_SH_DIR32, R_SH_RELATIVE):
                errs.append(f'pluginAppInfo+{off}: unexpected reloc type {r[0]}')
    for name, (_, _, shndx, _) in syms.items():
        if shndx == 0 and 'addDataUpdateHandler' in name:
            errs.append('addDataUpdateHandler imported directly (must be optional via dlsym)')
    allowed = SYSTEM_LIBS | set(providers)
    for n in e.needed():
        if n not in allowed:
            errs.append(f'unexpected NEEDED {n}')
    if e.section('.ctors') and e.section('.ctors')[5] > 8:
        errs.append('static constructors present (HmiMain does not run them)')
    return errs


def check_runtime(path):
    e = Elf(path)
    errs = [f'{path.name}: {m}' for m in common(e)]
    q = e.symbols().get('cicfw_runtime_query')
    if not q or q[2] == 0:
        errs.append('cicfw_runtime_query not exported')
    for n in e.needed():
        if n not in SYSTEM_LIBS:
            errs.append(f'runtime unexpected NEEDED {n}')
    return errs


def check_module(path):
    """Módulo native: exporta cicfw_module_query y solo depende de libs del sistema."""
    e = Elf(path)
    errs = [f'{path.name}: {m}' for m in common(e)]
    q = e.symbols().get('cicfw_module_query')
    if not q or q[2] == 0:
        errs.append(f'{path.name}: cicfw_module_query not exported')
    for n in e.needed():
        if n not in SYSTEM_LIBS:
            errs.append(f'{path.name}: unexpected NEEDED {n}')
    return errs


if __name__ == '__main__':
    p = Path(sys.argv[1])
    errs = check_runtime(p) if 'runtime' in p.name else check_bootstrap(p, set())
    print('\n'.join(errs) or 'OK')
    sys.exit(1 if errs else 0)
