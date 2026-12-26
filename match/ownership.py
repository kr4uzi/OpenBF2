"""Joint unit evidence, independent of the symbol stage's layout hypotheses."""
from bisect import bisect_left, bisect_right
from collections import defaultdict
import hashlib
import json
import re

from .elf import Unusable
from .linker import (linker_sections, linker_symbols, LINKER_NAMES, appended_symbols,
                     appended_context, symbol_basis)
from .contributions import check_contributions
from . import discard
from .layout import derive, derive_objects
from .runtime import select_runtime


def public(value):
    """Binary names are untrusted text; reports contain no embedded host paths."""
    if isinstance(value, str):
        # Every path which the pattern takes holds a slash or a backslash.
        if '/' in value or '\\' in value:
            value = re.sub(r'(?:[A-Za-z]:[\\/]|/)[^\s|;]*', '<path>', value)
        if value.isprintable():
            return value
        return ''.join(ch if ch.isprintable() else f'\\x{ord(ch):02x}' if ord(ch) <= 255 else
                       f'\\u{ord(ch):04x}' if ord(ch) <= 65535 else f'\\U{ord(ch):08x}' for ch in value)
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


class _Holders:
    """Sorted spans (lo, hi, key), asked how many of them hold a range."""

    def __init__(self, spans):
        self.starts = [lo for lo, _, _ in spans]
        # For the first n spans: the largest hi, the second largest (equal to it on a tie) and the key of
        # the span with the largest.
        self.best = [(None, None, None)]
        top = second = owner = None
        for _, hi, key in spans:
            if top is None or hi > top:
                top, second, owner = hi, top, key
            elif second is None or hi > second:
                second = hi
            self.best.append((top, second, owner))

    def owners(self, start, end):
        """The keys of the spans with lo <= start and end <= hi: [] or [key], or None for more than one.
        A span holds the range when its hi reaches end, so one span does exactly when the largest hi
        among those starting at or before start reaches end and the second largest does not."""
        top, second, owner = self.best[bisect_right(self.starts, start)]
        if top is None or end > top:
            return []
        return None if second is not None and end <= second else [owner]


class Ownership:
    def __init__(self, program, *, linker_made=None):
        excluded = linker_sections(program) if linker_made is None else linker_made
        if program.kind not in (2, 3) or len({s.table for s in program.symtab}) != 1:
            raise Unusable('ownership requires a linked program with one static symbol table')
        self.digest = hashlib.sha256(program.data).hexdigest()
        self.units = [s.scope for s in program.symtab if s.kind == 4]
        order = {key: n for n, key in enumerate(self.units)}
        self.certain, self.gaps, self.unplaced = {}, [], []
        self._tail = None
        self.weak = {identity(s): entry(s) for s in program.symtab
                     if s.name and s.binding == 2 and s.kind in (1, 2, 6)
                     and 0 < s.section < len(program.sections)
                     and program.section(s.section).flags & 2 and s.section not in excluded}
        sections = defaultdict(list)
        for s in program.symtab:
            if (s.name and s.kind in (1, 2) and 0 < s.section < len(program.sections)
                    and program.section(s.section).flags & 2 and s.section not in excluded):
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
            holders = _Holders(spans)
            for s in globals_:
                owners = holders.owners(s.value, s.value+s.size)
                if owners:
                    self.certain[identity(s)] = owners[0]
                elif owners == []:
                    remaining.append(s)
            # remaining is in value order; an entry starts at or after the left end and at or before the
            # right start.
            values = [s.value for s in remaining]
            for n in range(len(spans)+1):
                left = spans[n-1] if n else None
                right = spans[n] if n < len(spans) else None
                if left and right and (left[1] > right[0] or order[left[2]] >= order[right[2]]):
                    continue
                low = bisect_left(values, left[1]) if left else 0
                high = bisect_right(values, right[0]) if right else len(values)
                entries = [s for s in remaining[low:high] if (not left or s.value >= left[1]) and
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
            unplaced = [s for s in globals_ if identity(s) not in self.certain and identity(s) not in in_gaps]
            self.unplaced.extend(entry(s) for s in unplaced)
            if (unplaced and kind == 2 and program.kind == 2 and len(spans) >= 3
                    and program.section(section).name == '.text'
                    and sum(s.name == '.text' for s in program.sections) == 1):
                self._tail = self._reversed_tail(program, section, order, spans, unplaced)

    @staticmethod
    def _reversed_tail(program, section, order, spans, unplaced):
        """Only the last two private runs reverse file order. Never assign their gap."""
        text = program.section(section)
        if (text.kind != 1 or text.flags != 6 or
                any(i != section and s.flags & 2 and s.size and s.address < text.address+text.size
                    and text.address < s.address+s.size for i, s in enumerate(program.sections))):
            return None
        left, right = spans[-2:]
        if (order[left[2]] <= order[right[2]]
                or any(a[1] > b[0] or a[0] == b[0] for a, b in zip(spans, spans[1:]))
                or any(order[a[2]] >= order[b[2]] for a, b in zip(spans[:-2], spans[1:-1]))):
            return None
        anchors = defaultdict(set)
        separator = None
        for s in program.symtab:
            if s.section != section or s.binding != 0 or s.kind != 2:
                continue
            if (not s.name or s.scope not in order or s.value < text.address or
                    s.value+s.size > text.address+text.size):
                return None
            anchors[s.scope].add(identity(s))
            if s.scope == left[2] and s.size:
                separator = identity(s)
        if not separator:
            return None
        # A zero-sized function still occupies a named position.
        distant = {identity(s): s.name for s in unplaced
                   if left[1] <= s.value and s.value+max(s.size, 1) <= right[0]}
        return section, left, right, separator, anchors, distant

    def distant_extents(self, key, obj, pairs, contributions, *, discarded=None):
        """Exclude the final gap only for a positively located, earlier source unit."""
        if not self._tail or obj.kind != 1:
            return {}
        section, left, right, separator, anchors, distant = self._tail
        if key not in anchors or not right[2] < key < left[2]:
            return {}
        ordinary = [i for i, s in enumerate(obj.sections) if s.name == '.text']
        if len(ordinary) != 1:
            return {}
        main, = ordinary
        placed = defaultdict(list)
        for c in contributions:
            placed[c['input_section']].append(c)
        functions = defaultdict(list)
        definitions = {s.name for s in obj.symtab if s.section}
        for s in obj.symtab:
            if s.section and s.kind == 2:
                functions[s.section].append(s)
        for i, sec in enumerate(obj.sections):
            # Only a joint proof can identify a whole unselected section.
            # Its names still participate in the definition check below.
            if i == discarded and i != main:
                continue
            if i != main and not (sec.size and sec.flags & 4):
                continue
            if sec.flags != 6 or sec.kind != 1 or not functions[i] or len(placed[i]) != 1:
                return {}
            span, = placed[i]
            if (span['section'] != section or span['state'] != 'exact' or span['offset']
                    or span['basis'] != 'named object' or span['size'] != sec.size
                    or span['start']+sec.size > left[0]):
                return {}
            # Only independently located weak copies can accompany the ordinary run.
            if i != main and (span['sharing'] != 'weak' or len(functions[i]) != 1
                              or sec.name != '.gnu.linkonce.t.'+functions[i][0].name):
                return {}
            for s in functions[i]:
                original = pairs.get(s.index)
                if (not original or not s.size or original.binding != s.binding
                        or original.size != s.size or original.section != section
                        or s.value+s.size > sec.size or original.value != span['start']+s.value):
                    return {}
        local = {identity(pairs[s.index]) for s in functions[main] if s.binding == 0}
        if local != anchors[key]:
            return {}
        return {sid: dict(section=section, start=placed[main][0]['start'], size=obj.section(main).size,
                          separator=list(left[2]), private_function=list(separator), end_anchor=list(right[2]))
                for sid, name in distant.items() if name not in definitions}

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


def complete_with_neighbours(report, owner, rows):
    """Only the specific pending location check can be settled jointly."""
    if report['state'] == 'complete':
        return True
    confirmed = {c['input_section'] for c in rows
                 if c['state'] == 'confirmed by neighbours' and c['unit'] == list(owner)}
    failed = [r for r in report['checks'] if r['state'] not in ('exact', 'boundary')]
    return bool(failed) and all(r.get('confirmation') == 'neighbours required' and
                               r.get('input_section') in confirmed for r in failed)


def check_boundaries(program, reports, *, all_units=False, objects=None, others=(), other_records=None):
    """Validate report provenance and reconcile each touched gap's partition."""
    # External reports always require a separate comparison with supplied inputs.
    return _check_boundaries(program, reports, all_units=all_units, objects=objects, others=others,
                             other_records=other_records, measurement=None)


def _check_boundaries(program, reports, *, all_units, objects, others, other_records, measurement):
    others = tuple(others)
    if other_records is None:
        other_records = [None]*len(others)
    if len(other_records) != len(others) or any(v is not None and type(v) is not int for v in other_records):
        raise Unusable('other record selections must correspond to other inputs')
    inputs = [*(objects or {}).values(), *others]
    context = appended_context(program, objects or {}, others, other_records, _measurement=measurement)
    runtime = select_runtime(objects or {}, others, other_records)
    if measurement is None:
        basis = symbol_basis(program, context)
        evidence = Ownership(basis, linker_made=linker_sections(program, inputs))
    else:
        if measurement.program is not program:
            raise Unusable('measurement belongs to another program')
        scoped = measurement.layout(context)
        evidence = measurement.ownership(scoped, measurement.linker_sections(inputs))
    report_rows = []
    units, claims, weak = {}, defaultdict(list), defaultdict(list)
    witnesses = {}
    def gap_key(value):
        return json.dumps(value, sort_keys=True)
    gaps = {gap_key(g['id']): g for g in evidence.gaps}
    if not reports and objects is None and not others:
        raise Unusable('boundaries requires unit reports or explicit objects')
    if objects is not None:
        indices = set()
        for report in reports:
            if not isinstance(report, dict) or not isinstance(report.get('unit'), dict):
                raise Unusable('boundary report requires a unit')
            index = report['unit'].get('index')
            if type(index) is not int:
                raise Unusable('boundary unit identity requires integers')
            indices.add(index)
        if any(type(k) is not int for k in objects) or set(objects) != indices:
            raise Unusable('supplied objects must identify exactly the reported units')
    for report in reports:
        if not isinstance(report, dict) or report.get('program_sha256') != evidence.digest:
            raise Unusable('boundary report belongs to another program or has no identity')
        if 'runtime' in report and objects is None:
            raise Unusable('runtime-dependent reports require the original input objects')
        unit = report.get('unit', {})
        if not isinstance(unit, dict):
            raise Unusable('boundary report requires a unit')
        key = (unit.get('table'), unit.get('index'))
        if any(type(v) is not int for v in key):
            raise Unusable('boundary unit identity requires integers')
        if key not in evidence.units or key in units:
            raise Unusable('boundary report has an unknown or repeated unit')
        digest = report.get('object_sha256')
        if not isinstance(digest, str) or not re.fullmatch('[0-9a-f]{64}', digest):
            raise Unusable('boundary report has no valid object digest')
        if objects is not None:
            obj = objects.get(key[1])
            if obj is None or hashlib.sha256(obj.data).hexdigest() != digest:
                raise Unusable('boundary report object digest does not match supplied object')
            from .unit import compare_unit, run_unit
            if measurement is None:
                judge, derived, _ = run_unit(program, obj, key[1], appended=context, runtime=runtime)
            else:
                derived, witness = measurement.source(obj, key[1], context, runtime)
            if report == derived:
                witnesses[key] = discard.Witness.capture(judge) if measurement is None else witness
            else:
                ordinary, _ = compare_unit(program, obj, file_record=key[1],
                                           runtime=runtime if 'runtime' in report else None)
                if report != ordinary:
                    report_rows.append(dict(unit=list(key), state='open', reason='stale report'))
            report = derived
            if measurement is None:
                del judge
        units[key] = report
        if not isinstance(report.get('claims'), list):
            raise Unusable('boundary report requires claims')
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
        # Supplied inputs can disable more exemptions than a single unit does;
        # program-owned sections are always ordinary sections in both checks.
        expected = ({gap_key(c['gap']) for c in report['claims']} if objects is not None else
                    {gap_key(g['id']) for g in evidence.gaps if list(key) in g['units']})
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
        if measurement is None:
            result, _ = compare_other(program, obj, file_record=other_records[n], appended=context)
        else:
            result = measurement.other(obj, other_records[n], context)
        key = ('other', n)
        other_reports.append((key, result))
    appended_rows = []
    appended = {}
    # Only actual supplied objects can establish that the last scope extends
    # beyond its input contributions. Reports alone cannot grant this rule.
    supplied = [(objects[k[1]], r, dict(unit=list(k))) for k, r in units.items()] if objects is not None else []
    supplied += [(o, r, dict(other=n)) for n, (o, (_, r)) in enumerate(zip(others, other_reports))]
    records = [s for s in program.symtab if s.kind == 4]
    last = records[-1].scope if records else None
    if objects is None:
        for report in units.values():
            for row in report.get('checks', []):
                if row.get('state') == 'boundary' and row.get('kind') == 'appended':
                    appended_rows.append(dict(symbol=row['symbol'], kind='appended', state='open',
                                              reason='appended symbols require supplied objects', definitions=[]))
    for obj, report, _ in supplied:
        unit = report.get('unit')
        if unit and (unit['table'], unit['index']) == last:
            appended.update((identity(s), s) for s in appended_symbols(program, obj, report['contributions']))
    linker_appended = set()
    for sid, symbol in appended.items():
        definitions = [(obj, report, owner, s) for obj, report, owner in supplied for s in obj.symtab
                       if s.name == symbol.name and s.section and s.kind != 4]
        comparisons = []
        for obj, report, owner, s in definitions:
            if s.binding in (1, 2) and s.visibility in (1, 2):
                for d in report['localized_symbols']:
                    if d['symbol'] == entry(symbol):
                        holding = [c for c in report['contributions']
                                   if c['input_section'] == s.section and
                                   c['offset'] <= s.value <= c['offset']+c['size'] and
                                   s.value+s.size <= c['offset']+c['size']]
                        verified = bool(holding) and all(c['state'] == 'exact' for c in holding)
                        comparisons.append(dict(owner, state=d['state'] if verified else 'unverified',
                                                reason='' if verified else 'defining contribution is not verified'))
        state = 'closed' if any(c['state'] == 'exact' for c in comparisons) else 'open'
        if not definitions and symbol.size == 0 and symbol.name in LINKER_NAMES:
            state = 'linker-made'
            linker_appended.add(sid)
        reason = ('defining contribution is not verified' if any(c['state'] == 'unverified' for c in comparisons)
                  else 'no exact supplied definition') if state == 'open' else ''
        appended_rows.append(dict(symbol=entry(symbol), kind='appended', state=state, reason=reason,
                                  definitions=comparisons))
    supplied_objects = [obj for obj, _, _ in supplied]
    made = (linker_sections(program, supplied_objects, appended=linker_appended) if measurement is None
            else measurement.linker_sections(supplied_objects, appended=linker_appended))
    contribution_rows = check_contributions(program, list(units.items())+other_reports, all_units=all_units, linker_made=made)
    for key, result in other_reports:
        if (complete_with_neighbours(result, key, contribution_rows) and
                all(r['state'] == 'exact' for r in result['header_copies'])):
            for symbol in result['symbols']:
                other_definitions[(symbol['table'], symbol['index'])].append(key)
            for definition in result['weak_symbols']:
                sid = (definition['symbol']['table'], definition['symbol']['index'])
                weak[sid].append(dict(other=key[1], state=definition['state']))
        else:
            contribution_rows.append(dict(other=key[1], state='open', reason='other object differs or is unverified'))
    other_covered = set(other_definitions)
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
    coverage_rows = []
    if all_units:
        # An exclusion from a distant file is never proof of a definition.
        unplaced = {(s['table'], s['index']) for s in evidence.unplaced}
        coverage_rows.extend(dict(symbol=s, state='open', reason='program global has no established owner')
                             for s in evidence.unplaced)
        layout = (derive(basis)[0]+derive_objects(basis) if measurement is None
                  else scoped.functions+scoped.data)
        owners = {}
        for r in layout:
            index = r['emitted_index'] if r['binding'] == 'weak' else r['unit_index']
            if index != '':
                owners[(r['symbol_table'], r['symbol_index'])] = (r['symbol_table'], index)
        allocated = [s for s in program.symtab if (s.kind in (1, 2, 6) or s.scope is not None)
                     and 0 < s.section < len(program.sections) and program.section(s.section).flags & 2
                     and s.section not in made]
        required = defaultdict(set)
        defined = set(other_covered)
        for report in units.values():
            defined.update((e['table'], e['index']) for c in report['claims'] for e in c['claimed'])
            defined.update((d['symbol']['table'], d['symbol']['index'])
                           for d in report['weak_symbols'] if d['state'] == 'exact')
        for s in allocated:
            if identity(s) in appended or identity(s) in unplaced:
                continue
            owner = s.scope if s.scope in evidence.units else owners.get(identity(s))
            if owner is not None:
                required[owner].add(identity(s))
            elif identity(s) not in defined:
                coverage_rows.append(dict(symbol=entry(s), state='open', reason='allocated symbol has no tested definition'))
        for key, symbols in required.items():
            if key not in units and not symbols <= other_covered:
                record = program.file_record(key[1])
                coverage_rows.append(dict(table=key[0], index=key[1], name=public(record.name),
                                          state='open', reason='allocated file record has no report or other object'))
    proofs = {}
    if not any(r.get('invalid_claim') or r['state'] in ('overlapping', 'different')
               for r in rows+weak_rows+contribution_rows+appended_rows):
        proofs = discard.resolve(program, evidence, units, witnesses, others)
    # Settle only the identified input atom. Failed weak comparisons already
    # claim no output bytes. All ordinary gaps and coverage checks remain.
    if proofs:
        excluded = {(k, p['literal']['input_section'], p['literal']['offset'], p['literal']['size'])
                    for k, p in proofs.items()}
        contribution_rows = [r for r in contribution_rows
                             if r.get('reason') != 'unlocated allocated contribution' or
                             (tuple(r['unit']), r['input_section'], r['offset'], r['size']) not in excluded]
    for key, report in units.items():
        if key not in proofs and not complete_with_neighbours(report, key, contribution_rows):
            report_rows.append(dict(unit=list(key), state='open', reason='unit comparison is incomplete'))
    combined = rows+weak_rows+contribution_rows+coverage_rows+report_rows+appended_rows
    code = int(any(r['state'] in ('open', 'overlapping', 'different') for r in combined))
    if all_units and objects is None:
        report_rows.append(dict(state='open', reason='reports were not checked against objects'))
        code = 2
    made_symbols = {identity(s): s for s in linker_symbols(program, made)}
    made_symbols.update((sid, appended[sid]) for sid in linker_appended)
    return dict(state='open' if code else 'closed', gaps=rows, weak_symbols=weak_rows,
                appended_symbols=appended_rows, discarded=[proofs[k] for k in sorted(proofs)],
                linker_made=dict(state='linker-made', count=len(made_symbols),
                                 names=[public(s.name) for s in made_symbols.values()],
                                 sections=[public(program.section(i).name) for i in sorted(made)]),
                contributions=contribution_rows, coverage=coverage_rows, reports=report_rows,
                other_objects=[dict(object_sha256=r['object_sha256'], state=r['state'],
                                    contributions=r['contributions']) for _, r in other_reports],
                open_ends=sum(r['state'] == 'open end' for r in combined),
                objects_checked=objects is not None), code
