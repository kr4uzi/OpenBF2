"""Function equality by plain bytes and relocation targets, without disassembly."""
from bisect import bisect_right
from collections import Counter
from .elf import Unusable

KINDS = {1: 'R_386_32', 2: 'R_386_PC32', 3: 'R_386_GOT32', 4: 'R_386_PLT32',
         9: 'R_386_GOTOFF', 10: 'R_386_GOTPC'}
PIC = {3, 4, 9, 10}
MAX_DEPTH = 8
MAX_DATA_BYTES = 16*1024*1024
MAX_FIELDS = 10000


class Unsupported(Unusable):
    pass


class Judge:
    def __init__(self, program, candidate):
        self.program, self.candidate = program, candidate
        if program.kind not in (2, 3) or candidate.kind != 1:
            raise Unusable('requires a linked ELF program and a relocatable ELF object')
        if not program.symtab or not candidate.symtab:
            raise Unusable('requires .symtab in both inputs')
        self.targets = {}
        for section, rels in candidate.relocations.items():
            for r in rels:
                if r.kind not in (1, 2) or not 0 < r.symbol.section < len(candidate.sections):
                    continue
                # Relocation targets delimit anonymous data even in another section.
                a = int.from_bytes(candidate.bytes(section, r.offset, 4), 'little', signed=True)
                offset = r.symbol.value+a+(4 if r.kind == 2 else 0)
                self.targets.setdefault(r.symbol.section, set()).add(offset)
        self.boundaries = {}
        for sym in candidate.symtab:
            self.targets.setdefault(sym.section, set()).add(sym.value)
        self.boundaries = {section: sorted(values) for section, values in self.targets.items()}
        self.file_records = Counter(s.name for s in program.symtab if s.kind == 4)
        self.by_name = {}
        for s in program.symtab:
            if s.name and s.section:
                self.by_name.setdefault(s.name, []).append(s)
        self.by_address = {}
        for s in program.symtab:
            if s.name and s.section and s.kind in (1, 2):
                self.by_address.setdefault(s.value, set()).add(s.name)

    def original_label(self, address):
        if address in self.program.plt:
            return self.program.plt[address]+'@plt'
        names = sorted(self.by_address.get(address, []))
        return '|'.join(names) if names else f'0x{address:08x}'

    def named(self, sym, function):
        matches = self.by_name.get(sym.name, [])
        addresses = {s.value for s in matches}
        if len(addresses) <= 1:
            return addresses
        # Only a unique FILE record of the function under test can disambiguate locals.
        files = {s.file for s in self.program.functions.get(function.name, []) if s.file}
        if len(files) != 1:
            return None
        file = next(iter(files))
        if self.file_records[file] != 1:
            return None
        scoped = {s.value for s in matches if s.file == file and s.binding == 0}
        return scoped if len(scoped) == 1 else None

    def compare(self, name):
        result = dict(name=name, state='unusable', original_size=None, candidate_size=None,
                      differing_plain_bytes=0, first_differing_offset=None, relocation_fields=[],
                      differing_relocations=[], percentage=0.0, data='verified', data_ranges=[])
        self.result = result
        self.data_bytes = self.fields = 0
        try:
            original = self.program.function(name)
            result['original_size'] = original.size
            candidate = self.candidate.function(name)
            result['candidate_size'] = candidate.size
            self.function_symbol = original
            size = min(original.size, candidate.size)
            old = self.program.bytes(original.section, original.value-self.program.section(original.section).address, original.size)
            new = self.candidate.bytes(candidate.section, candidate.value, candidate.size)
            rels = self.range_relocations(candidate.section, candidate.value, candidate.size)
            mask = set()
            equal_fields = 0
            for r in rels:
                offset = r.offset-candidate.value
                mask.update(range(offset, offset+4))
                if offset+4 > len(old):
                    field = dict(offset=offset, kind=KINDS.get(r.kind, str(r.kind)), state='different',
                                 candidate_target=r.symbol.name, original_target='outside function')
                else:
                    field = self.field(r, candidate.section, old[offset:offset+4], original.value+offset, (), 0)
                    field['offset'] = offset
                result['relocation_fields'].append(field)
                if field['state'] == 'equal':
                    equal_fields += 1
                else:
                    result['differing_relocations'].append(field)
            differences = equal_plain = 0
            first_plain = None
            for i in range(size):
                if i in mask:
                    continue
                if old[i] == new[i]:
                    equal_plain += 1
                else:
                    differences += 1
                    if first_plain is None:
                        first_plain = i
            extra = max(len(old), len(new))-size
            if extra:
                differences += extra-sum(size <= i < size+extra for i in mask)
                first_extra = size
                while first_extra < size+extra and first_extra in mask:
                    first_extra += 1
                if first_plain is None and first_extra < size+extra:
                    first_plain = first_extra
            result['differing_plain_bytes'] = differences
            offsets = [f['offset'] for f in result['differing_relocations']]
            if first_plain is not None:
                offsets.append(first_plain)
            result['first_differing_offset'] = min(offsets, default=None)
            result['percentage'] = round(100*(equal_plain+4*equal_fields)/max(len(old), len(new)), 6)
            result['state'] = 'exact' if (len(old) == len(new) and not differences and
                not result['differing_relocations'] and result['data'] != 'unverified') else 'different'
            if result['data'] == 'unverified':
                result['reason'] = 'uninitialised data: unverified until match unit exists'
        except Unsupported as error:
            result.update(state='unsupported', reason=str(error))
        except Unusable as error:
            result.update(state='unusable', reason=str(error))
        return result

    def range_relocations(self, section, start, size):
        rels = []
        for r in self.candidate.relocations.get(section, []):
            if r.kind == 0:
                continue
            if r.offset < start+size and r.offset+4 > start:
                if r.offset < start or r.offset+4 > start+size:
                    raise Unusable('relocation straddles compared range')
                if r.kind in PIC:
                    raise Unsupported('unsupported: position-independent')
                if r.kind not in (1, 2):
                    raise Unsupported('unsupported relocation kind '+str(r.kind))
                rels.append(r)
        return rels

    def field(self, rel, section, original_bytes, place, trail, depth):
        self.fields += 1
        if self.fields > MAX_FIELDS:
            raise Unusable('relocation comparison count exceeds bound')
        a = int.from_bytes(self.candidate.bytes(section, rel.offset, 4), 'little', signed=True)
        # ELF32 arithmetic wraps modulo 2**32, including negative REL addends.
        target = (int.from_bytes(original_bytes, 'little')+(place if rel.kind == 2 else 0)) & 0xffffffff
        sym = rel.symbol
        row = dict(kind=KINDS[rel.kind], candidate_target=sym.name or self.candidate.section(sym.section).name,
                   original_target=self.original_label((target-a) & 0xffffffff), state='different')
        if sym.kind != 3 and sym.name:
            addresses = self.named(sym, self.function_symbol)
            if addresses is None:
                row.update(state='unresolved', reason='duplicate local name without a unique file record')
                return row
            address = (target-a) & 0xffffffff
            equal = address in addresses or self.program.plt.get(address) == sym.name
            row['state'] = 'equal' if equal else 'different'
            original_bss = any(s.value == address and 0 < s.section < len(self.program.sections) and
                self.program.section(s.section).kind == 8 for s in self.by_name.get(sym.name, []))
            candidate_bss = (0 < sym.section < len(self.candidate.sections) and
                             self.candidate.section(sym.section).kind == 8)
            if candidate_bss or original_bss or sym.section == 0xfff2:
                self.result['data'] = 'unverified'
                cs = self.candidate.section(sym.section) if 0 < sym.section < len(self.candidate.sections) else None
                common = sym.section == 0xfff2
                self.result['data_ranges'].append(dict(section=cs.name if cs else 'COMMON' if common else 'undefined',
                    offset=0 if common else sym.value, size=sym.size,
                    alignment=cs.alignment if cs else sym.value if common else None, uninitialised=True))
            return row
        if not 0 < sym.section < len(self.candidate.sections):
            row.update(state='unresolved', reason='anonymous target has no section')
            return row
        offset = sym.value+a+(4 if rel.kind == 2 else 0)
        original_target = (target+(4 if rel.kind == 2 else 0)) & 0xffffffff
        row.update(candidate_target=self.candidate.section(sym.section).name+f'+0x{offset:x}',
                   original_target=self.original_label(original_target))
        row['state'], detail = self.data(sym.section, offset, original_target, trail, depth+1)
        if detail:
            row['reason'] = detail
        return row

    def extent(self, section, offset):
        c = self.candidate
        s = c.section(section)
        if not 0 <= offset < s.size:
            raise Unusable('anonymous data target outside section')
        if s.flags & 16:
            if s.flags & 32:
                if s.entry != 1:
                    raise Unsupported('unsupported mergeable string entry size')
                blob = c.bytes(section, offset, s.size-offset)
                end = blob.find(b'\0')
                if end < 0:
                    raise Unusable('unterminated mergeable string')
                return end+1, False
            if offset % s.entry:
                raise Unusable('unaligned mergeable constant target')
            return s.entry, False
        boundaries = self.boundaries.get(section, [])
        index = bisect_right(boundaries, offset)
        end = min(s.size, boundaries[index]) if index < len(boundaries) else s.size
        return end-offset, True

    def data(self, section, offset, address, trail, depth):
        if depth > MAX_DEPTH:
            return 'unresolved', 'data recursion depth exceeds bound'
        key = (section, offset)
        if key in trail:
            return 'unresolved', 'cyclic data relocation'
        size, inferred = self.extent(section, offset)
        s = self.candidate.section(section)
        range_record = dict(section=s.name, offset=offset, size=size,
            alignment=s.alignment, inferred=inferred, uninitialised=s.kind == 8, relocation_fields=[])
        self.result['data_ranges'].append(range_record)
        if s.kind == 8:
            self.result['data'] = 'unverified'
            return 'unresolved', 'uninitialised data: unverified until match unit exists'
        self.data_bytes += size
        if self.data_bytes > MAX_DATA_BYTES:
            raise Unusable('data comparison bytes exceed bound')
        new = self.candidate.bytes(section, offset, size)
        try:
            oi, oo = self.program.at(address, size)
            if self.program.section(oi).kind == 8:
                self.result['data'] = 'unverified'
                range_record['original_uninitialised'] = True
                return 'unresolved', 'uninitialised data: unverified until match unit exists'
            old = self.program.bytes(oi, oo, size)
        except Unusable:
            return 'different', 'original data range outside file-backed section'
        # Strings and constants must have compatible alignment at their target.
        if not inferred and not s.flags & 32 and address % max(1, s.entry):
            return 'different', 'original constant target is unaligned'
        mask, fields = set(), []
        for rel in self.range_relocations(section, offset, size):
            r = rel.offset-offset
            mask.update(range(r, r+4))
            field = self.field(rel, section, old[r:r+4], address+r, (*trail, key), depth)
            field['offset'] = r
            fields.append(field)
        range_record['relocation_fields'] = fields
        if any(old[i] != new[i] for i in range(size) if i not in mask):
            return 'different', 'data content differs'
        if any(f['state'] == 'different' for f in fields):
            return 'different', 'data relocation target differs'
        if any(f['state'] != 'equal' for f in fields):
            return 'unresolved', 'data relocation target unresolved'
        return 'equal', ''


def compare(program, candidate, *, name=None, all_functions=False):
    judge = Judge(program, candidate)
    names = sorted({s.name for s in candidate.symtab if s.kind == 2 and s.section and s.name}) if all_functions else [name]
    if not names or names == [None]:
        raise Unusable('no requested function symbols')
    rows = [judge.compare(n) for n in names]
    code = 2 if any(r['state'] in ('unusable', 'unsupported') for r in rows) else 1 if any(r['state'] != 'exact' for r in rows) else 0
    return rows, code
