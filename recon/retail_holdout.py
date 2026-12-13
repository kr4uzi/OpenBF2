"""Evaluate a fixed set of event classes on two pinned originals, outside matching."""
from collections import Counter
from contextlib import closing, nullcontext
from hashlib import sha256
import sqlite3

from match import ELF
from match.pe import PE
from . import disasm, retail, retail_interface, retail_serialization, retail_tables
from . import type_declarations, type_inventory
from .config import ReconError
from .retail_dispatch import _operands, _storage, highlow
from .retail_event import Cursor, require
from .type_evidence import TypeEvidence, unique
from .util import atomic_json, digest


SAMPLE = 'VoteEvent'
COHORT = ('BeginRoundEvent', 'EndOfRoundEvent', 'ChangePlayerNameEvent', 'ChangeSquadNameEvent',
          'FixPlayerTeamEvent', 'VerifyPlayerTeamEvent', 'JoinSquadEvent', 'LeaveSquadEvent')


def declaration(raw, name, *, review=False):
    """Use the declared base and getter, excluding comments and method bodies."""
    rows = type_declarations.analyze(raw.decode('utf-8-sig'))['declarations']
    owner = unique([r for r in rows if r['name'] == 'dice::hfe::'+name], 'reference class')
    require('unresolved file context' not in owner['issues'], 'conditional or malformed class declaration')
    bases = owner['bases']
    require(len(bases) == 1 and bases[0]['public'] and not bases[0]['virtual']
            and (review or bases[0]['name'] == 'GameEvent'),
            'unsupported base declaration')
    getter = unique([m for m in owner['virtuals'] if m['name'] == 'getType'], 'reference getter')
    require(getter['return_type'] == 'int' and getter['const'] and not getter['parameters'].strip()
            and not getter['pure'], 'unsupported getter declaration')
    result = dict(line=owner['line'], getter_line=getter['line'], issues=owner['issues'])
    if review:
        result['base'] = bases[0]['name']
    return result


def predictions(config, evidence, pe, fixups, *, review=False):
    revision, files = type_inventory.headers(config, prefix='Code/BF2/Game')
    sample = retail_tables.predict(evidence, pe, fixups, SAMPLE)
    headers, rows = {}, {}
    for name in COHORT:
        path = 'GameEvents/'+name+'.h'
        header = headers[name] = dict(path='Code/BF2/Game/'+path)
        try:
            require(path in files, 'missing reference header')
            header['sha256'] = sha256(files[path]).hexdigest()
            header.update(declaration(files[path], name, review=review))
            rows[name] = retail_tables.predict(evidence, pe, fixups, name, sample, review_base=header.get('base'))
        except ValueError as error:
            rows[name] = dict(state='unresolved', reason=str(error))
    retail_tables.exclude_collisions(sample, rows)
    return dict(reference=revision, headers=headers, development=sample, classes=rows)


def _load(c, row):
    """Check the proposed getter at its original slot. No search for a better one."""
    slot = row['interface']['getter_slot']
    c.pc = row['targets'][slot]
    _operands(c.fixups, c.pc, 6, 1)
    word = c.absolute('a1')
    c.op('c3')
    require(not word % 4, 'invalid getter storage')
    _storage(c.pe, word, 4, writable=False)
    _operands(c.fixups, word, 4)
    return word, int.from_bytes(c.pe.read_range(word, 4), 'little')


def getters(evidence, pe, fixups, rows):
    checks = {}
    for name, row in rows.items():
        result = checks[name] = dict(state='unresolved')
        try:
            result['linux_number'] = retail_interface.number(evidence, name)
            require(row['state'] == 'proposed', row.get('reason', 'no prediction'))
            word, number = _load(Cursor(pe, fixups), row)
            result.update(windows_word_rva=word, windows_number=number)
            if 'registration' in row and word != row['registration']['number_rva']:
                result.update(state='different', reason='getter reads a different registration word')
            elif number != result['linux_number']:
                result.update(state='different', reason='event numbers differ')
            else:
                result.update(state='agree')
        except ValueError as error:
            result['reason'] = str(error)
    # Compare all ordered wrong-class pairs, including any repeated numbers.
    controls = dict(tested=0, agreements=[])
    for name, result in checks.items():
        if 'windows_number' not in result:
            continue
        for other, expected in checks.items():
            if name != other and 'linux_number' in expected:
                controls['tested'] += 1
                if result['windows_number'] == expected['linux_number']:
                    controls['agreements'].append([name, other])
                    if result['state'] == 'agree':
                        result.update(state='unresolved', reason='non-unique event number')
    if any('linux_number' not in result for result in checks.values()):
        for result in checks.values():
            if result['state'] == 'agree':
                result.update(state='unresolved', reason='incomplete cohort for number uniqueness')
    return checks, controls


def serializers(inputs, methods, calibration):
    """Score the pair in place and with both destinations swapped."""
    observed = retail_serialization.check(*inputs, methods, calibration)
    swapped = []
    if len(observed) == 2:
        other = [dict(a, windows_rva=b['windows_rva'], windows_slot=b['windows_slot'])
                 for a, b in zip(observed, reversed(observed))]
        swapped = retail_serialization.check(*inputs, other, calibration)
    return observed, swapped


def _counts(rows, total):
    counts = Counter(r['state'] for r in rows)
    return dict(total=total, agree=counts['agree'], different=counts['different'],
                unresolved=total-counts['agree']-counts['different'])


def score(evidence, db, pe, fixups, predictions):
    inputs = evidence.program, db, pe, fixups
    rows = predictions['classes']
    checks, controls = getters(evidence, pe, fixups, rows)
    proposed = {name: row for name, row in rows.items() if row['state'] == 'proposed'}
    calibration, observed, swapped = {}, {}, {}
    try:
        calibration = retail_serialization.train(*inputs, predictions['development']['methods'])
    except (ValueError, ReconError, sqlite3.Error) as error:
        calibration = dict(reason=str(error))
    else:
        for name, row in proposed.items():
            observed[name], swapped[name] = serializers(inputs, row['methods'], calibration)

    entries = [s['windows_rva'] for row in proposed.values() for s in row['methods']]
    aliases = {str(rva): n for rva, n in Counter(entries).items() if n > 1}
    summary = dict(classes=len(rows), proposed=len(proposed), registrations=sum('registration' in row
                   for row in proposed.values()), conflicts=sum(r['state'] == 'conflict' for r in rows.values()),
                   methods=len(entries), unique_entries=len(set(entries)), getters=_counts(checks.values(), len(rows)),
                   wrong_class_pairs=controls['tested'], wrong_class_agreements=len(controls['agreements']),
                   serialization=_counts([r for pair in observed.values() for r in pair], 2*len(rows)),
                   swapped=_counts([r for pair in swapped.values() for r in pair], 2*len(rows)))
    result = dict(summary=summary, aliases=aliases, getters=checks, wrong_class=controls,
                  calibration=calibration, serialization=observed, swapped=swapped)
    development = {m['windows_rva'] for m in predictions['development']['methods']}
    overlap = development.intersection(entries)
    if aliases or overlap:
        result['development_overlap'] = sorted(overlap)
        seen = [r['windows_rva'] for pair in observed.values() for r in pair]
        summary.update(shared_with_development=len(overlap),
                       distinct_new_serializers=len(set(seen)-development))
    return result


def _save(config, filename, data):
    relative = 'state/retail/'+digest(data)+'/'+filename
    path = config.root/relative
    if path.resolve() != path:
        raise ValueError('linked retail output path')
    atomic_json(path, data)
    return relative


def run(config, *, review=False):
    elf, linux_sha = retail._original(config, retail.LINUX, ELF)
    pe, windows_sha = retail._original(config, retail.PROGRAM, PE)
    evidence, fixups = TypeEvidence(elf), highlow(pe)
    snapshot = dict(version=1, scope='provisional', program=retail.PROGRAM, program_sha256=windows_sha,
                    linux_program=retail.LINUX, linux_sha256=linux_sha, cohort=list(COHORT), sample=SAMPLE,
                    **predictions(config, evidence, pe, fixups, review=review))
    if review:
        snapshot['cohort_use'] = 'post-hoc'
    path = _save(config, 'predictions.json', snapshot)
    try:
        db = disasm.open_index(config, retail.LINUX, expected_sha=linux_sha)
        index_gap = None if db is not None else 'missing original Linux disassembly'
    except (OSError, ValueError, ReconError, sqlite3.Error) as error:
        db, index_gap = None, str(error)
    with closing(db) if db is not None else nullcontext() as connection:
        report = score(evidence, connection, pe, fixups, snapshot)
    if index_gap:
        report['index_gap'] = index_gap
    require(path == 'state/retail/'+digest(snapshot)+'/predictions.json', 'prediction changed during scoring')
    report.update(version=1, scope='provisional', predictions=path, predictions_sha256=digest(snapshot))
    if review:
        report['cohort_use'] = 'post-hoc'
    result = _save(config, 'evaluation.json', report)
    summary = report['summary']
    status = 'provisional' if summary['getters']['agree'] else 'blocked'
    if (summary['conflicts'] or summary['getters']['different'] or summary['wrong_class_agreements']
            or summary['serialization']['different'] or summary['swapped']['agree']):
        status = 'conflict'
    output = dict(status=status, predictions=path, evaluation=result, summary=summary)
    if review:
        output['cohort_use'] = 'post-hoc'
    return output
