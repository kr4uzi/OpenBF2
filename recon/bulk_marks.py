"""Mark every function of an installed file which is not proven exact.

The marks share existing lines, so no assertion, include or __LINE__ moves. The source position of a
function comes from the debug information of a second, private compilation. A body without an exact
comparison is always marked: `different` or `unverified` with the original symbol if one was compared,
`unverified` alone if no code of it was compared. Marks describe a result. They never establish one.

A stub of the corpus comes with its own mark, `stub` with the original function it stands for where that is
known. The mark stays through every installation. A stub is compared with nothing and gets no other mark. A
placeholder of the corpus, an empty body which gives a unit the name of an original function, keeps its own mark
`placeholder` in the same way and gets no other.
"""
from bisect import bisect_right
from collections import defaultdict
import copy
import os
import re
import struct

from match import ELF, Unusable

from . import build, bulk, bulk_convert, bulk_lines, bulk_listing
from .config import ReconError


_MARK = re.compile(r'/\* RECON: (?:partial|different|unverified)(?: [0-9]+:[0-9]+)*(?: and [0-9]+ more)? \*/ ')
# Part of the source, unlike the other marks: a stub, whose body has no original to be compared with, and a
# placeholder, whose empty body keeps its own mark. Neither gets a mark of an installation.
_STUB = re.compile(r'/\* RECON: (?:stub(?: [0-9]+:[0-9]+)?|placeholder) \*/ $')
_MISSING = re.compile(r'^/\* RECON: missing [^\n]*\*/\n', re.M)
_NUMBERED = re.compile(r'^[ \t]*#[ \t]*line\b[^\n]*', re.M)
_GENERATED = re.compile(r'_GLOBAL__|__tcf_|_Z41__static_initialization_and_destruction_0')
_SHOWN = 3


def strip(text):
    """The source without the marks of an installation."""
    return _MISSING.sub('', _MARK.sub('', text))


# --- debug information -------------------------------------------------------------------------

# Forms of a fixed size. The four references count from the start of their compile unit.
_SIZES = {0x01: 4, 0x05: 2, 0x06: 4, 0x07: 8, 0x0b: 1, 0x0c: 1, 0x0e: 4, 0x10: 4,
          0x11: 1, 0x12: 2, 0x13: 4, 0x14: 8}
_REFERENCES = (0x11, 0x12, 0x13, 0x14)
# Attributes which locate a function: line table, low address, origin, file, line and specification.
_LOCATING = (0x10, 0x11, 0x31, 0x3a, 0x3b, 0x47)


class _Reader:
    def __init__(self, data, at=0):
        self.data, self.at = data, at

    def unsigned(self, size):
        value = int.from_bytes(self.data[self.at:self.at+size], 'little')
        self.at += size
        return value

    def leb(self, signed=False):
        value = shift = 0
        while True:
            byte = self.data[self.at]
            self.at += 1
            value |= (byte & 127) << shift
            shift += 7
            if not byte & 128:
                return value-(1 << shift) if signed and byte & 64 else value

    def string(self):
        end = self.data.index(0, self.at)
        value = self.data[self.at:end].decode('utf-8', 'replace')
        self.at = end+1
        return value

    def form(self, form, unit):
        if form == 0x16:
            form = self.leb()
        size = _SIZES.get(form)
        if size is not None:
            value = self.unsigned(size)
            return unit+value if form in _REFERENCES else value
        if form in (0x03, 0x04, 0x09, 0x0a):
            size = self.leb() if form == 0x09 else self.unsigned({0x03: 2, 0x04: 4, 0x0a: 1}[form])
            self.at += size
            return None
        if form == 0x08:
            return self.string()
        if form in (0x0d, 0x0f):
            return self.leb(form == 0x0d)
        if form == 0x15:
            return unit+self.leb()
        raise Unusable('debug information: unsupported form')


def _files(data, at):
    """{file number: normalized path} of one line table."""
    reader = _Reader(data, at)
    reader.at += 4+2+4+1
    reader.at += 3
    opcodes = reader.unsigned(1)
    reader.at += opcodes-1
    folders = ['']
    while data[reader.at]:
        folders.append(reader.string())
    reader.at += 1
    result = {}
    while data[reader.at]:
        name, folder = reader.string(), reader.leb()
        reader.leb(), reader.leb()
        result[len(result)+1] = os.path.normpath(os.path.join(folders[folder], name))
    return result


def _shapes(data, at):
    """{code: (tag, attributes, size, fields)} of one abbreviation table.

    Where every form has a fixed size, `size` is that of an entry and `fields` holds (attribute, offset, size,
    reference) of each attribute which locates a function. Elsewhere `size` is None.
    """
    shapes, table = {}, _Reader(data, at)
    while code := table.leb():
        tag = table.leb()
        table.at += 1
        row = []
        while (pair := (table.leb(), table.leb())) != (0, 0):
            row.append(pair)
        size, fields = 0, []
        for name, form in row:
            if form not in _SIZES:
                size = None
                break
            if name in _LOCATING:
                fields.append((name, size, _SIZES[form], form in _REFERENCES))
            size += _SIZES[form]
        shapes[code] = tag, row, size, fields
    return shapes


def positions(image):
    """{symbol name: (path, line)} for every function which an object defines.

    Compile units and subprograms keep values. Another entry whose forms all have a fixed size is passed over
    at once; any other entry is read form by form.
    """
    index = {s.name: i for i, s in enumerate(image.sections)}
    if '.debug_info' not in index:
        return {}
    def content(name):
        return image.bytes(index[name], 0, image.sections[index[name]].size) if name in index else b''
    info, abbreviations, lines = content('.debug_info'), content('.debug_abbrev'), content('.debug_line')
    moved = {}
    for section in image.sections:
        if section.kind == 9 and section.info == index['.debug_info']:
            for offset, value in struct.iter_unpack('<II', image.data[section.offset:section.offset+section.size]):
                symbol = image.tables[section.link][value >> 8]
                moved[offset] = symbol.section, symbol.value
    twins = defaultdict(list)
    for s in image.symtab:
        if s.kind == 2 and s.section:
            twins[s.section, s.value].append(s.name)
    result, at, tables, reader = {}, 0, {}, _Reader(info)
    while at < len(info):
        unit = at
        end = at+4+int.from_bytes(info[at:at+4], 'little')
        table = int.from_bytes(info[at+6:at+10], 'little')
        if table not in tables:
            tables[table] = _shapes(abbreviations, table)
        shapes = tables[table]
        at += 11
        entries, files = {}, {}
        while at < end:
            here, code = at, info[at]
            at += 1
            if code & 128:
                reader.at = here
                code = reader.leb()
                at = reader.at
            if not code:
                continue
            tag, row, size, fields = shapes[code]
            if size is not None and tag not in (0x11, 0x2e):
                at += size
                continue
            values = {}
            if size is not None:
                for name, offset, width, reference in fields:
                    place = at+offset
                    value = int.from_bytes(info[place:place+width], 'little')+(unit if reference else 0)
                    if name == 0x11 and place in moved:
                        home, base = moved[place]
                        value = home, base+value
                    values[name] = value
                at += size
            else:
                reader.at = at
                for name, form in row:
                    place = reader.at
                    value = reader.form(form, unit)
                    if name == 0x11 and place in moved:
                        home, base = moved[place]
                        value = home, base+value
                    values[name] = value
                at = reader.at
            if tag == 0x11 and 0x10 in values:
                files = _files(lines, values[0x10])
            if tag == 0x2e:
                entries[here] = values
        for values in entries.values():
            start = values.get(0x11)
            if start not in twins:
                continue
            row, seen = values, 0
            while row is not None and 0x3b not in row and seen < 4:
                row, seen = entries.get(row.get(0x31, row.get(0x47))), seen+1
            if row and 0x3b in row and row.get(0x3a) in files:
                for name in twins[start]:
                    result[name] = files[row[0x3a]], row[0x3b]
        at = end
    return result


# --- source ------------------------------------------------------------------------------------

def bodies(text):
    """[(first header line, line of the brace, offset of the brace)], with lines counted from one."""
    masked = bulk_convert.MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
    masked = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), masked, flags=re.M)
    starts = [0]+[m.end() for m in re.finditer('\n', masked)]
    result = []
    for first, last, header in bulk_lines.functions(text):
        at = starts[first]+re.search(r'\S', masked[starts[first]:]).start()
        # The header keeps its text. Its first occurrence from the first line on ends before the brace.
        at = masked.index(header, at)+len(header)
        brace = masked.index('{', at)
        result.append((first+1, bisect_right(starts, brace), brace))
    return result


def annotate(text, labels, partial=None, missing=()):
    """Add marks. `labels` holds {offset of a brace: mark}."""
    if strip(text) != text:
        raise ReconError('bulk: source is marked already')
    parts, at = [], 0
    for offset in sorted(labels):
        parts += [text[at:offset], labels[offset]+' ']
        at = offset
    text = ''.join(parts)+text[at:]
    if partial is not None:
        text = ('/* RECON: partial '+partial).rstrip()+' */ '+text
    if missing:
        text += ('' if text.endswith('\n') else '\n')+''.join(f'/* RECON: missing {m} */\n' for m in missing)
    return text


def _label(states):
    """One mark for all original functions of a body, or None if every one is exact.

    The empty key stands for emitted code without an original function to compare it with.
    """
    open_ = sorted(((state != 'different', key) for key, state in states.items() if state != 'exact'),
                   key=lambda r: (r[0], [int(n) for n in r[1].split(':') if n]))
    if not states:
        return '/* RECON: unverified */'
    if not open_:
        return None
    state = 'unverified' if open_[0][0] else 'different'
    keys = [key for _, key in open_ if key]
    more = [f'and {len(keys)-_SHOWN} more'] if len(keys) > _SHOWN else []
    return ' '.join(['/* RECON:', state, *keys[:_SHOWN], *more, '*/'])


def _debug(snapshot, keys):
    """Objects with debug information for the same source with its physical line numbers."""
    corpus = copy.copy(snapshot.corpus)
    corpus.root = bulk.folder(corpus.config, 'marks')/'tree'
    corpus._closures, corpus._hashes = {}, {}
    corpus.profile = dict(corpus.profile, sets={k: dict(v, options=[*v['options'], '-g'])
                                                for k, v in corpus.profile['sets'].items()})
    wanted = {p.relative_to(snapshot.corpus.root).as_posix(): p for p in snapshot.corpus.root.rglob('*') if p.is_file()}
    for path in list(corpus.root.rglob('*')) if corpus.root.is_dir() else ():
        if path.is_file() and path.relative_to(corpus.root).as_posix() not in wanted:
            path.unlink()
    for name, path in wanted.items():
        data, target = _NUMBERED.sub('', path.read_text(encoding='utf-8')).encode(), corpus.root/name
        if not target.is_file() or target.read_bytes() != data:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
    units = {k: snapshot.units[k] for k in keys}
    return bulk.compile_all(corpus, units, area=bulk.folder(corpus.config, 'marks')/'objects')


def source(snapshot, keys, names):
    """{corpus file: {offset: mark}} for the files `names`, measured in the units `keys`."""
    image = ELF.read(snapshot.corpus.config.original(bulk.PROGRAM))
    originals = defaultdict(list)
    for s in image.symtab:
        if s.kind == 2:
            originals[s.value].append(s)
    states, compared = {}, defaultdict(dict)
    for key in keys:
        for name, address, _, state, _ in snapshot.scores.get(key, ()):
            if not originals.get(address):
                continue
            found = [s for s in originals[address] if s.name == name] or originals[address]
            sid = build.record_key(found[0])
            compared[key][name] = sid
            if states.get(sid) != 'exact':
                states[sid] = state if state in ('exact', 'different') else states.get(sid, 'unverified')
    places = defaultdict(lambda: defaultdict(set))
    builds = _debug(snapshot, keys)
    failed = [k for k, r in builds.items() if r['status'] != 'ok']
    if failed:
        raise ReconError('bulk: cannot locate functions of '+', '.join(failed[:4]))
    for key, row in builds.items():
        unit = snapshot.units[key]
        for name, (path, line) in positions(ELF.read(row['folder']/'unit.o')).items():
            if bulk_listing.qualified(name)[-1].startswith('stub_') and name not in compared[key]:
                # A stub can share the line of the next function.
                continue
            if unit.get('seed'):
                # A seeded compilation runs in the source folder and names its own files from there.
                path = os.path.normpath(os.path.join('/checkout/src', path))
            if path.startswith('/checkout/') and not _GENERATED.match(name):
                path = path.removeprefix('/checkout/')
                # The compiler saw the unit under the file name of its record.
                places[unit['name'] if path == unit['path'] else path][line].add(compared[key].get(name))
    result = {}
    for name in names:
        text, marks = (snapshot.corpus.root/name).read_text(encoding='utf-8'), {}
        for first, last, brace in bodies(text):
            if _STUB.search(text, max(0, brace-60), brace):
                continue
            own = set().union(*(places[name][n] for n in range(first, last+1) if n in places[name]))
            known = {sid: states[sid] for sid in own if sid}
            if known and None in own and all(s == 'exact' for s in known.values()):
                known[''] = 'unverified'
            label = _label(known)
            if label:
                marks[brace] = label
        result[name] = marks
    return result


def missing(rows):
    """Readable names of original functions which a file does not define."""
    return [row[0]+' '+'::'.join(bulk_listing.qualified(row[1])).replace('*/', '* /') for row in rows
            if not _GENERATED.match(row[1])]
