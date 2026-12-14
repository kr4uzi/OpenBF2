"""Explain unplaced byte strings referenced by one differing foreign weak copy.

These observations identify the object-side references and the linked keeper.
They establish no linked string address, unit placement, match or regression fact.
"""
from hashlib import sha256


def _key(symbol):
    return f'{symbol.table}:{symbol.index}'


def _single(values):
    first, = values
    return first


def _references(obj, index, start, end):
    section = obj.section(index)
    if ((section.kind, section.flags, section.entry) != (1, 0x32, 1) or obj.relocations.get(index)
            or not 0 <= start < end <= section.size or end-start < 2
            or sum(s.name == section.name for s in obj.sections) != 1):
        return None
    data = obj.bytes(index, start, end-start)
    if ((start and obj.bytes(index, start-1, 1) != b'\0') or data.find(b'\0') != len(data)-1):
        return None
    anchor = _single(s for s in obj.symbols if s.section == index)
    if anchor.kind != 3 or anchor.binding or anchor.name or anchor.value or anchor.size:
        return None
    uses = []
    # Include references from unpaired objects, other code and padding. A
    # single supported reference cannot excuse an unaccounted-for use.
    for source, rels in obj.relocations.items():
        for rel in rels:
            if rel.symbol.section != index:
                continue
            if rel.symbol != anchor or rel.kind != 1:
                return None
            pos = int.from_bytes(obj.bytes(source, rel.offset, 4), 'little')
            if pos >= section.size or start < pos < end:
                return None
            if pos == start:
                if any(r is not rel and abs(r.offset-rel.offset) < 4 for r in rels):
                    return None
                uses.append((source, rel.offset))
    return uses


def _explain(judge, report, span):
    obj, image = judge.o, judge.p
    index, start, size = span['input_section'], span['offset'], span['size']
    uses = _references(obj, index, start, start+size)
    if not uses:
        return None
    section = _single({s for s, _ in uses})
    code = obj.section(section)
    fn = _single(s for s in obj.symbols if s.section == section and s.kind != 3)
    if (code.kind != 1 or code.flags != 6 or code.name != '.gnu.linkonce.t.'+fn.name
            or fn.kind != 2 or fn.binding != 2 or fn.visibility or fn.value or fn.size != code.size
            or fn.index not in judge.foreign or fn.index in judge.undecided_functions):
        return None
    kept = judge.pairs[fn.index]
    if (kept.binding != 2 or kept.kind != 2 or not kept.size or kept.visibility or kept.name != fn.name
            or image.functions[fn.name] != [kept] or obj.functions[fn.name] != [fn]
            or any(s != kept and s.kind != 3 and s.section == kept.section and s.value < kept.value+kept.size
                   and s.value+max(s.size, 1) > kept.value for s in image.symbols)):
        return None
    layout = _single(r for r in judge.layout if (r['symbol_table'], r['symbol_index']) == (kept.table, kept.index))
    if layout['unit_basis'] not in ('anchored', 'bounded') or layout['unit_candidates']:
        return None
    owner = image.file_record(layout['emitted_index'])
    if owner.scope == judge.key or judge.owner(layout) != owner.scope:
        return None
    label = obj.section(index).name+f'+0x{start:x}'
    literal = _single(r for r in report['header_copies'] if r['check'] == 'rodata' and r['name'] == label)
    coverage = _single(r for r in report['checks'] if r['check'] == 'coverage' and r['name'] == label)
    if (literal['state'] != 'different' or coverage['state'] != 'unverified'
            or literal['size'] != size or coverage['size'] != size):
        return None
    result = _single(r['function'] for r in report['header_copies'] if r['check'] == 'headers'
                     and r['name'] == fn.name and r['state'] == 'different')
    if (result['original'] != dict(table=kept.table, index=kept.index, address=kept.value)
            or result['candidate_size'] != fn.size or result['original_size'] != kept.size):
        return None
    offsets = sorted(offset for _, offset in uses)
    for offset in offsets:
        field = _single(r for r in result['relocation_fields'] if r['offset'] == offset)
        if (field['kind'] != 'R_386_32' or field['state'] != 'different'
                or not kept.size <= offset <= fn.size-4):
            return None
    return dict(section=index, offset=start, size=size, contributor=_key(fn), symbol=_key(kept),
                owner=_key(owner), candidate_size=fn.size, linked_size=kept.size, relocations=offsets)


def foreign_literals(judge, report):
    """Diagnose complete, unplaced entries whose only uses exceed the kept copy."""
    try:
        if (judge.other or report['program_sha256'] != sha256(judge.p.data).hexdigest()
                or report['object_sha256'] != sha256(judge.o.data).hexdigest()
                or report['unit'] != dict(table=judge.record.table, index=judge.record.index, name=judge.record.name)
                or report['contributions'] != judge.section_contributions
                or report['checks'] != judge.rows or report['header_copies'] != judge.headers):
            return []
        return [entry for span in report['contributions'] if span['state'] == 'unverified'
                and span['section'] is None and span['start'] is None and span['basis'] is None
                and (entry := _explain(judge, report, span))]
    except (AttributeError, KeyError, IndexError, TypeError, ValueError):
        return []
