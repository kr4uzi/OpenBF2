"""Minimal readers for the two retail image formats: i386 ELF executables and PE32 images.

Only what the extraction needs: loadable segments, the ELF symbol table, the ELF PLT slots and the
PE import address table. Nothing is written back to the images.
"""

import hashlib
import struct


class Segment(object):
    __slots__ = ("vaddr", "data", "memsz", "prot")

    def __init__(self, vaddr, data, memsz, prot):
        self.vaddr = vaddr
        self.data = data
        self.memsz = memsz
        self.prot = prot  # bit 1 read, 2 write, 4 execute


class Image(object):
    """A loadable image: segments plus import slots (address -> library!name)."""

    def __init__(self, path, kind):
        self.path = path
        self.kind = kind
        self.segments = []
        self.symbols = {}       # name -> address (ELF only)
        self.import_slots = {}  # slot address -> "name" (ELF) or "dll!name" (PE)
        with open(path, "rb") as handle:
            self.raw = handle.read()
        self.sha256 = hashlib.sha256(self.raw).hexdigest()

    def symbol(self, name):
        if name not in self.symbols:
            raise KeyError("symbol not found in %s: %s" % (self.path, name))
        return self.symbols[name]


def _cstr(blob, offset):
    end = blob.index(b"\0", offset)
    return blob[offset:end].decode("latin-1")


def load_elf(path):
    image = Image(path, "elf")
    raw = image.raw
    if raw[:4] != b"\x7fELF" or raw[4] != 1 or raw[18] != 3:
        raise ValueError("%s is not an i386 ELF image" % path)
    (e_type, e_machine, e_version, e_entry, e_phoff, e_shoff, e_flags, e_ehsize, e_phentsize,
     e_phnum, e_shentsize, e_shnum, e_shstrndx) = struct.unpack_from("<HHIIIIIHHHHHH", raw, 16)
    for i in range(e_phnum):
        p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align = struct.unpack_from(
            "<IIIIIIII", raw, e_phoff + i * e_phentsize)
        if p_type != 1:
            continue
        prot = (1 if p_flags & 4 else 0) | (2 if p_flags & 2 else 0) | (4 if p_flags & 1 else 0)
        image.segments.append(Segment(p_vaddr, raw[p_offset:p_offset + p_filesz], p_memsz, prot))

    sections = []
    for i in range(e_shnum):
        sections.append(struct.unpack_from("<IIIIIIIIII", raw, e_shoff + i * e_shentsize))
    names_offset = sections[e_shstrndx][4]
    by_name = {}
    for sh in sections:
        by_name[_cstr(raw, names_offset + sh[0])] = sh

    def read_symbols(symtab, strtab):
        out = []
        count = symtab[5] // 16
        for i in range(count):
            st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from(
                "<IIIBBH", raw, symtab[4] + i * 16)
            out.append((_cstr(raw, strtab[4] + st_name), st_value, st_size, st_info, st_shndx))
        return out

    if ".symtab" in by_name:
        symtab = by_name[".symtab"]
        for name, value, size, info, shndx in read_symbols(symtab, sections[symtab[6]]):
            if name and value and shndx != 0:
                image.symbols.setdefault(name, value)
    dynsyms = []
    if ".dynsym" in by_name:
        dynsym = by_name[".dynsym"]
        dynsyms = read_symbols(dynsym, sections[dynsym[6]])
    if ".rel.plt" in by_name:
        rel = by_name[".rel.plt"]
        for i in range(rel[5] // 8):
            r_offset, r_info = struct.unpack_from("<II", raw, rel[4] + i * 8)
            if r_info & 0xFF == 7:  # R_386_JUMP_SLOT
                image.import_slots[r_offset] = dynsyms[r_info >> 8][0]
    return image


def load_pe(path):
    image = Image(path, "pe")
    raw = image.raw
    if raw[:2] != b"MZ":
        raise ValueError("%s is not a PE image" % path)
    pe = struct.unpack_from("<I", raw, 0x3C)[0]
    if raw[pe:pe + 4] != b"PE\0\0" or struct.unpack_from("<H", raw, pe + 4)[0] != 0x14C:
        raise ValueError("%s is not an i386 PE image" % path)
    nsections = struct.unpack_from("<H", raw, pe + 6)[0]
    opt_size = struct.unpack_from("<H", raw, pe + 20)[0]
    opt = pe + 24
    if struct.unpack_from("<H", raw, opt)[0] != 0x10B:
        raise ValueError("%s is not PE32" % path)
    image_base = struct.unpack_from("<I", raw, opt + 28)[0]
    size_of_headers = struct.unpack_from("<I", raw, opt + 60)[0]
    import_rva, import_size = struct.unpack_from("<II", raw, opt + 96 + 8)
    image.image_base = image_base
    image.segments.append(Segment(image_base, raw[:size_of_headers], 0x1000, 1))
    section_table = opt + opt_size
    rva_map = []
    for i in range(nsections):
        (name, vsize, vaddr, rawsize, rawptr, _a, _b, _c, _d, chars) = struct.unpack_from(
            "<8sIIIIIIHHI", raw, section_table + i * 40)
        prot = (1 if chars & 0x40000000 else 0) | (2 if chars & 0x80000000 else 0) | \
               (4 if chars & 0x20000000 else 0)
        data = raw[rawptr:rawptr + min(rawsize, vsize if vsize else rawsize)]
        image.segments.append(Segment(image_base + vaddr, data, max(vsize, rawsize), prot or 1))
        rva_map.append((vaddr, max(vsize, rawsize), rawptr))

    def rva_to_offset(rva):
        for vaddr, size, rawptr in rva_map:
            if vaddr <= rva < vaddr + size:
                return rawptr + (rva - vaddr)
        raise ValueError("rva 0x%x outside the sections" % rva)

    if import_rva:
        offset = rva_to_offset(import_rva)
        while True:
            ilt, _stamp, _chain, name_rva, iat = struct.unpack_from("<IIIII", raw, offset)
            if not (ilt or name_rva or iat):
                break
            dll = _cstr(raw, rva_to_offset(name_rva))
            thunk = ilt or iat
            index = 0
            while True:
                entry = struct.unpack_from("<I", raw, rva_to_offset(thunk) + index * 4)[0]
                if not entry:
                    break
                if entry & 0x80000000:
                    name = "#%d" % (entry & 0xFFFF)
                else:
                    name = _cstr(raw, rva_to_offset(entry) + 2)
                image.import_slots[image_base + iat + index * 4] = "%s!%s" % (dll.lower(), name)
                index += 1
            offset += 20
    return image
