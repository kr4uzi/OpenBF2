"""Tiny ELF32 writer. No host compiler or executable input is needed."""
import copy
import struct


def u32(value):
    return struct.pack('<I', value & 0xffffffff)


class Writer:
    def __init__(self, kind):
        self.kind = kind
        self.sections = [dict(name='', kind=0, flags=0, address=0, data=b'', size=0, link=0, info=0, align=0, entry=0)]
        self.symbols = [('', 0, 0, 0, 0, 0)]
        self.visibilities = {}

    def section(self, name, data=b'', *, kind=1, flags=2, address=0, size=None, link=0, info=0, align=1, entry=0):
        self.sections.append(dict(name=name, kind=kind, flags=flags, address=address, data=data,
            size=len(data) if size is None else size, link=link, info=info, align=align, entry=entry))
        return len(self.sections)-1

    def symbol(self, name, value=0, size=0, *, binding=1, kind=2, section=1, visibility=0):
        self.symbols.append((name, value, size, binding, kind, section))
        self.visibilities[len(self.symbols)-1] = visibility
        return len(self.symbols)-1

    def relocation(self, section, fields, *, table=None, name=None):
        # table is filled in build() for ordinary relocations.
        return self.section(name or '.rel'+self.sections[section]['name'],
            b''.join(u32(offset)+u32(sym*256+kind) for offset, sym, kind in fields),
            kind=9, flags=0, link=table, info=section, align=4, entry=8)

    def build(self):
        return copy.deepcopy(self)._build()

    def _build(self):
        names = bytearray(b'\0')
        syms = bytearray()
        for n, (name, value, size, binding, kind, section) in enumerate(self.symbols):
            offset = len(names); names.extend(name.encode()+b'\0')
            syms.extend(struct.pack('<IIIBBH', offset, value, size, binding*16+kind, self.visibilities.get(n, 0), section))
        strings = self.section('.strtab', bytes(names), kind=3, flags=0)
        table = self.section('.symtab', bytes(syms), kind=2, flags=0, link=strings, info=1, align=4, entry=16)
        for s in self.sections:
            if s['kind'] == 9 and s['link'] is None:
                s['link'] = table
        section_names = bytearray(b'\0')
        offsets = []
        for s in self.sections:
            offsets.append(len(section_names)); section_names.extend(s['name'].encode()+b'\0')
        offsets.append(len(section_names)); section_names.extend(b'.shstrtab\0')
        names_index = self.section('.shstrtab', bytes(section_names), kind=3, flags=0)
        blob = bytearray(b'\0'*52)
        headers = []
        for n, s in enumerate(self.sections):
            while len(blob) % max(1, s['align']): blob.append(0)
            offset = len(blob)
            if s['kind'] != 8: blob.extend(s['data'])
            headers.append(struct.pack('<10I', offsets[n], s['kind'], s['flags'], s['address'], offset,
                s['size'], s['link'], s['info'], s['align'], s['entry']))
        shoff = len(blob)
        blob.extend(b''.join(headers))
        blob[:16] = b'\x7fELF\x01\x01\x01'+b'\0'*9
        blob[16:52] = struct.pack('<HHIIIIIHHHHHH', self.kind, 3, 1, 0, 0, shoff, 0, 52, 0, 0, 40, len(headers), names_index)
        return bytes(blob)


def pair(*, immediate=7, callee='callee', text=b'hello\0', section_name='.text', named_data=False,
         pic=None, jump=False, plt=False, bss=False, comdat=False, duplicate=None):
    o, p = Writer(1), Writer(2)
    new = b'\xb8'+u32(immediate)+b'\xe8'+u32(-4)+b'\xa1'+u32(0)+b'\xc3'
    dest = 0x3010 if plt else 0x1100
    old = b'\xb8'+u32(7)+b'\xe8'+u32(dest-0x1006-4)+b'\xa1'+u32(0x4000)+b'\xc3'
    ot = o.section(section_name, new, flags=6)
    pt = p.section('.text', old+b'\0'*(0x100-len(old))+b'CAL1'+b'\0'*12+b'CAL2', flags=6, address=0x1000)
    if duplicate:
        p.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol('f', 0x1000, len(old), binding=0 if duplicate == 'resolved' else 1, section=pt)
    p.symbol('callee', 0x1100, 4, section=pt)
    p.symbol('other', 0x1110, 4, section=pt)
    if duplicate:
        # Reinsert scopes immediately before the local targets; f's file scope is a.cpp only when local.
        p.symbol('a.cpp' if duplicate != 'resolved' else 'a-data.cpp', kind=4, binding=0, section=0xfff1)
        # For resolved case keep one FILE record and move target before the globals.
        if duplicate == 'resolved':
            p.symbols = p.symbols[:3]+[('dup', 0x1100, 4, 0, 2, pt)]+p.symbols[3:-1]
        else:
            p.symbol('dup', 0x1100, 4, binding=0, section=pt)
        p.symbol('b.cpp', kind=4, binding=0, section=0xfff1)
        p.symbol('dup', 0x1110, 4, binding=0, section=pt)
        o.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
        call = o.symbol('dup', binding=0, kind=1, section=ot)
    else:
        call = o.symbol('external' if plt else callee, section=0)
    o.symbol('f', 0, len(new), binding=0 if duplicate == 'resolved' else 1, section=ot)
    if bss:
        od = o.section('.bss', kind=8, size=8, align=4)
        pd = p.section('.bss', kind=8, size=8, align=4, address=0x4000)
    elif jump:
        od = o.section('.rodata', u32(0)+u32(0), align=4)
        pd = p.section('.rodata', u32(0x1100)+u32(0x1110), address=0x4000, align=4)
        a = o.symbol('callee', section=0); b = o.symbol('other', section=0)
        o.relocation(od, [(0, a, 1), (4, b, 1)])
    else:
        od = o.section('.rodata.str1.1', text, flags=2|16|32, entry=1)
        pd = p.section('.rodata', b'hello\0', address=0x4000)
    if named_data:
        data = o.symbol('data', 0, 8 if bss else len(text), kind=1, section=od)
        p.symbol('data', 0x4000, 8 if bss else 6, kind=1, section=pd)
    else:
        data = o.symbol('', kind=3, binding=0, section=od)
    o.relocation(ot, [(6, call, pic or 2), (11, data, 1)])
    if plt:
        p.section('.plt', b'\0'*32, flags=6, address=0x3000, entry=16)
        strings = p.section('.dynstr', b'\0external\0', kind=3, flags=2)
        dyn = p.section('.dynsym', b'\0'*16+struct.pack('<IIIBBH', 1, 0, 0, 18, 0, 0), kind=11, flags=2, link=strings, entry=16, align=4)
        p.relocation(pt, [(0x5000, 1, 7)], table=dyn, name='.rel.plt')
    if comdat:
        # Group signature is f; member index is the text section.
        o.section('.group', u32(1)+u32(ot), kind=17, flags=0, link=0, info=2, entry=4)
        # build adds symtab near the end, before shstrtab.
        o.sections[-1]['link'] = len(o.sections)+1
    return p.build(), o.build()


def identity_pair(*, mode='object', wrong=False, pc32=False):
    """Equal-content neighbours must still have distinct target identities."""
    p, o = Writer(2), Writer(1)
    file = 'unit.cpp'
    for w in (p, o):
        w.symbol(file, kind=4, binding=0, section=0xfff1)
    code = mode in ('self', 'code', 'static_code', 'jump', 'jump_self')
    target_offset = 6 if code and mode != 'static_code' else 0
    address = (0x1000 if mode in ('self', 'jump_self') else 0x2000 if code else 0x4000)+target_offset
    delta = 8 if mode == 'static_code' else 1 if code else 4
    old_address = address+(delta if wrong else 0)
    old = b'\xa1'+u32(old_address-0x1001-4 if pc32 else old_address)+b'\xc3'
    new = b'\xa1'+u32(target_offset-4 if pc32 else target_offset)+b'\xc3'
    if mode in ('self', 'jump_self'):
        old += b'\x90'*4
        new += b'\x90'*3
    pt = p.section('.text', old, flags=6, address=0x1000)
    ot = o.section('.text', new, flags=6)
    if mode in ('self', 'jump_self'):
        pd, od = pt, ot
    elif code:
        pd = p.section('.text.labels', b'\x90'*16, flags=6, address=0x2000)
        od = o.section('.text.labels', b'\x90'*15, flags=6)
    else:
        pd = p.section('.data', u32(1)*2, address=0x4000, align=4)
        od = o.section('.data', u32(1)*2, align=4)
    if mode in ('object', 'static_code'):
        for w, section, base in ((p, pd, 0x2000 if code else 0x4000), (o, od, 0)):
            w.symbol('a', base, 8 if code else 4, binding=0, kind=2 if code else 1, section=section)
            w.symbol('b', base+8 if code else base+4, 7 if code else 4, binding=0, kind=2 if code else 1, section=section)
    target = o.symbol('', kind=3, binding=0, section=od)
    if mode in ('jump', 'jump_self'):
        table = o.section('.rodata', u32(target_offset), align=4)
        p.section('.rodata', u32(old_address), address=0x4000, align=4)
        o.relocation(table, [(0, target, 1)])
        target = o.symbol('', kind=3, binding=0, section=table)
        o.sections[ot]['data'] = b'\xa1'+u32(0)+b'\xc3'+(b'\x90'*3 if mode == 'jump_self' else b'')
        p.sections[pt]['data'] = b'\xa1'+u32(0x4000)+b'\xc3'+(b'\x90'*4 if mode == 'jump_self' else b'')
    p.symbol('f', 0x1000, 9 if mode in ('self', 'jump_self') else 6, section=pt)
    o.symbol('f', 0, len(new), section=ot)
    o.relocation(ot, [(1, target, 2 if pc32 else 1)])
    return p.build(), o.build()
