"""Measure a disposable C++98 declaration on ia32 without linking or executing it."""
from hashlib import sha256
from pathlib import Path
import re
from types import SimpleNamespace

from match import ELF
from . import build, calibration, type_declarations
from .source import masked
from .type_signatures import qualified
from .util import atomic_bytes, atomic_json, digest


_FIELDS = 'ReconProbeFields'
_OBJECT = 'ReconProbeInstance'
_SIZE = 'ReconProbeSize'
_UNIT = 'ReconProbeLayout.cpp'


def _source(header, text, owner, declaration):
    if (not re.fullmatch(r'[A-Za-z_][A-Za-z_0-9]*(?:::[A-Za-z_][A-Za-z_0-9]*)*', owner)
            or not re.fullmatch(r'[A-Za-z_0-9./+-]+', header)
            or any(part in ('', '.', '..') for part in header.split('/'))
            or declaration['name'] != owner or 'ReconProbe' in text):
        raise ValueError('unsafe or inconsistent layout probe identity')
    candidates = [row for row in type_declarations.analyze(text)['declarations'] if row['name'] == owner]
    if len(candidates) != 1 or candidates[0]['issues']:
        raise ValueError('no unique supported class declaration for '+owner)
    selected = candidates[0]
    names = [f['name'] for f in declaration.get('fields', selected['fields'])]
    if (len(names) > 256 or len(names) != len(set(names)) or
            any(not re.fullmatch(r'[A-Za-z_][A-Za-z_0-9]*', n) for n in names)):
        raise ValueError('invalid probe fields')
    known = {f['name'] for f in selected['fields'] if '&' not in f['type']}
    fields = [name for name in names if name in known]
    unit = f'#include "{header}"\nunsigned int {_SIZE} = sizeof({owner});\n'
    if fields:
        # A static data member can name private members without changing the
        # instance layout. Its initializer references a declared, never defined object.
        short = owner.split('::')[-1]
        code = masked(text)
        openings = [m.end() for m in re.finditer(
            rf'\b(?:class|struct)\s+{short}\b\s*(?::[^;{{}}]*)?{{', code)
            if code.count('\n', 0, m.start())+1 == selected['line']]
        if len(openings) != 1:
            raise ValueError('ambiguous layout probe insertion point')
        i = openings[0]
        text = text[:i]+f' static const void* {_FIELDS}[];'+text[i:]
        unit += f'extern {owner} {_OBJECT};\nconst void* {owner}::{_FIELDS}[] = {{\n'
        unit += ',\n'.join('    &'+_OBJECT+'.'+name for name in fields)+'\n};\n'
    return text, unit, fields, sorted(set(names)-set(fields))


def _read(obj, owner, fields):
    if obj.kind != 1:
        raise ValueError('expected a relocatable layout object')

    def symbol(name):
        rows = [s for s in obj.symtab if s.name == name]
        if len(rows) != 1 or rows[0].binding != 1:
            raise ValueError('missing or ambiguous layout symbol '+name)
        return rows[0]

    def words(name, count):
        s = symbol(name)
        section = obj.section(s.section)
        if (s.kind != 1 or s.size != count*4 or s.value % 4 or section.name != '.data'
                or section.kind != 1 or section.flags != 3):
            raise ValueError('invalid layout symbol '+name)
        data = obj.bytes(s.section, s.value, s.size)
        relocations = [r for r in obj.relocations.get(s.section, [])
                       if r.offset < s.value+s.size and r.offset+4 > s.value]
        return s, [int.from_bytes(data[i:i+4], 'little') for i in range(0, len(data), 4)], relocations

    _, (size,), rels = words(_SIZE, 1)
    if rels or not 0 < size <= 1 << 24:
        raise ValueError('invalid layout size')
    if not fields:
        return size, {}
    instance = symbol(_OBJECT)
    if instance.section or instance.kind not in (0, 1) or instance.value:
        raise ValueError('layout instance must be external')
    name = '_ZN'+''.join(str(len(n))+n for n in [*owner.split('::'), _FIELDS])+'E'
    array, offsets, rels = words(name, len(fields))
    # An ia32 R_386_32 pointer to the external object stores the field
    # displacement as an in-place addend. No runtime initialization is evidence.
    if (len(rels) != len(fields) or any(offset >= size for offset in offsets)
            or any(r.kind != 1 or r.symbol != instance or r.offset != array.value+i*4
                   for i, r in enumerate(rels))):
        raise ValueError('invalid layout field relocations or displacements')
    return size, dict(zip(fields, offsets))


def probe(item, search, sources, declaration, folder):
    """Compile only a private copy. Return compiler observations, never match evidence."""
    folder = Path(folder)
    header = item.plan['header']
    owner = qualified(item.plan['table'])
    if (search.doc != item.doc or len(item.doc['includes']) != 1
            or item.prefix != item.doc['includes'][0]+'/' or sources.keys() != item.sources.keys() or
            {item.prefix+n for n in sources} != item.doc['pins'].keys() or _UNIT in sources):
        raise ValueError('inconsistent layout inputs')
    for name, text in sources.items():
        original = item.sources[name]
        # The caller verifies provenance of the converted reference headers.
        if (sha256(original.encode()).hexdigest() != item.doc['pins'][item.prefix+name]
                or text != original and not name.lower().endswith(('.h', '.hpp', '.inl', '.inc'))):
            raise ValueError('unexpected layout input '+name)
    temporary_header, unit, fields, missing = _source(header, sources[header], owner, declaration)
    spec = calibration.spec(search, item.doc)
    with calibration.workspace(item.config) as temporary:
        root = Path(temporary)/'tree'
        work = Path(temporary)/'output'
        work.mkdir()
        calibration.snapshot(search, root)
        copies = {**sources, header: temporary_header, _UNIT: unit}
        for name, text in copies.items():
            if text != item.sources.get(name):
                build.tree_path(root, item.prefix+name).write_bytes(text.encode())
        isolated = SimpleNamespace(root=root, kit_config=item.config)
        checkout = '/checkout/'+item.prefix
        command = [spec['compiler'], *spec['options'], '-I', checkout.rstrip('/'),
                   '-MD', '-MF', 'unit.d', '-MT', 'unit.o', '-c', checkout+_UNIT, '-o', 'unit.o']
        result = build.compile_step(isolated, spec['kit'], command, work)
        atomic_bytes(folder/'probe.cpp', unit.encode())
        if result.returncode:
            atomic_bytes(folder/'probe.log', (result.stdout or '').encode())
            raise ValueError('layout probe compile failed for '+owner+' (see probe.log)')
        dependencies = build.dependency_hashes(root, build.dependencies((work/'unit.d').read_text()))
        for name in (_UNIT, header):
            if dependencies.get(checkout+name, {}).get('sha256') != sha256(copies[name].encode()).hexdigest():
                raise ValueError('missing layout probe dependency '+name)
        obj = ELF.read(work/'unit.o')
        atomic_bytes(folder/'probe.o', obj.data)
        size, offsets = _read(obj, owner, fields)
    report = dict(status='diagnostic', owner=owner, size=size, offsets=offsets, missing=missing,
                  fingerprint=search.fingerprint, command=command, object_sha256=sha256(obj.data).hexdigest(),
                  dependencies_sha256=digest(dependencies), header=header,
                  header_sha256=sha256(sources[header].encode()).hexdigest())
    atomic_json(folder/'probe.json', report)
    return report
