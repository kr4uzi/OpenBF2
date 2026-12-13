"""Compare one submitted definition and retain the unit judge's other findings."""
from collections import Counter, defaultdict
import json

from match import Unusable
from match.layout import derive
from match.ownership import identity, public
from match.unit import defined, run_unit

from .config import ReconError


def _key(symbol):
    return f'{symbol.table}:{symbol.index}'


def resolve(program, unit, symbol, *, layout=None):
    """Require an original identity and owner before offering a worker the task."""
    if program.kind != 2 or len({s.table for s in program.symtab}) != 1:
        raise ReconError('comparison requires a non-PIC ELF ia32 executable with one static symbol table')
    record = next((s for s in program.symtab if s.kind == 4 and _key(s) == unit), None)
    if not record or not record.name or record.scope != identity(record):
        raise ReconError('comparison requires an original file record')
    target = next((s for s in program.symtab if s.kind == 2 and _key(s) == symbol), None)
    if (not target or not target.name or not target.size or target.binding not in (0, 1, 2)
            or not 0 < target.section < len(program.sections)):
        raise ReconError('comparison requires a defined, sized function')
    section = program.section(target.section)
    if section.kind == 8 or section.flags & 6 != 6:
        raise ReconError('comparison requires file-backed executable code')
    matches = [s for s in program.functions[target.name]
               if s.binding in (1, 2) or s.scope == record.scope]
    if matches != [target]:
        raise ReconError('ambiguous function or wrong file scope')
    if target.binding:
        # A global's name alone says nothing about where the definition lives.
        # Allow the sole possible file in a gap. The candidate's actual claim
        # still has to be accepted by the independent unit judge.
        if layout is None:
            rows, _, _ = derive(program)
            row = next(r for r in rows if (r['symbol_table'], r['symbol_index']) == identity(target))
        else:
            row = layout[identity(target)]
        owner = row['emitted_index'] if target.binding == 2 else row['unit_index']
        if owner != record.index:
            possible = json.loads(row['unit_candidates'] or '[]')
            if len(possible) != 1 or possible[0]['index'] != record.index:
                raise ReconError('ambiguous or incorrect function owner')
    return target


def _unpaired_orders(judge):
    """Find data order checks with no original object to put in order."""
    objects = defined(judge.o, 1)
    sections = {s.section for s in objects}
    unpaired = sections - {s.section for s in objects if s.index in judge.pairs}
    if not unpaired:
        return set()
    # Unit.data_order reports only a public name. Keep every row when that
    # label could also identify another section or a function order check.
    labels = Counter(public(s.name) for s in judge.o.sections)
    labels.update(('functions', 'headers'))
    if 0xfff2 in sections:
        labels['COMMON'] += 1
    names = {'COMMON' if i == 0xfff2 else public(judge.o.section(i).name) for i in unpaired}
    return {name for name in names if labels[name] == 1}


def _facts(judge, report, provisional):
    """Keep identities in the original, independent of object symbol numbering."""
    facts = [f"unit {_key(judge.record)} {report['program_sha256']}"]
    unpaired = _unpaired_orders(judge)
    if report['state'] == 'complete':
        facts.append('unit complete')
    for group in ('checks', 'header_copies'):
        for row in report[group]:
            if row['state'] != 'exact':
                continue
            if group == 'checks' and row['check'] == 'order' and row['name'] in unpaired:
                continue
            if 'function' in row:
                origin = row['function']['original']
                if (origin['table'], origin['index']) not in provisional:
                    facts.append(f"{group} function {origin['table']}:{origin['index']}")
                continue
            if 'extent' in row or (row['check'] == 'coverage' and row.get('reason') != 'program padding'):
                # Whole spans are preserved below. Object padding alone may
                # move while a still-incomplete definition changes length.
                continue
            details = {k: row[k] for k in ('name', 'size', 'alignment', 'target') if k in row}
            facts.append(group+' '+row['check']+' '+json.dumps(details, sort_keys=True))
    for s in judge.o.symtab:
        original = judge.pairs.get(s.index)
        if original is not None and original.binding == s.binding:
            # A content match can coexist with a separate binding failure.
            facts.append('binding '+_key(original))
            if s.kind == 1 and s.section in judge.data_bases:
                # Spacing can already agree even if another member of the
                # same contribution still has different contents.
                base, section, _, basis = judge.data_bases[s.section]
                if basis == 'named object' and section == original.section and base+s.value == original.value:
                    facts.append('spacing '+_key(original))
    for c in report['contributions']:
        if c['state'] == 'exact':
            # Key spans by their linked location. Adding another definition
            # can extend a section without losing any previously proved byte.
            key = (c['section'], public(c['input_name']), c['alignment'], c['sharing'])
            facts.append('span '+json.dumps([key, c['start'], c['start']+c['size']]))
    return sorted(facts)


def regressions(before, after):
    """Lost verified facts; neither a score nor an equal exact count suffices."""
    if 'unusable' in (before.get('unit_state'), after.get('unit_state')):
        return ['unusable unit comparison']
    lost = Counter(before['facts']) - Counter(after['facts'])
    # Account for exact contributions extended at either end. Consume each
    # replacement once, including when multiple equal strings share a span.
    gained = Counter(after['facts']) - Counter(before['facts'])
    spans = [json.loads(f[5:]) for f in gained.elements() if f.startswith('span ')]
    findings = []
    for fact in lost.elements():
        if fact.startswith('span '):
            key, start, end = json.loads(fact[5:])
            covering = next((s for s in spans if s[0] == key and s[1] <= start and end <= s[2]), None)
            if covering:
                spans.remove(covering)
                continue
        findings.append(fact)
    return findings


def _diagnostics(program, candidate, target, result):
    if result.get('reason'):
        return result['reason']
    lines = [f"Original {result['original_size']} bytes, candidate {result['candidate_size']} bytes."]
    for field in result['differing_relocations'][:6]:
        lines.append(f"+0x{field['offset']:x} {field['kind']} {field['state']}: "
                     f"expected {field['original_target']}, got {field['candidate_target']} "
                     f"{field.get('reason', '')}".rstrip())
    offset = result['first_differing_offset']
    if result['differing_plain_bytes'] and offset is not None:
        obj = candidate.function(target.name)
        lines.append(f"{result['differing_plain_bytes']} plain bytes differ. First difference at +0x{offset:x}.")
        for label, image, sym, base in (('original', program, target, program.section(target.section).address),
                                        ('candidate', candidate, obj, 0)):
            size = min(sym.size-offset, 16)
            data = image.bytes(sym.section, sym.value-base+offset, size) if size > 0 else b''
            lines.append(label+' '+(data.hex(' ') or '<end>'))
    return '\n'.join(lines)


def _provisional_sections(judge):
    # The matcher validates an anonymous writable target by its entire
    # contribution. Its internal pointer chain is absent from data_ranges.
    if not judge.neighbour_sections:
        return set()
    parents = defaultdict(set)
    for section, relocations in judge.o.relocations.items():
        if judge.o.section(section).flags & 4:
            continue
        for rel in relocations:
            if rel.symbol.kind == 3 or not rel.symbol.name:
                parents[rel.symbol.section].add(section)
    pending = set(judge.neighbour_sections)
    todo = list(pending)
    while todo:
        for parent in parents[todo.pop()] - pending:
            pending.add(parent)
            todo.append(parent)
    return {i for i in pending if judge.o.section(i).flags & 1}


def _unsettled(judge, report):
    """Find conditional function matches, including pointers stored in data."""
    whole = _provisional_sections(judge)
    # Read-only data can instead be matched one referenced range at a time.
    # Check just the nested fields the judge actually compared for each row.
    problems = {}
    for section, relocations in judge.o.relocations.items():
        for rel in relocations:
            original = judge.pairs.get(rel.symbol.index)
            if rel.symbol.section in judge.neighbour_sections or (
                    rel.symbol.section in whole and (rel.symbol.kind == 3 or not rel.symbol.name)):
                reason = 'Referenced data location requires confirmation by neighbouring units.'
            elif (original is not None and original.binding != rel.symbol.binding and
                  rel.symbol.index not in judge.localized):
                reason = 'Referenced symbol binding differs.'
            else:
                continue
            problems[public(judge.o.section(section).name), rel.offset] = reason
    if not problems:
        return {}
    definitions = {identity(judge.pairs[s.index]): s for s in judge.o.symtab
                   if s.kind == 2 and s.index in judge.pairs}
    provisional = {}
    for row in report['checks'] + report['header_copies']:
        result = row.get('function')
        if not result or result['state'] != 'exact':
            continue
        key = result['original']['table'], result['original']['index']
        definition = definitions[key]
        code = dict(section=public(judge.o.section(definition.section).name), offset=definition.value,
                    relocation_fields=result['relocation_fields'])
        for data in [code, *result['data_ranges']]:
            for field in data.get('relocation_fields', ()):
                reason = problems.get((data['section'], data['offset']+field['offset']))
                if reason:
                    provisional[key] = reason
    return provisional


def assess(program, candidate, unit, symbol, name, *, runtime=None):
    """Measure the selected definition even while the rest of the file is incomplete."""
    target = resolve(program, unit, symbol)
    if target.name != name:
        raise ReconError('function identity differs from the requested symbol name')
    outcome = dict(state='unverified', percentage=0.0, facts=[], unit_state='unusable')
    try:
        judge, report, _ = run_unit(program, candidate, int(unit.split(':')[1]), runtime=runtime)
    except Unusable as error:
        return dict(outcome, diagnostics=public(str(error))[:1024])
    return from_report(program, candidate, target, judge, report, runtime=runtime)


def from_report(program, candidate, target, judge, report, *, runtime=None):
    """Apply the same function checks when evaluating several definitions from one build."""
    name = target.name
    outcome = dict(state='unverified', percentage=0.0)
    provisional = _unsettled(judge, report)
    outcome.update(unit_state=report['state'], facts=_facts(judge, report, provisional))
    if runtime is not None:
        from .stream_units import runtime_proof
        try:
            proof = runtime_proof(program, runtime, report)
        except ValueError as error:
            return dict(state='unverified', percentage=0.0, facts=[], unit_state='unusable',
                        diagnostics=public(str(error))[:1024])
        outcome['runtime'] = proof
        # Header receipts retain only the facts and selected identity.
        provider = proof['unit']
        outcome['facts'].append(f"runtime {provider['table']}:{provider['index']} {proof['object_sha256']}")
        outcome['facts'].sort()
    results = [r['function'] for r in report['checks'] if 'function' in r and
               r['function']['original']['index'] == target.index and
               r['function']['original']['table'] == target.table]
    definitions = candidate.functions.get(name, [])
    if (len(results) != 1 or len(definitions) != 1 or definitions[0].binding != target.binding
            or judge.pairs.get(definitions[0].index) != target
            or target.binding != 2 and identity(target) not in judge.owned):
        return dict(outcome, diagnostics='Missing, ambiguous or misplaced definition, or incorrect binding.')
    result = results[0]
    pending = provisional.get(identity(target))
    if not pending and result['state'] in ('different', 'exact'):
        outcome['state'] = result['state']
    diagnostics = pending or _diagnostics(program, candidate, target, result)
    return dict(outcome, percentage=result['percentage'], judge_state=result['state'],
                diagnostics=diagnostics.encode()[:4096].decode(errors='ignore'))
