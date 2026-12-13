"""Bounded PE32/COFF function comparison. Location hints cannot establish an exact match."""
from hashlib import sha256
import json
import struct

from .elf import Unusable
from .pdb import procedures

MAX_HINTS = 4*1024*1024
KINDS = {6: 'DIR32', 7: 'DIR32NB', 20: 'REL32'}


def _unique(items):
    result = dict(items)
    if len(items) != len(result):
        raise Unusable('duplicate hint key')
    return result


def _hints(pe, data):
    if len(data) > MAX_HINTS:
        raise Unusable('hint file too large')
    document = json.loads(data, object_pairs_hook=_unique)
    if (type(document) is not dict or set(document) != {'version', 'program_sha256', 'functions'}
            or type(document['version']) is not int or document['version'] != 1
            or document['program_sha256'] != sha256(pe.data).hexdigest()):
        raise Unusable('expected version 1 hints for this image digest')
    entries = document['functions']
    if type(entries) is not dict or not 0 < len(entries) <= 16384:
        raise Unusable('invalid hint count')
    spans = {}
    for name, entry in entries.items():
        if (not name or not name.isprintable() or type(entry) is not dict
                or set(entry) != {'rva', 'size', 'evidence'}
                or type(entry['evidence']) is not str or not entry['evidence'].strip()):
            raise Unusable('invalid hint or missing evidence')
        rva, size = entry['rva'], entry['size']
        if type(rva) is not int or type(size) is not int or rva < 0 or size <= 0:
            raise Unusable('invalid hint extent')
        spans[name] = (rva, size)
    end = 0
    for rva, size in sorted(spans.values()):
        if end > rva:
            raise Unusable('overlapping hints')
        pe.read_range(rva, size, executable=True)
        end = rva+size
    return spans


def _field(pe, old, rva, rel, spans, verified):
    off = rel.offset
    record = dict(offset=off, kind=KINDS[rel.kind], candidate_target=rel.target,
                  addend=rel.addend, state='unresolved')
    if off+4 > len(old):
        record.update(state='different', reason='field exceeds original size')
        return record
    value, = struct.unpack_from('<I', old, off)
    if rel.kind == 20:
        value += rva+off+4
    elif rel.kind == 6:
        value -= pe.base
    actual = value & 0xffffffff
    record['original_target_rva'] = actual
    if actual in pe.imports and rel.target.startswith('__imp_'):
        # The image names a DLL, but the object alone cannot identify
        # the import library the linker would use. Preserve both names.
        library, name = pe.imports[actual]
        record['original_import'] = dict(library=library, name=name)
        record['reason'] = 'import library binding unverified'
        return record
    if not rel.target_external or not rel.target_procedure or rel.target not in spans:
        record['reason'] = 'no unique external procedure for relocation'
        return record
    start, size = spans[rel.target]
    if rel.addend >= size:
        record['reason'] = 'addend outside procedure'
        return record
    expected = start+rel.addend
    record['expected_target_rva'] = expected
    if not verified:
        record['reason'] = 'target known only by hint'
    elif actual != expected:
        record.update(state='different', reason='relocation target differs')
    else:
        record['state'] = 'equal'
    return record


def _compare(pe, obj, name, spans, verified):
    row = dict(name=name, state='unusable', verified_boundary=False, reason='',
               rva=None, original_size=None, candidate_size=None, equal_bytes=0,
               percentage=None, relocation_fields=[], first_differing_offset=None,
               differing_plain_bytes=0)
    functions = obj.functions.get(name, ())
    if len(functions) != 1:
        row['reason'] = 'missing or ambiguous candidate definition'
        return row
    fn = functions[0]
    if fn.error or not fn.external:
        row['reason'] = fn.error or 'candidate has no external identity'
        return row
    row.update(candidate_size=len(fn.code), candidate_basis=fn.basis)
    if name not in spans:
        row.update(state='unverified', reason='no unique original name and extent')
        return row
    rva, size = spans[name]
    old = pe.read_range(rva, size, executable=True)
    row.update(rva=rva, original_size=size, verified_boundary=verified)
    # Walk in offset order. A relocation consumes all four bytes, including
    # when it is unresolved, even if its raw addend equals the linked field.
    pos = equal = 0
    common = min(size, len(fn.code))
    first = common if size != len(fn.code) else common+1
    for rel in [*fn.relocations, None]:
        limit = min(common, rel.offset) if rel else common
        for i in range(pos, limit):
            if old[i] == fn.code[i]:
                equal += 1
            else:
                first = min(first, i)
                row['differing_plain_bytes'] += 1
        if rel is None:
            break
        field = _field(pe, old, rva, rel, spans, verified)
        row['relocation_fields'].append(field)
        if field['state'] == 'equal':
            equal += 4
        elif field['state'] == 'different':
            first = min(first, rel.offset)
        pos = rel.offset+4

    total = max(size, len(fn.code))
    row.update(equal_bytes=equal, percentage=round(100*equal/total, 6))
    if first <= common:
        row.update(first_differing_offset=first, state='different',
                   reason='size, plain bytes or relocation target differs')
    elif not verified:
        row.update(state='unverified', reason='original location and size are provisional')
    elif equal < total:
        row.update(state='unverified', reason='unresolved relocation target')
    else:
        row['state'] = 'exact'
    return row


def compare(pe, obj, *, name=None, all_functions=False, hints=None, pdb=None):
    if hints is not None and pdb is not None:
        raise Unusable('choose one original evidence source')
    if pdb is not None:
        spans = procedures(pe, pdb)
    elif hints is not None:
        spans = _hints(pe, hints)
    else:
        spans = {}
    names = sorted(obj.functions) if all_functions else [name]
    if not names or (not name and not all_functions) or (name is not None and all_functions):
        raise Unusable('select one function or all object definitions')
    rows = [_compare(pe, obj, n, spans, pdb is not None) for n in names]
    code = 2 if any(r['state'] == 'unusable' for r in rows) else int(any(r['state'] != 'exact' for r in rows))
    return rows, code


def render(rows):
    for row in rows:
        score = row['percentage']
        summary = f"{row['name']}: {row['state']}"
        if score is not None:
            scope = 'PDB' if row['verified_boundary'] else 'provisional'
            summary += (f" {score:.2f}% ({scope} RVA 0x{row['rva']:x}, "
                        f"sizes {row['original_size']}/{row['candidate_size']})")
        if row['first_differing_offset'] is not None:
            summary += f" first difference +0x{row['first_differing_offset']:x}"
        yield summary+(' '+row['reason'] if row['reason'] else '')
        for field in row['relocation_fields']:
            if field['state'] != 'equal':
                slot = field.get('original_import')
                target = f" -> {slot['library']}!{slot['name']}" if slot else ''
                yield (f"  +0x{field['offset']:x} {field['kind']} {field['candidate_target']} "
                       f"{field['state']} ({field['reason']}){target}")
