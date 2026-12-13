"""Joint unit evidence, independent of the symbol stage's layout hypotheses."""
from collections import defaultdict
import hashlib
import json
import re

from .elf import Unusable
from .contributions import check_contributions


def public(value):
    """Binary names are untrusted text; reports contain no embedded host paths."""
    if isinstance(value, str):
        value = re.sub(r'(?:[A-Za-z]:[\\/]|/)[^\s|;]*', '<path>', value)
        return ''.join(ch if ord(ch) >= 32 and ord(ch) != 127 else f'\\x{ord(ch):02x}' for ch in value)
    if isinstance(value, list):
        return [public(v) for v in value]
    if isinstance(value, dict):
        return {k: public(v) for k, v in value.items()}
    return value

def identity(symbol):
    return (symbol.table, symbol.index)


def entry(symbol):
    return dict(table=symbol.table, index=symbol.index, name=public(symbol.name),
                address=symbol.value)


class Ownership:
    def __init__(self, program):
        if program.kind not in (2, 3) or len({s.table for s in program.symtab}) != 1:
            raise Unusable('ownership requires a linked program with one static symbol table')
        self.digest = hashlib.sha256(program.data).hexdigest()
        self.units = [s.scope for s in program.symtab if s.kind == 4]
        order = {key: n for n, key in enumerate(self.units)}
        self.certain, self.gaps, self.unplaced = {}, [], []
        self.weak = {identity(s): entry(s) for s in program.symtab
                     if s.name and s.binding == 2 and s.kind in (1, 2, 6)
                     and 0 < s.section < len(program.sections)
                     and program.section(s.section).flags & 2}
        sections = defaultdict(list)
        for s in program.symtab:
            if (s.name and s.kind in (1, 2) and 0 < s.section < len(program.sections)
                    and program.section(s.section).flags & 2):
                sections[s.section, s.kind].append(s)
        for (section, kind), symbols in sorted(sections.items()):
            locals_ = defaultdict(list)
            for s in symbols:
                if s.binding == 0 and s.scope in order:
                    locals_[s.scope].append(s)
                    self.certain[identity(s)] = s.scope
            spans = sorted((min(s.value for s in values), max(s.value+s.size for s in values), key)
                           for key, values in locals_.items())
            globals_ = sorted((s for s in symbols if s.binding == 1),
                              key=lambda s: (s.value, s.name, s.index))
            remaining = []
            in_gaps = set()
            for s in globals_:
                owners = [key for lo, hi, key in spans if lo <= s.value and s.value+s.size <= hi]
                if len(owners) == 1:
                    self.certain[identity(s)] = owners[0]
                elif not owners:
                    remaining.append(s)
            for n in range(len(spans)+1):
                left = spans[n-1] if n else None
                right = spans[n] if n < len(spans) else None
                if left and right and (left[1] > right[0] or order[left[2]] >= order[right[2]]):
                    continue
                entries = [s for s in remaining if (not left or s.value >= left[1]) and
                           (not right or s.value+s.size <= right[0])]
                if not entries:
                    continue
                lo = order[left[2]] if left else 0
                hi = order[right[2]] if right else len(self.units)-1
                gap = dict(id=dict(section=section, kind=kind, first=entry(entries[0]), last=entry(entries[-1])),
                           entries=[entry(s) for s in entries], units=[list(k) for k in self.units[lo:hi+1]],
                           before=list(left[2]) if left else None, after=list(right[2]) if right else None)
                self.gaps.append(gap)
                in_gaps.update(identity(s) for s in entries)
            self.unplaced.extend(entry(s) for s in globals_ if identity(s) not in self.certain and identity(s) not in in_gaps)

    @staticmethod
    def side(gap, key):
        if list(key) == gap['before']:
            return 'after'
        if list(key) == gap['after']:
            return 'before'
        return 'inside'

    @staticmethod
    def valid(side, positions, size):
        if not positions:
            return True
        return (positions == list(range(positions[0], positions[-1]+1)) and
                (side != 'after' or positions[0] == 0) and
                (side != 'before' or positions[-1] == size-1))

    def claim(self, key, definitions):
        """Record the object's claims, including invalid runs for diagnostics."""
        claims = []
        for gap in self.gaps:
            if list(key) not in gap['units']:
                continue
            side = self.side(gap, key)
            entries = gap['entries']
            positions = [n for n, e in enumerate(entries) if (e['table'], e['index']) in definitions]
            valid = self.valid(side, positions, len(entries))
            claimed = [entries[n] for n in positions]
            positions_set = set(positions)
            claims.append(dict(gap=gap['id'], side=side, claimed=claimed,
                               left=[e for n, e in enumerate(entries) if n not in positions_set], valid=valid))
        return claims


def check_boundaries(program, reports, *, all_units=False, objects=None, others=()):
    """Validate report provenance and reconcile each touched gap's partition."""
    evidence = Ownership(program)
    if evidence.unplaced:
        raise Unusable('program globals have no certain extent or usable adjoining gap: '+
                       ', '.join(e['name'] for e in evidence.unplaced[:10]))
    units, claims, weak = {}, defaultdict(list), defaultdict(list)
    def gap_key(value):
        return json.dumps(value, sort_keys=True)
    gaps = {gap_key(g['id']): g for g in evidence.gaps}
    if not reports:
        raise Unusable('boundaries requires unit reports')
    for report in reports:
        if not isinstance(report, dict) or report.get('program_sha256') != evidence.digest:
            raise Unusable('boundary report belongs to another program or has no identity')
        unit = report.get('unit', {})
        if not isinstance(unit, dict) or not isinstance(report.get('claims'), list):
            raise Unusable('boundary report requires a unit and claims')
        key = (unit.get('table'), unit.get('index'))
        if any(type(v) is not int for v in key):
            raise Unusable('boundary unit identity requires integers')
        if key not in evidence.units or key in units:
            raise Unusable('boundary report has an unknown or repeated unit')
        units[key] = report
        digest = report.get('object_sha256')
        if not isinstance(digest, str) or not re.fullmatch('[0-9a-f]{64}', digest):
            raise Unusable('boundary report has no valid object digest')
        if objects is not None:
            obj = objects.get(key[1])
            if obj is None or hashlib.sha256(obj.data).hexdigest() != digest:
                raise Unusable('boundary report object digest does not match supplied object')
        definitions = report.get('weak_symbols')
        if not isinstance(definitions, list):
            raise Unusable('boundary report requires kept weak comparisons')
        seen_weak = set()
        for definition in definitions:
            if not isinstance(definition, dict) or not isinstance(definition.get('symbol'), dict):
                raise Unusable('invalid kept weak comparison')
            symbol = definition['symbol']
            sid = (symbol.get('table'), symbol.get('index'))
            if (any(type(v) is not int for v in sid) or sid not in evidence.weak
                    or sid in seen_weak or symbol != evidence.weak[sid]
                    or definition.get('state') not in ('exact', 'different', 'unverified')):
                raise Unusable('kept weak comparison does not describe the program symbol')
            seen_weak.add(sid)
            weak[sid].append(dict(unit=list(key), state=definition['state']))
        expected = {gap_key(g['id']) for g in evidence.gaps if list(key) in g['units']}
        seen = set()
        for claim in report.get('claims', []):
            if not isinstance(claim, dict):
                raise Unusable('invalid boundary claim')
            gid = gap_key(claim.get('gap'))
            if gid not in expected or gid in seen:
                raise Unusable('unknown or repeated gap in boundary report')
            seen.add(gid)
            gap = gaps[gid]
            claimed, left = claim.get('claimed'), claim.get('left')
            if not isinstance(claimed, list) or not isinstance(left, list):
                raise Unusable('boundary entries require lists')
            entries = gap['entries']
            by_index = {e['index']: (n, e) for n, e in enumerate(entries)}
            seen_entries, positions = set(), []
            for n, e in enumerate(claimed+left):
                if not isinstance(e, dict) or type(e.get('index')) is not int:
                    raise Unusable('boundary entry requires a symbol identity')
                index = e['index']
                if index in seen_entries or index not in by_index or e != by_index[index][1]:
                    raise Unusable('boundary claim does not describe the program gap')
                seen_entries.add(index)
                if n < len(claimed):
                    positions.append(by_index[index][0])
            if (len(seen_entries) != len(entries) or
                    claim.get('side') != evidence.side(gap, key)):
                raise Unusable('boundary claim does not describe the program gap')
            if positions != sorted(positions):
                raise Unusable('boundary claim entries are out of program order')
            valid = evidence.valid(claim['side'], positions, len(entries))
            if claim.get('valid') is not valid:
                raise Unusable('boundary claim validity disagrees with its entries')
            claims[gid].append((key, claim))
        if seen != expected:
            raise Unusable('boundary report omits an adjoining gap')
    other_reports = []
    other_definitions = defaultdict(list)
    for n, obj in enumerate(others):
        from .unit import compare_other
        result, code = compare_other(program, obj)
        key = ('other', n)
        other_reports.append((key, result))
        if not code:
            for symbol in result['symbols']:
                other_definitions[(symbol['table'], symbol['index'])].append(key)
            for definition in result['weak_symbols']:
                sid = (definition['symbol']['table'], definition['symbol']['index'])
                weak[sid].append(dict(other=n, state=definition['state']))
    rows = []
    for gid, gap in gaps.items():
        if gid not in claims and not all_units and not other_reports:
            continue
        missing_units = [key for key in gap['units'] if tuple(key) not in units]
        group = claims[gid]
        missing, overlap = [], []
        assignments = defaultdict(list)
        for key, claim in group:
            for e in claim['claimed']:
                assignments[e['index']].append(key)
        for e in gap['entries']:
            assignments[e['index']].extend(other_definitions[(e['table'], e['index'])])
            count = len(assignments[e['index']])
            if not count:
                missing.append(e['name'])
            if count > 1:
                overlap.append(e['name'])
        # Ordered runs must follow file-record order, even for anchorless units.
        owners = [next(iter(assignments[e['index']]), None) for e in gap['entries']]
        sequence = [evidence.units.index(key) for key in owners if key in evidence.units]
        invalid = any(not c['valid'] for _, c in group) or sequence != sorted(sequence)
        open_end = any(tuple(k) not in units for k in (gap['units'][0], gap['units'][-1]))
        occupied = [n for n, owner in enumerate(owners) if owner is not None]
        lo = 0 if tuple(gap['units'][0]) in units else min(occupied, default=len(owners))
        hi = len(owners)-1 if tuple(gap['units'][-1]) in units else max(occupied, default=-1)
        interior_missing = any(owners[n] is None for n in range(lo, hi+1))
        state = ('overlapping' if overlap else 'open' if invalid else
                 'open' if interior_missing else
                 'open end' if open_end and not all_units else 'open' if missing else 'closed')
        if all_units and missing_units and missing:
            state = 'open'
        rows.append(dict(gap=gap['id'], state=state, unclaimed=missing, overlapping=overlap,
                         absent_units=missing_units, invalid_claim=invalid))
    if objects is not None and set(objects) != {key[1] for key in units}:
        raise Unusable('supplied objects must identify exactly the reported units')
    weak_rows = []
    for sid, symbol in evidence.weak.items():
        definitions = weak[sid]
        states = [d['state'] for d in definitions]
        state = ('closed' if 'exact' in states else
                 'different' if states and all(s == 'different' for s in states) else
                 'open' if states or all_units else 'open end')
        weak_rows.append(dict(symbol=symbol, state=state, definitions=definitions))
    contribution_rows = check_contributions(program, list(units.items())+other_reports, all_units=all_units)
    for n, (_, report) in enumerate(other_reports):
        if report['state'] != 'complete':
            contribution_rows.append(dict(other=n, state='open', reason='other object differs or is unverified'))
    combined = rows+weak_rows+contribution_rows
    code = int(any(r['state'] in ('open', 'overlapping', 'different') for r in combined))
    return dict(state='open' if code else 'closed', gaps=rows, weak_symbols=weak_rows,
                contributions=contribution_rows,
                other_objects=[dict(object_sha256=r['object_sha256'], state=r['state'],
                                    contributions=r['contributions']) for _, r in other_reports],
                open_ends=sum(r['state'] == 'open end' for r in combined),
                objects_checked=objects is not None), code
