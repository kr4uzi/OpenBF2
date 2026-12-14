"""Object-backed joint evidence for a larger, unselected IA-32 linkonce body.

Only the live definition and its own referenced string have output addresses.
The discarded input supplies neither a span nor an exact comparison.
"""
from dataclasses import dataclass
from hashlib import sha256

from .function import MAX_FIELDS


STRINGS = '.rodata.str1.1'


def _require(condition):
    if not condition:
        raise ValueError('insufficient discard evidence')


def _one(values):
    value, = values
    return value


@dataclass
class Witness:
    """Keep only input-sized results of a fresh unit comparison."""
    obj: object
    pairs: dict
    states: dict
    foreign: set
    owners: dict

    @classmethod
    def capture(cls, judge):
        ids = {(s.table, s.index) for s in judge.pairs.values() if s.binding == 2 and s.kind == 2}
        owners = {(r['symbol_table'], r['symbol_index']): judge.owner(r) for r in judge.layout
                  if (r['symbol_table'], r['symbol_index']) in ids and not r['unit_candidates']
                  and r['unit_basis'] in ('anchored', 'bounded')} if ids else {}
        return cls(judge.o, judge.pairs, judge.function_states, judge.foreign, owners)


def _section(obj, name, flags, entry):
    index = _one(i for i, s in enumerate(obj.sections) if s.name == name)
    s = obj.section(index)
    _require(obj.kind == 1 and len(obj.tables) == 1 and s.kind == 1 and s.flags == flags and s.entry == entry
             and s.alignment and not s.link and not s.info and not s.address
             and not any(g.kind == 17 for g in obj.sections))
    return index


def _anchor(sym):
    return sym.kind == 3 and not (sym.value or sym.size or sym.binding or sym.visibility or sym.name)


def _helper(obj, name):
    section = _section(obj, '.gnu.linkonce.t.'+name, 6, 0)
    fn = _one(s for s in obj.symbols if s.name == name)
    _require(fn.section == section and fn.kind == 2 and fn.binding == 2 and not fn.visibility
             and not fn.value and fn.size == obj.section(section).size and fn.size
             and all(s is fn or _anchor(s) for s in obj.symbols if s.section == section))
    return fn


def _references(obj, section):
    for source, fields in obj.relocations.items():
        for rel in fields:
            if rel.symbol.section == section:
                yield source, rel, int.from_bytes(obj.bytes(source, rel.offset, 4), 'little')


def _string(obj, start, size):
    i = _section(obj, STRINGS, 0x32, 1)
    sec = obj.section(i)
    _require(sec.alignment == 1 and not obj.relocations.get(i) and size >= 2
             and 0 <= start < start+size <= sec.size
             and (not start or obj.bytes(i, start-1, 1) == b'\0'))
    symbol = _one(s for s in obj.symbols if s.section == i)
    data = obj.bytes(i, start, size)
    _require(_anchor(symbol) and data.find(b'\0') == size-1)
    refs = []
    for source, rel, pos in _references(obj, i):
        _require(rel.kind == 1 and rel.symbol is symbol and pos < sec.size and not start < pos < start+size)
        if pos == start:
            refs.append((source, rel.offset))
    _require(0 < len(refs) <= MAX_FIELDS)
    return i, data, refs


def _live_field(program, w, section, offset, target, *, call=False):
    """Require an exact ordinary function and read the linked operand again."""
    obj = w.obj
    fn = _one(s for s in obj.symtab if s.section == section and s.kind == 2
              and s.value <= offset <= s.value+s.size-4)
    p = w.pairs[fn.index]
    delta = offset-fn.value
    _require(section == _section(obj, '.text', 6, 0) and fn.binding == p.binding and fn.binding in (0, 1)
             and fn.size == p.size and w.states[fn.index] == 'exact')
    place = p.value+delta
    field = place-program.section(p.section).address
    _require(program.at(place, 4)[0] == p.section and not program.relocated(place, 4))
    value = int.from_bytes(program.bytes(p.section, field, 4), 'little')
    if call:
        _require(delta and program.bytes(p.section, field-1, 1) == b'\xe8'
                 and obj.bytes(section, offset-1, 1) == b'\xe8')
        value = (place+4+value) & 0xffffffff
    _require(value == target)
    return dict(symbol=[p.table, p.index], offset=delta)


def _live_string(program, w, report, data):
    candidates = [c for c in report['contributions'] if c['input_name'] == STRINGS
                  and c['size'] == len(data) and c['sharing'] == 'mergeable'
                  and c['basis'] == 'reference' and c['state'] == 'exact'
                  and w.obj.bytes(c['input_section'], c['offset'], len(data)) == data]
    span = _one(candidates)
    start, size, address = span['offset'], span['size'], span['start']
    i, _, uses = _string(w.obj, start, size)
    section, pos = program.at(address, size)
    out = program.section(section)
    _require(span['input_section'] == i and section == span['section'] and out.kind == 1
             and out.flags == 2 and not program.relocated(address, size)
             and program.bytes(section, pos, size) == data
             and not any(s.section == section and s.kind != 3 and s.value < address+size
                         and s.value+max(1, s.size) > address for s in program.symbols))
    return dict(input_section=i, offset=start, section=section, address=address,
                references=[_live_field(program, w, src, off, address) for src, off in uses])


def _weak_span(report, fn, p, state):
    span = _one(c for c in report['contributions'] if c['input_section'] == fn.section)
    _require(span['sharing'] == 'weak' and span['shared_symbols'] == [[p.table, p.index]]
             and span['state'] == state and span['size'] == fn.size and not span['offset']
             and span['basis'] == 'named object' and span['section'] == p.section and span['start'] == p.value)


def _prove(program, evidence, units, witnesses, others, key):
    report, w = units[key], witnesses[key]
    obj = w.obj
    missing = _one(c for c in report['contributions'] if c['section'] is None)
    _require(missing['input_name'] == STRINGS and not missing['offset']
             and missing['size'] == obj.section(missing['input_section']).size)
    i, data, uses = _string(obj, 0, missing['size'])
    _require(i == missing['input_section'])
    section = _one({src for src, _ in uses})
    name = _one(s.name for s in obj.symbols if s.section == section and s.kind == 2)
    fn = _helper(obj, name)
    p = w.pairs[fn.index]
    sid = p.table, p.index
    owner = w.owners[sid]
    kept = witnesses[owner]
    other = _helper(kept.obj, name)
    _require(owner < key and units[owner]['state'] == 'complete' and sid in evidence.weak
             and fn.index in w.foreign and w.states[fn.index] == 'different'
             and kept.owners[sid] == owner and kept.pairs[other.index] is p
             and other.index not in kept.foreign and kept.states[other.index] == 'exact'
             and p.name == name and p.binding == 2 and not p.visibility and p.size == other.size < fn.size
             and obj.section(section).alignment == kept.obj.section(other.section).alignment
             and program.section(p.section).flags == 6 and not program.relocated(p.value, p.size)
             and program.at(p.value, p.size)[0] == p.section)
    _require(not any(s is not p and (s.name == name or s.section == p.section and s.kind != 3
                     and s.value < p.value+p.size and s.value+max(1, s.size) > p.value) for s in program.symbols))
    _weak_span(report, fn, p, 'different')
    _weak_span(units[owner], other, p, 'exact')
    # No earlier or conflicting definition can supply the apparent keeper.
    for k, peer in witnesses.items():
        if k in (key, owner):
            continue
        if any(s.section and s.name == name for s in peer.obj.symbols) or any(
                s.name == obj.section(section).name for s in peer.obj.sections):
            duplicate = _helper(peer.obj, name)
            _require(owner < k and peer.pairs[duplicate.index] is p and peer.states[duplicate.index] == 'exact')
    _require(not any(any(s.name == name and s.section for s in o.symbols)
                     or any(s.name == obj.section(section).name for s in o.sections) for o in others))
    references = []
    for src, rel, addend in _references(obj, section):
        _require(rel.symbol is fn and rel.kind == 2 and addend == 0xfffffffc)
        references.append(_live_field(program, w, src, rel.offset, p.value, call=True))
    _require(0 < len(references) <= MAX_FIELDS)
    offsets = [off for _, off in uses]
    _require(all(p.size <= off <= fn.size-4 for off in offsets))
    # The only local data dependency may be the unlocated atom. All other
    # fields must name external symbols or independently matched weak code.
    for rel in obj.relocations.get(section, ()):
        s = rel.symbol
        if s.section == i:
            continue
        _require(rel.kind in (1, 2) and s.name and s.binding in (1, 2) and
                 (not s.section or s.kind == 2 and s.binding == 2 and w.states[s.index] == 'exact'))
    live = _live_string(program, kept, units[owner], data)
    bad = [r for r in report['checks'] if r['state'] not in ('exact', 'boundary')]
    coverage = _one(r for r in bad if r['check'] != 'extent')
    _require(coverage['check'] == 'coverage' and coverage['name'] == STRINGS+'+0x0'
             and coverage['size'] == len(data) and all(r['state'] == 'unverified' for r in bad)
             and all(c['state'] == 'exact' or c['input_section'] in (section, i)
                     for c in report['contributions']))
    extents = []
    if len(bad) > 1:
        distant = evidence.distant_extents(key, obj, w.pairs, report['contributions'], discarded=section)
        _require(len(distant) == len(evidence.unplaced) == len(bad)-1)
        for symbol in evidence.unplaced:
            proof = distant[symbol['table'], symbol['index']]
            extents.append(dict(symbol=symbol, exclusion=proof))
    return dict(unit=list(key), object_sha256=report['object_sha256'], owner=list(owner),
                owner_sha256=units[owner]['object_sha256'], symbol=evidence.weak[sid],
                input_section=section, size=fn.size, kept_size=p.size, references=references,
                literal=dict(input_section=i, offset=0, size=len(data), sha256=sha256(data).hexdigest(),
                             relocations=offsets, provider=live), extents=extents)


def resolve(program, evidence, units, witnesses, others):
    """Return only complete joint proofs. No chain of conditional providers."""
    if program.kind != 2 or len(witnesses) < 2 or witnesses.keys() != units.keys():
        return {}
    proofs = {}
    for key, report in units.items():
        if report['state'] == 'complete' or not any(c['section'] is None for c in report['contributions']):
            continue
        try:
            proofs[key] = _prove(program, evidence, units, witnesses, others, key)
        except (ValueError, KeyError, IndexError):
            continue
    return proofs
