"""Provisional identification of IStream implementations without event registrations."""
from collections import Counter
from contextlib import closing
import sqlite3

from match import ELF
from match.pe import PE
from . import disasm, retail, retail_calls, retail_holdout, retail_tables
from . import retail_stream_interface as interface, retail_stream_checks, retail_stream_secondary
from .retail_dispatch import _operands, _storage, highlow
from .retail_event import Cursor, require
from .type_evidence import TypeEvidence, unique
from .util import digest


SAMPLE = 'ZStream'
COHORT = ('ZipReadStream', 'MemStream', 'BufferedStream')
PREFIX = 12


def prefixes(pe, fixups):
    """Enumerate every eligible start, retaining overlapping windows for ambiguity tests."""
    cursor = Cursor(pe, fixups)
    for field in sorted(fixups):
        if field % 4 or not all(field+4*i in fixups for i in range(1, PREFIX)):
            continue
        try:
            targets = retail_tables._targets(cursor, field, PREFIX)
        except ValueError:
            continue
        yield field, targets


def _length(raw):
    # Additional register-only instructions from thiscall queryInterface.
    if raw[0] in (0x23, 0x1b, 0x0b, 0x31, 0x29) and raw[1] >= 0xc0:
        return 2
    if raw[:2] in (b'\x0f\x44', b'\x0f\x45') and raw[2] >= 0xc0:
        return 3
    return retail_calls._length(raw)


def windows_ids(pe, fixups, start, *, review=False):
    """Decode reachable comparisons. Every absolute operand requires a HIGHLOW record."""
    raw = next((data[start-base:start-base+512] for base, data in pe.code
                if base <= start < base+len(data)), b'')
    require(raw.startswith(b'\x55\x8b\xec'), 'unsupported queryInterface frame')
    _operands(fixups, start, 3)
    instructions, occupied, pending = {}, set(range(3)), [3]
    while pending:
        pos = pending.pop()
        if pos in instructions:
            continue
        require(3 <= pos < len(raw), 'queryInterface leaves window')
        try:
            size = _length(raw[pos:pos+15])
        except IndexError:
            raise ValueError('truncated queryInterface instruction') from None
        after = pos+size
        require(after <= len(raw) and occupied.isdisjoint(range(pos, after)),
                'overlapping or truncated queryInterface instruction')
        occupied.update(range(pos, after))
        ins = instructions[pos] = raw[pos:after]
        op = ins[0]
        absolute = op == 0xa1 or (op in (0x39, 0x3b, 0x8b) and size == 6 and ins[1] & 0xc7 == 5)
        _operands(fixups, start+pos, size, *([size-4] if absolute else []))
        if op in (0xc2, 0xc3):
            continue
        if op in (0x74, 0x75, 0xe9, 0xeb) or ins[:2] in (b'\x0f\x84', b'\x0f\x85'):
            width = 1 if size == 2 else 4
            pending.append(after+int.from_bytes(ins[-width:], 'little', signed=True))
            if op in (0xe9, 0xeb):
                continue
        pending.append(after)

    values = set()
    for address in interface.decisions(instructions, windows=True, review=review):
        word = address-pe.base
        require(word > 0 and word % 4 == 0, 'invalid interface ID address')
        _storage(pe, word, 4, writable=False)
        _operands(fixups, word, 4)
        value = int.from_bytes(pe.read_range(word, 4), 'little')
        require(value and value not in values, 'zero or aliased interface ID')
        values.add(value)
    return sorted(values)


def identify(pe, fixups, tables, stream_id, *, review=False):
    """Do not inspect capability, flush or secondary implementations here."""
    rows, failures = [], Counter()
    for table, targets in tables:
        try:
            getter = pe.read_range(targets[1], 4, executable=True)
            require(getter[:2] == b'\x8b\x41' and getter[3] == 0xc3 and
                    0 < getter[2] < 128 and not getter[2] % 4, 'unsupported getRef')
            _operands(fixups, targets[1], 4)
            values = windows_ids(pe, fixups, targets[3], review=review)
            require(stream_id in values and len(values) >= 2, 'no stream ID')
            rows.append(dict(table_rva=table, targets=targets, ids=values, ref_offset=getter[2]))
        except ValueError as error:
            failures[str(error)] += 1
    return rows, dict(failures)


def zero_write(elf, shape):
    symbol = elf.function(shape['slots'][5]['name'])
    code = elf.bytes(*elf.at(symbol.value, symbol.size), symbol.size)
    return code in (b'\x55\x89\xe5\x31\xc0\x5d\xc3', b'\x55\x31\xc0\x89\xe5\x5d\xc3',
                    b'\x55\x89\xe5\x5d\x31\xc0\xc3')


def _stub(pe, fixups, rva):
    try:
        _operands(fixups, rva, 5)
        return pe.read_range(rva, 5, executable=True) in (b'\x33\xc0\xc2\x08\x00', b'\x31\xc0\xc2\x08\x00')
    except ValueError:
        return False


def propose(pe, fixups, candidates, shape, ids, stub):
    matches = [row for row in candidates if row['ids'] == ids]
    result = dict(interface=shape, ids=ids, zero_write=stub, candidates=[r['table_rva'] for r in matches])
    if stub:
        matches = [r for r in matches if _stub(pe, fixups, r['targets'][5])]
        result['stub_candidates'] = [r['table_rva'] for r in matches]
    if len(matches) != 1:
        reason = 'competing stream tables' if matches else 'no supported stream table'
        return dict(result, state='unresolved', reason=reason)
    match = matches[0]
    methods = [dict(s, windows_rva=match['targets'][s['windows_slot']]) for s in shape['slots']]
    return dict(result, state='proposed', methods=methods, **match)


def predictions(evidence, db, pe, fixups, tables, *, review=False):
    stream = unique(evidence.objects['_ZN4dice3hfe2io11IID_IStreamE'], 'stream IID')
    stream_id = interface._word(evidence, stream.value)
    candidates, gaps = identify(pe, fixups, tables, stream_id, review=review)
    rows = {}
    for name in (SAMPLE, *COHORT):
        try:
            shape = interface.interface(evidence, name)
            ids = interface.identifiers(evidence, db, shape, review=review)
            require(stream_id in ids and len(ids) >= 2, 'no named stream ID in Linux method')
            rows[name] = propose(pe, fixups, candidates, shape, ids, zero_write(evidence.program, shape))
        except (ValueError, sqlite3.Error) as error:
            rows[name] = dict(state='unresolved', reason=str(error))
    ordered = sorted((r['table_rva'], n) for n, r in rows.items() if r['state'] == 'proposed')
    for (left, a), (right, b) in zip(ordered, ordered[1:]):
        if right < left+4*PREFIX:
            for name in (a, b):
                rows[name].update(state='conflict', reason='overlapping primary prefixes')
    return dict(prefixes=len(tables), stream_tables=candidates, gaps=gaps, development=rows.pop(SAMPLE),
                classes=rows)


def flush(sample, row):
    if sample['state'] != 'proposed':
        return dict(state='unresolved', reason='no unique development table')
    linux = sample['methods'][11]['name'] == row['methods'][11]['name']
    windows = sample['targets'][11] == row['targets'][11]
    return dict(state='agree' if linux == windows else 'different',
                linux_shared=linux, windows_shared=windows)


def score(evidence, pe, fixups, tables, snapshot):
    rows = snapshot['classes']
    sample = snapshot['development']
    checks, methods, secondary = {}, [], []
    for name, row in rows.items():
        if row['state'] != 'proposed':
            continue
        projected = row['methods']
        methods.extend(m['windows_rva'] for m in projected)
        exchanged = [dict(m) for m in projected]
        for i in (9, 10):
            exchanged[i]['windows_rva'] = projected[19-i]['windows_rva']
        def compare(targets):
            return retail_stream_checks.check(evidence.program, pe, fixups, targets,
                                              review=snapshot.get('cohort_use') == 'post-hoc')
        groups = retail_stream_secondary.check(evidence, name, pe, fixups, projected, tables)
        checks[name] = dict(capabilities=compare(projected), exchanged=compare(exchanged),
                            flush=flush(sample, row), secondary=groups)
        secondary.extend(groups)
    def totals(field):
        return retail_holdout._counts([r for row in checks.values() for r in row[field]], 2*len(rows))
    summary = dict(classes=len(rows), proposed=len(checks), conflicts=sum(r['state'] == 'conflict'
                   for r in rows.values()), slots=len(methods), unique_entries=len(set(methods)),
                   capabilities=totals('capabilities'), exchanged=totals('exchanged'),
                   flush=retail_holdout._counts([r['flush'] for r in checks.values()], len(rows)),
                   secondary_at_proposals=retail_holdout._counts(secondary, len(secondary)))
    return dict(summary=summary, checks=checks)


def run(config, *, review=False):
    elf, linux_sha = retail._original(config, retail.LINUX, ELF)
    pe, windows_sha = retail._original(config, retail.PROGRAM, PE)
    evidence, fixups = TypeEvidence(elf), highlow(pe)
    tables = list(prefixes(pe, fixups))
    db = disasm.open_index(config, retail.LINUX, expected_sha=linux_sha)
    require(db is not None, 'missing Linux disassembly index')
    with closing(db):
        snapshot = dict(version=1, scope='provisional', program=retail.PROGRAM, program_sha256=windows_sha,
                        linux_program=retail.LINUX, linux_sha256=linux_sha, sample=SAMPLE, cohort=list(COHORT),
                        **predictions(evidence, db, pe, fixups, tables, review=review))
    if review:
        snapshot['cohort_use'] = 'post-hoc'
    key = digest(snapshot)
    path = retail_holdout._save(config, 'predictions.json', snapshot)
    report = score(evidence, pe, fixups, tables, snapshot)
    require(key == digest(snapshot), 'prediction changed during scoring')
    report.update(version=1, scope='provisional', predictions=path, predictions_sha256=key)
    if review:
        report['cohort_use'] = 'post-hoc'
    result = retail_holdout._save(config, 'evaluation.json', report)
    summary = report['summary']
    status = 'provisional' if summary['proposed'] else 'blocked'
    if summary['conflicts'] or any(summary[field]['different'] for field in ('capabilities', 'flush')):
        status = 'conflict'
    output = dict(status=status, predictions=path, evaluation=result, summary=summary)
    if review:
        output['cohort_use'] = 'post-hoc'
    return output
