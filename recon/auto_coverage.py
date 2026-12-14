"""Inspect mergeable strings during automatic owner comparisons.

Foreign copy diagnostics supply no placement evidence. An object offset can
be translated only between two independently placed, verified strings.
"""
from collections import defaultdict
from hashlib import sha256
import json
import re

from match import Unusable
from .config import ReconError


def storage(judge, report, items, results, runtime=None):
    """Only report pending BSS operands reproduced by the independent consumer check."""
    from . import auto_data
    pending = [(items[sid], dict(row, object_sha256=report['object_sha256']))
               for sid, row in results.items() if row['state'] == 'unverified' and row['percentage'] == 100]
    if not pending:
        return {}
    try:
        consumers, variables = auto_data.inspect_unit(judge.p, judge.o, _key(judge.record), pending, runtime=runtime)
    except (ReconError, Unusable, ValueError, KeyError):
        return {}
    return dict(callers=consumers, globals=variables) if variables else {}


def providers(config):
    """Combine weak provider requests with independent storage leads."""
    from . import auto_globals
    waiting = defaultdict(set)
    for hints in (literal_providers(config), auto_globals.providers(config)):
        for key, sources in hints.items():
            waiting[key].update(sources)
    return {key: sorted(names) for key, names in sorted(waiting.items())}


def literal_providers(config):
    """Bounded scheduling hints only, never proof that a provider is usable."""
    folder = config.root/'state/owners/blocked'
    if folder.resolve() != folder or not folder.is_dir():
        return {}
    waiting = defaultdict(set)
    budget = 8 * 1024 * 1024
    for path in sorted(folder.glob('*.json'))[:512]:
        if not re.fullmatch(r'[a-f0-9]{64}', path.stem) or path.is_symlink() or not path.is_file():
            continue
        try:
            size = path.stat().st_size
            if size > min(budget, 256*1024):
                continue
            budget -= size
            with path.open('rb') as stream:
                data = stream.read(size+1)
            if len(data) != size:
                continue
            detail = json.loads(data)
            name = detail['source']
            if (detail['status'] != 'blocked' or not isinstance(name, str)
                    or not re.fullmatch(r'src/(?:[\w-]+/)*[\w-]+\.cpp', name, re.ASCII)
                    or (config.root/name).exists()):
                continue
            for trial in detail['trials']:
                if (trial.get('state') != 'incomplete' or trial.get('regressions') != []
                        or not trial.get('exact') or trial['exact'] != detail['total']
                        or len(trial.get('foreign_literals', ())) != 1):
                    continue
                provider = trial['foreign_literals'][0]['owner']
                if re.fullmatch(r'[1-9]\d{0,8}:[1-9]\d{0,8}', provider, re.ASCII):
                    waiting[provider].add(name)
        except (OSError, ValueError, AttributeError, KeyError, TypeError, RecursionError):
            continue
    return {key: sorted(names) for key, names in sorted(waiting.items())}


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


def _placed_string(judge, span):
    """Identify a complete string and every use by linked function and relative offset."""
    obj = judge.o
    index, offset, size = span['input_section'], span['offset'], span['size']
    name = span['input_name']
    if (name != '.rodata.str1.1' or obj.section(index).name != name
            or span['basis'] != 'reference' or span['sharing'] != 'mergeable'
            or span['state'] != 'exact' or span['shared_symbols']):
        return
    label = name+f'+0x{offset:x}'
    rows = [r for r in judge.rows if r['check'] == 'rodata' and r['name'] == label]
    if len(rows) != 1 or rows[0]['state'] != 'exact' or rows[0]['size'] != size:
        return
    uses = _references(obj, index, offset, offset+size)
    if not uses:
        return
    data = obj.bytes(index, offset, size)
    address, section = span['start'], span['section']
    if judge.p.bytes(section, address-judge.p.section(section).address, size) != data:
        return
    references = []
    for source, place in uses:
        fn = _single(s for s in obj.symbols if s.section == source and s.kind == 2
                     and s.value <= place <= s.value+s.size-4)
        original = judge.pairs[fn.index]
        delta = place-fn.value
        if (fn.index in judge.foreign or original.kind != 2 or delta+4 > original.size
                or fn.binding != original.binding):
            return
        pos = original.value-judge.p.section(original.section).address+delta
        if int.from_bytes(judge.p.bytes(original.section, pos, 4), 'little') != address:
            return
        references.append((_key(original), delta))
    return (section, address, size, span['alignment'], data, tuple(sorted(references)))


def relocated_literals(before, after):
    """Prove object-local offset changes independently of equal bytes elsewhere.

    Both judges must already have verified the same linked span and references.
    Never infer a location for a foreign copy or a partially checked string.
    """
    if before.p is not after.p or before.record != after.record:
        return []
    try:
        def indexed(judge):
            result = {}
            for span in judge.section_contributions:
                key = _placed_string(judge, span)
                if key:
                    if key in result or span['offset'] in result.values():
                        raise ValueError('ambiguous literal')
                    result[key] = span['offset']
            return result
        old, new = indexed(before), indexed(after)
        moves = []
        for key, offset in old.items():
            if key not in new or offset == new[key]:
                continue
            section, address, size, alignment, data, references = key
            moves.append(dict(section=section, address=address, size=size, alignment=alignment,
                              before=offset, after=new[key], sha256=sha256(data).hexdigest(),
                              references=[dict(symbol=s, offset=d) for s, d in references]))
        return sorted(moves, key=lambda m: m['before'])
    except (AttributeError, IndexError, KeyError, TypeError, ValueError):
        return []
