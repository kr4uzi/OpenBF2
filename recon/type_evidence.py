"""Read named, non-virtual-inheritance GCC ia32 class tables from a linked ELF.

This module records observations. Only match.unit can assess candidate type data.
"""
from collections import defaultdict
import re
import struct


RTTI = {
    '_ZTVN10__cxxabiv117__class_type_infoE': 'class',
    '_ZTVN10__cxxabiv120__si_class_type_infoE': 'single',
    '_ZTVN10__cxxabiv121__vmi_class_type_infoE': 'multiple',
}


def key(symbol):
    return f'{symbol.table}:{symbol.index}'


def unique(symbols, description):
    if len(symbols) != 1:
        raise ValueError('missing or ambiguous '+description)
    return symbols[0]


class TypeEvidence:
    """Inspect one named complete-object table at a time. Preserve target aliases."""

    def __init__(self, program):
        if program.kind != 2:
            raise ValueError('requires a linked non-PIC ia32 executable')
        self.program = program
        self.objects = defaultdict(list)
        self.types = defaultdict(list)
        self.methods = defaultdict(list)
        self.rtti = defaultdict(list)
        for s in program.symtab:
            if not 0 < s.section < len(program.sections):
                continue
            if s.kind == 2:
                self.methods[s.value].append(s)
            elif s.kind == 1:
                self.objects[s.name].append(s)
                if s.name.startswith('_ZTI'):
                    self.types[s.value].append(s)
                family = RTTI.get(s.name.partition('@')[0])
                if family:
                    self.rtti[s.value+8].append(family)

    def data(self, symbol):
        section = self.program.section(symbol.section)
        if section.kind != 1 or not section.flags & 2 or not 0 < symbol.size <= 65536:
            raise ValueError('unsupported type data '+symbol.name)
        return self.program.bytes(symbol.section, symbol.value-section.address, symbol.size)

    def words(self, symbol):
        data = self.data(symbol)
        if len(data) % 4:
            raise ValueError('unaligned type extent '+symbol.name)
        return struct.unpack('<%dI' % (len(data)//4), data)

    def bases(self, symbol):
        words = self.words(symbol)
        if len(words) < 2:
            raise ValueError('truncated type information')
        family = unique(self.rtti[words[0]], 'RTTI class')
        name = unique(self.objects['_ZTS'+symbol.name[4:]], 'RTTI name')
        if words[1] != name.value or self.data(name) != symbol.name[4:].encode()+b'\0':
            raise ValueError('inconsistent RTTI name')
        if family == 'class' and len(words) == 2:
            return []
        if family == 'single' and len(words) == 3:
            return [(unique(self.types[words[2]], 'single base'), 0, True)]
        if family != 'multiple' or len(words) < 4:
            raise ValueError('unsupported RTTI layout')
        count = words[3]
        end = 4+2*count
        if not 1 <= count <= 128 or len(words) < end or any(words[end:]):
            raise ValueError('invalid base list')
        result = []
        for i in range(4, end, 2):
            flags = words[i+1]
            # The high part is a signed displacement. Virtual bases encode
            # a lookup in the vtable instead of a fixed subobject offset.
            if (flags & 0xff) not in (0, 2) or flags >= 1 << 31:
                raise ValueError('unsupported virtual base, offset or flags')
            result.append((unique(self.types[words[i]], 'base type'), flags >> 8, bool(flags & 2)))
        return result

    def hierarchy(self, root):
        graph = {}
        active = set()

        def visit(symbol):
            if key(symbol) in active or len(active) >= 64 or len(graph) >= 256:
                raise ValueError('cyclic or oversized class hierarchy')
            if key(symbol) in graph:
                return
            active.add(key(symbol))
            bases = self.bases(symbol)
            graph[key(symbol)] = dict(name=symbol.name, bases=[
                dict(type=key(base), offset=offset, public=public) for base, offset, public in bases])
            for base, _, _ in bases:
                visit(base)
            active.remove(key(symbol))

        visit(root)
        return graph

    def slot(self, index, address):
        targets = []
        for symbol in self.methods.get(address, ()):
            entry = dict(symbol=key(symbol), name=symbol.name)
            thunk = re.fullmatch(r'_ZTh(n?)([0-9]+)_(.+)', symbol.name)
            if thunk:
                entry.update(this_adjustment=(-1 if thunk[1] else 1)*int(thunk[2]),
                             target_name='_Z'+thunk[3])
            targets.append(entry)
        return dict(index=index, byte_offset=4*index, address=address, targets=targets)

    def describe(self, name):
        if not name.startswith('_ZTV'):
            raise ValueError('expected a complete-object vtable name')
        table = unique(self.objects[name], 'table '+name)
        info = unique(self.objects['_ZTI'+name[4:]], 'RTTI object')
        unique(self.types[info.value], 'RTTI address')
        graph = self.hierarchy(info)
        subobjects = defaultdict(list)
        pending = [(key(info), 0)]
        visited = set()
        while pending:
            current, offset = pending.pop()
            if (current, offset) in visited:
                continue
            if len(visited) >= 1024:
                raise ValueError('too many distinct base subobjects')
            visited.add((current, offset))
            subobjects[offset].append(current)
            for base in graph[current]['bases']:
                pending.append((base['type'], offset+base['offset']))
        words = self.words(table)
        # In the supported layout each address point immediately follows
        # an offset-to-top word and the same pointer to most-derived RTTI.
        starts = [i-1 for i, value in enumerate(words) if value == info.value]
        if not starts or starts[0] != 0 or words[0] != 0:
            raise ValueError('missing primary address point')
        groups = []
        seen = set()
        for first, end in zip(starts, starts[1:]+[len(words)]):
            displacement = -struct.unpack('<i', struct.pack('<I', words[first]))[0]
            if first+2 >= end or displacement < 0 or displacement in seen:
                raise ValueError('invalid secondary address point')
            if displacement not in subobjects:
                raise ValueError('address point absent from RTTI hierarchy')
            seen.add(displacement)
            slots = [self.slot(i, word) for i, word in enumerate(words[first+2:end])]
            groups.append(dict(subobject_offset=displacement, address_point=table.value+4*(first+2),
                               types=subobjects[displacement], slots=slots))
        return dict(table=key(table), name=name, size=table.size, type=key(info),
                    hierarchy=graph, groups=groups)
