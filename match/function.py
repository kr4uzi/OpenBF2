"""Function equality by plain bytes and relocation targets, without disassembly."""
from bisect import bisect_right
from collections import Counter
import re
from .elf import Unusable

KINDS = {1: 'R_386_32', 2: 'R_386_PC32', 3: 'R_386_GOT32', 4: 'R_386_PLT32',
         9: 'R_386_GOTOFF', 10: 'R_386_GOTPC'}
PIC = {3, 4, 9, 10}
MAX_DEPTH = 8
MAX_DATA_BYTES = 16*1024*1024
MAX_FIELDS = 200000
# The compiler numbers this object of a C function in each translation unit. Its string tells it apart.
NUMBERED_STRING = re.compile(r'__PRETTY_FUNCTION__\.[0-9]+')


class Unsupported(Unusable):
    pass


def _file_names(image):
    return tuple(s.name for s in image.symtab if s.kind == 4)


def numbered_string(sym):
    return not sym.binding and bool(sym.section) and NUMBERED_STRING.fullmatch(sym.name) is not None


def string_bytes(image, sym):
    """The bytes of the object which a local symbol names, through its whole size, if they are one plain string:
    read-only data of the file without a relocated field, whose only NUL is the last byte. Otherwise None."""
    if sym.binding or sym.kind != 1 or not sym.size or not 0 < sym.section < len(image.sections):
        return None
    section = image.section(sym.section)
    if section.kind != 1 or section.flags & 7 != 2:
        return None
    offset = sym.value-(0 if image.kind == 1 else section.address)
    if (image.relocations_at(sym.section, offset-3, offset+sym.size) if image.kind == 1 else
            image.relocated(sym.value, sym.size)):
        return None
    data = image.bytes(sym.section, offset, sym.size)
    return data if data.find(b'\0') == len(data)-1 else None


def _numbered_strings(image):
    table = {}
    for s in image.symtab:
        if numbered_string(s):
            table.setdefault((s.scope, string_bytes(image, s)), []).append(s)
    return table


def same_strings(program, candidate, sym, scope):
    """The numbered strings of a file scope of the program whose bytes equal those of the candidate's sym."""
    data = string_bytes(candidate, sym)
    return [] if data is None or scope is None else program.lookup(_numbered_strings).get((scope, data), [])


def string_record(candidate, sym, original):
    return dict(name=sym.name, original=original.name, address=original.value, size=original.size,
                string=string_bytes(candidate, sym)[:-1].decode('utf-8', 'backslashreplace'))


class Judge:
    def __init__(self, program, candidate, file_record=None, *, symbol_pairs=None):
        self.program, self.candidate = program, candidate
        self.file_record = file_record
        self.symbol_pairs = symbol_pairs if symbol_pairs is not None else {}
        self.section_end = None
        if program.kind not in (2, 3) or candidate.kind != 1:
            raise Unusable('requires a linked ELF program and a relocatable ELF object')
        if not program.symtab or not candidate.symtab:
            raise Unusable('requires .symtab in both inputs')
        # Relocation targets are references, never object boundaries.
        boundaries = {}
        for sym in candidate.symtab:
            if sym.kind in (0, 1, 2) and sym.section and (sym.name or sym.size):
                boundaries.setdefault(sym.section, set()).add(sym.value)
                if sym.size:
                    boundaries[sym.section].add(sym.value+sym.size)
        self.boundaries = {section: sorted(values) for section, values in boundaries.items()}
        self.candidate_files = Counter(s.name for s in candidate.symtab if s.kind == 4)
        self.copy_names = Counter(s.name for s in candidate.symbols
                                  if s.binding and s.name in program.copy_objects)
        self.nonlocal_names = Counter(s.name for s in candidate.symtab if s.binding and s.name)
        self.scopes = {}
        for s in program.symtab:
            if s.kind == 4:
                self.scopes.setdefault(s.name, []).append(s.scope)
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

    def reference(self, rel, section, addend, place):
        return self.named(rel.symbol)

    def named(self, sym):
        if not sym.name:
            return None
        if sym.index in self.symbol_pairs:
            return {self.symbol_pairs[sym.index].value}
        matches = self.by_name.get(sym.name, [])
        if sym.binding == 0 and sym.section:
            file = sym.file
            scope = self.program_scope(file)
            if scope is None:
                return None
            matches = (same_strings(self.program, self.candidate, sym, scope) if numbered_string(sym) else
                       [s for s in matches if s.binding == 0 and s.scope == scope])
        else:
            matches = [s for s in matches if s.binding in (1, 2)]
        addresses = {s.value for s in matches}
        return addresses if len(addresses) <= 1 else None

    def note_string(self, sym):
        """List an accepted reference to a numbered string which has another number in the program: the name
        alone does not establish it."""
        if not numbered_string(sym):
            return
        matches = same_strings(self.program, self.candidate, sym, self.program_scope(sym.file))
        if matches and all(s.name != sym.name for s in matches):
            found, entry = self.result.setdefault('by_string', []), string_record(self.candidate, sym, matches[0])
            if entry not in found:
                found.append(entry)

    def program_scope(self, file):
        if self.file_record is not None:
            record = self.program.file_record(self.file_record)
            if not file or self.candidate_files[file] != 1 or record.name != file:
                raise Unusable('file record name must equal the unique candidate file record name')
            return record.scope
        scopes = self.scopes.get(file, []) if file and self.candidate_files[file] == 1 else []
        if len(scopes) > 1:
            raise Unusable(f'file record name occurs {len(scopes)} times; pass --file-record')
        return scopes[0] if scopes else None

    def covering(self, section, offset):
        symbols = [s for s in self.candidate.section_symbols(section) if
                   s.kind in (0, 1, 2) and (s.name or s.size)]
        covered = [s for s in symbols if s.value <= offset < s.value+s.size or
                   s.value == offset and not s.size]
        # A final one-past pointer still identifies its object. Prefer an object
        # actually containing the target when another starts at this address.
        return covered or ([s for s in symbols if s.size and s.value+s.size == offset]
                           if offset == self.candidate.section(section).size else [])

    def preceding(self, section, offset):
        """An object end or its short zero padding still needs object identity."""
        s = self.candidate.section(section)
        if offset == s.size:
            return []  # Section-end targets retain the covering rule.
        symbols = [sym for sym in self.candidate.section_symbols(section) if
                   sym.kind in (0, 1, 2) and (sym.name or sym.size)]
        previous = [sym for sym in symbols if sym.name and sym.size and sym.value+sym.size <= offset]
        if not previous:
            return []
        end = max(sym.value+sym.size for sym in previous)
        next_start = min((sym.value for sym in symbols if sym.value >= end), default=s.size)
        if offset == end or (end < offset < next_start and next_start-end < s.alignment and
                            s.kind != 8 and not any(self.candidate.bytes(section, end, next_start-end))):
            return [sym for sym in previous if sym.value+sym.size == end]
        return []

    def compare(self, name):
        result = dict(name=name, state='unusable', original_size=None, candidate_size=None,
                      differing_plain_bytes=0, first_differing_offset=None, relocation_fields=[],
                      differing_relocations=[], percentage=0.0, data='verified', data_ranges=[])
        self.result = result
        self.data_bytes = self.fields = 0
        try:
            candidate = self.candidate.function(name)
            files = self.candidate.lookup(_file_names)
            self.candidate_file = candidate.file or (files[0] if len(files) == 1 else '')
            if candidate.binding == 0 and self.candidate_files[self.candidate_file] != 1:
                raise Unusable('local function requires a unique candidate file record')
            scope = (self.program_scope(self.candidate_file)
                     if candidate.binding == 0 or self.file_record is not None else None)
            if candidate.binding == 0:
                if scope is None:
                    raise Unusable('function name requires a unique candidate file record scope in program')
            original = self.symbol_pairs.get(candidate.index)
            if original is None:
                original = self.program.function(name, file=self.candidate_file, binding=candidate.binding, scope=scope)
            if not original.size or not self.program.section(original.section).flags & 4:
                raise Unusable("original function has no file-backed code extent")
            result['original_size'] = original.size
            self.candidate_function = candidate
            result['candidate_size'] = candidate.size
            self.function_symbol = original
            result['original'] = dict(table=original.table, index=original.index,
                                      address=original.value)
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
            if result['state'] != 'exact' and not differences and len(old) == len(new) and not any(
                    f['state'] == 'different' for f in result['differing_relocations']):
                result['state'] = 'unverified'
            if result['data'] == 'unverified':
                result['reason'] = 'uninitialised data: requires unit verification'
        except Unsupported as error:
            result.update(state='unsupported', reason=str(error))
        except Unusable as error:
            result.update(state='unusable', reason=str(error))
        return result

    def range_relocations(self, section, start, size):
        rels = []
        # The fields with r.offset < start+size and r.offset+4 > start.
        for r in self.candidate.relocations_at(section, start-3, start+size):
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

    def startup_pointer(self, bases):
        """Identify the sole reference to a one-word destructor list sentinel.

        Zero-size local labels have no implied extent. Require both halves
        of the linked array, the independently paired pointer place, and an
        explicit unit comparison of the entire input contribution.
        """
        c, p = self.candidate, self.program
        if self.file_record is None or p.kind != 2:
            return
        labels = [s for s in c.symtab if s.name == '__DTOR_LIST__']
        ends = self.by_name.get('__DTOR_END__', [])
        if len(labels) != 1 or len(ends) != 1:
            return
        label, end = labels[0], ends[0]
        start = self.symbol_pairs.get(label.index)
        if (not start or self.by_name.get(label.name) != [start] or
                not 0 < label.section < len(c.sections) or not 0 < start.section < len(p.sections)):
            return
        index = label.section
        sec = c.section(index)
        out = p.section(start.section)
        if (sec.size != 4 or out.size != 8 or c.relocations.get(index) or
                [s for s in c.symtab if s.section == index and s.kind != 3] != [label] or
                any(s.name != '.dtors' or s.kind != 1 or s.flags != 3 or s.alignment != 4
                    for s in (sec, out)) or out.address % 4 or
                c.bytes(index, 0, 4) != b'\xff'*4 or p.bytes(start.section, 0, 8) != b'\xff'*4+bytes(4)):
            return
        # Visiting this independent contribution first must not make any
        # other reference eligible for ordinary in-range resolution.
        refs = [(i, r) for i, rows in c.relocations.items() for r in rows if r.symbol.section == index]
        if len(refs) != 1:
            return
        data, rel = refs[0]
        sym = rel.symbol
        if (rel.kind != 1 or sym.kind != 3 or sym.name or sym.value or sym.size or sym.binding or
                sym.visibility or c.section(data).kind != 1 or c.bytes(data, rel.offset, 4) != b'\x04\0\0\0'):
            return
        pointers = [s for s in c.symtab if s.section == data and s.kind != 3 and s.value == rel.offset]
        if len(pointers) != 1:
            return
        pointer = pointers[0]
        place = self.symbol_pairs.get(pointer.index)
        if not place or not pointer.name or place.name != pointer.name or not 0 < place.section < len(p.sections):
            return
        scope = p.file_record(self.file_record).scope
        if (not label.scope or pointer.scope != label.scope or start.scope != scope or place.scope != scope
                or not end.scope or end.scope == scope or end.scope not in self.scopes.get(start.file, [])
                or start.file != label.file or self.candidate_files[label.file] != 1
                or any(s.kind != 1 or s.binding or s.visibility or s.size
                       for s in (label, start, end, pointer, place))):
            return
        if (label.value or start.value != out.address or end.section != start.section or
                end.value != start.value+4 or bases[index] != {start.value} or
                bases[data] != {place.value-pointer.value} or pointer.value % 4 or place.value % 4 or
                any(s.name != '.data' or s.kind != 1 or s.flags != 3 or s.alignment < 4
                    for s in (c.section(data), p.section(place.section)))):
            return
        for image, section, pos, size, markers in (
                (c, index, 0, 4, [label]), (p, start.section, start.value, 8, [start, end]),
                (c, data, pointer.value, 4, [pointer]), (p, place.section, place.value, 4, [place])):
            if any(s.section == section and s.kind != 3 and s not in markers and
                   s.value < pos+size and s.value+max(1, s.size) > pos for s in image.symtab):
                return
            if image is p and any(i != section and s.flags & 2 and s.size and
                                  s.address < pos+size and s.address+s.size > pos
                                  for i, s in enumerate(p.sections)):
                return
        # The file bytes do not prove a pointer or sentinel overwritten at load time.
        if p.relocated(place.value, 4) or p.relocated(start.value, 8):
            return
        return dict(input_section=index, offset=4, anchor=start.name, target=end.name,
                    section=start.section, base=start.value, pointer=place.name, place=place.value,
                    source_section=data, source_offset=rel.offset)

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
            addresses = self.reference(rel, section, a, place)
            if addresses is None:
                row.update(state='unresolved', reason='duplicate local name without a unique file record')
                return row
            address = (target-a) & 0xffffffff
            # A reference to an external object can bind to storage allocated by
            # the executable's dynamic linker. Never infer this from a suffix.
            if (rel.kind == 1 and not addresses and not sym.section and not sym.value and
                    sym.kind in (0, 1) and sym.binding in (1, 2) and not sym.visibility):
                copy = self.program.copy_objects.get(sym.name)
                if copy:
                    row.update(copy=copy, addend=a)
                    if self.copy_names[sym.name] != 1:
                        row.update(state='unresolved', reason='ambiguous candidate reference to dynamic copy')
                    elif (address == copy['address'] and 0 <= a < copy['size']
                            and sym.size in (0, copy['size'])):
                        row.update(state='equal', reason='verified default-versioned dynamic copy')
                    else:
                        row['reason'] = 'dynamic copy address, addend or extent differs'
                    return row
            equal = address in addresses or (sym.binding in (1, 2) and
                self.program.plt.get(address) == sym.name)
            row['state'] = 'equal' if equal else 'different'
            if equal:
                self.note_string(sym)
            original_bss = any(s.value == address and 0 < s.section < len(self.program.sections) and
                self.program.section(s.section).kind == 8 for s in self.by_name.get(sym.name, []))
            candidate_bss = (0 < sym.section < len(self.candidate.sections) and
                             self.candidate.section(sym.section).kind == 8)
            if original_bss and equal:
                proof = self.storage_by_name(rel, a, address, place)
                if proof:
                    self.result.setdefault('by_name', []).append(proof)
                    return row
            if (candidate_bss or original_bss or sym.section == 0xfff2) and not self.uninitialised_verified(sym, address):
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
        proof = self.section_end
        if (proof and rel.kind == 1 and sym.kind == 3 and sym.section == proof['input_section']
                and section == proof['source_section'] and rel.offset == proof['source_offset']
                and offset == proof['offset'] and place == proof['place']):
            row.update(state='equal' if original_target == proof['base']+offset else 'different',
                       section_end=proof)
            return row
        row['state'], detail = self.data(sym.section, offset, original_target, trail, depth+1)
        if detail:
            row['reason'] = detail
        return row

    def extent(self, section, offset):
        c = self.candidate
        s = c.section(section)
        if not 0 <= offset <= s.size:
            raise Unusable('anonymous data target outside section')
        covering = self.covering(section, offset)
        if covering:
            ends = {sym.value+sym.size for sym in covering if sym.size}
            if len(ends) != 1 or any(not sym.size for sym in covering):
                raise Unusable('anonymous data extent has no unique sized covering symbol')
            return next(iter(ends))-offset, False
        if s.flags & 16:
            if s.flags & 32:
                if s.entry != 1:
                    raise Unsupported('unsupported mergeable string entry size')
                blob = c.bytes(section, offset, s.size-offset)
                end = blob.find(b'\0')
                if end < 0:
                    raise Unusable('unterminated mergeable string')
                return end+1, False
            return s.entry, False
        if offset == s.size:
            raise Unusable('anonymous data target outside section')
        boundaries = self.boundaries.get(section, [])
        index = bisect_right(boundaries, offset)
        end = min(s.size, boundaries[index]) if index < len(boundaries) else s.size
        return end-offset, True

    def data(self, section, offset, address, trail, depth):
        if depth > MAX_DEPTH:
            return 'unresolved', 'data recursion depth exceeds bound'
        s = self.candidate.section(section)
        if s.flags & 16 and not s.flags & 32:
            if not 0 <= offset < s.size:
                raise Unusable('anonymous data target outside section')
            interior = offset % s.entry
            if address % s.entry != interior:
                return 'different', 'original constant entry offset differs'
            offset -= interior
            address -= interior
        key = (section, offset)
        if key in trail:
            return 'unresolved', 'cyclic data relocation'
        function = self.candidate_function
        if function is not None and section == function.section and function.value <= offset < function.value+function.size:
            expected = self.function_symbol.value+offset-function.value
            return ('equal', '') if address == expected else ('different', 'function-relative target differs')
        covering = self.covering(section, offset)
        if not covering:
            for sym in self.preceding(section, offset):
                addresses = self.named(sym)
                expected_base = (address-(offset-sym.value)) & 0xffffffff
                if addresses is None or expected_base not in addresses:
                    return 'unresolved', 'object-relative target has no established identity'
                self.note_string(sym)
        if covering:
            for sym in covering:
                addresses = self.named(sym)
                if addresses is None:
                    return 'unresolved', 'covered target has no unique file-scoped symbol'
                expected_base = (address-(offset-sym.value)) & 0xffffffff
                if expected_base not in addresses:
                    return 'different', 'covered target symbol or offset differs'
                self.note_string(sym)
            original_bss = any(ps.value == ((address-offset+sym.value) & 0xffffffff) and
                0 < ps.section < len(self.program.sections) and self.program.section(ps.section).kind == 8
                for sym in covering for ps in self.by_name.get(sym.name, []))
            if s.kind == 8 or original_bss:
                if all(self.uninitialised_verified(sym, address-offset+sym.value) for sym in covering):
                    return 'equal', ''
                self.result['data'] = 'unverified'
                self.result['data_ranges'].append(dict(section=s.name, offset=offset,
                    size=0 if offset == s.size else s.size-offset, alignment=s.alignment, uninitialised=True))
                return 'unresolved', 'uninitialised data: requires unit verification'
            if s.flags & 4:
                return 'equal', ''
        elif s.flags & 4:
            return 'unresolved', 'anonymous code target has no established identity'
        elif s.flags & 1:
            return 'unresolved', 'anonymous writable data target has no established identity'
        size, inferred = self.extent(section, offset)
        return self.compare_range(section, offset, address, size, inferred, trail, depth)

    def allow_writable(self, section):
        return False

    def uninitialised_verified(self, sym, address):
        return False

    def storage_by_name(self, rel, addend, address, place):
        """Uninitialised program storage named by a symbol which the candidate leaves undefined.

        The candidate object provides no storage for an undefined name, so no comparison of this object
        can verify any. In an executable, a default-visible global or weak reference binds to the one
        global or weak definition of its name; that name and the operand are then the whole proof, as
        for initialised data and calls. This establishes the reference, not which file defines the
        storage: whether the unit's own definitions are complete is the unit check's question.

        Returns the record for the result's by_name, or None when any condition fails. Storage which the
        dynamic linker writes, such as a copy of a library object, is never established by a name.
        """
        sym, p = rel.symbol, self.program
        if (p.kind != 2 or sym.section or sym.binding not in (1, 2) or sym.visibility or sym.kind not in (0, 1)
                or sym.value or '@' in sym.name or self.nonlocal_names[sym.name] != 1):
            return None
        definitions = [s for s in self.by_name.get(sym.name, []) if s.binding in (1, 2)]
        if len(definitions) != 1:
            return None
        target = definitions[0]
        if (target.value != address or target.kind not in (0, 1) or target.visibility
                or not 0 < target.section < len(p.sections) or sym.size not in (0, target.size)):
            return None
        section = p.section(target.section)
        if section.kind != 8 or section.flags & 0x400:
            return None
        offset = addend+(4 if rel.kind == 2 else 0)
        if not 0 <= offset <= target.size:
            return None
        if p.relocated(address, max(1, target.size)) or p.relocated(place, 4):
            return None
        return dict(name=sym.name, kind=KINDS[rel.kind], place=place, address=address, addend=addend,
                    size=target.size, section=section.name)

    def compare_range(self, section, offset, address, size, inferred, trail=(), depth=0):
        s = self.candidate.section(section)
        key = (section, offset)
        range_record = dict(section=s.name, offset=offset, size=size,
            alignment=s.alignment, inferred=inferred, uninitialised=s.kind == 8, relocation_fields=[])
        self.result['data_ranges'].append(range_record)
        if s.kind == 8:
            self.result['data'] = 'unverified'
            return 'unresolved', 'uninitialised data: requires unit verification'
        self.data_bytes += size
        if self.data_bytes > MAX_DATA_BYTES:
            raise Unusable('data comparison bytes exceed bound')
        new = self.candidate.bytes(section, offset, size)
        try:
            oi, oo = self.program.at(address, size)
            if self.program.section(oi).kind == 8:
                self.result['data'] = 'unverified'
                range_record['original_uninitialised'] = True
                return 'unresolved', 'uninitialised data: requires unit verification'
            if self.program.section(oi).flags & 4:
                return 'unresolved', 'anonymous original code target has no established identity'
            if not self.covering(section, offset) and self.program.section(oi).flags & 1 and not self.allow_writable(section):
                return 'unresolved', 'anonymous original writable data target has no established identity'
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


def compare(program, candidate, *, name=None, all_functions=False, file_record=None):
    judge = Judge(program, candidate, file_record)
    names = sorted({s.name for s in candidate.symtab if s.kind == 2 and s.section and s.name}) if all_functions else [name]
    if not names or names == [None]:
        raise Unusable('no requested function symbols')
    rows = [judge.compare(n) for n in names]
    code = 2 if any(r['state'] in ('unusable', 'unsupported') for r in rows) else 1 if any(r['state'] != 'exact' for r in rows) else 0
    return rows, code
