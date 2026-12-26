"""Standalone build-manifest measurements, ledgers and regression gate."""
import csv
from collections import defaultdict
import hashlib
import io
import json
import math
import os
from pathlib import Path
import re
import tempfile

from .elf import ELF, Unusable
from .linker import appended_context
from .measurement import Measurement
from .ownership import _check_boundaries, public, identity
from .runtime import select_runtime

LEDGER_FIELDS = ('name', 'file_record', 'address', 'unit', 'size', 'state', 'percentage')
UNIT_FIELDS = ('unit', 'kind', 'functions_exact', 'functions_total', 'code_bytes_exact',
               'code_bytes_total', 'verdict', 'failing_checks')
STATUSES = ('built', 'cached', 'failed', 'no source', 'library')


def key(table, index):
    return f'{table}:{index}' if index != '' else ''


def read_manifest(path, program):
    with Path(path).open('rb') as stream:
        data = stream.read(16*1024*1024+1)
    if len(data) > 16*1024*1024:
        raise Unusable('manifest byte bound exceeded')
    value = json.loads(data)
    if (not isinstance(value, dict) or value.get('version') != 1 or
            not isinstance(value.get('units'), list) or
            value.get('program_sha256', hashlib.sha256(program.data).hexdigest()) !=
            hashlib.sha256(program.data).hexdigest()):
        raise Unusable('invalid manifest or program digest')
    records = {key(s.table, s.index) for s in program.symtab if s.kind == 4}
    seen = set()
    for row in value['units']:
        if (not isinstance(row, dict) or not isinstance(row.get('unit'), str) or
                row['unit'] not in records or row['unit'] in seen or
                row.get('kind') not in ('source', 'library') or row.get('status') not in STATUSES):
            raise Unusable('invalid, unknown or repeated manifest unit')
        seen.add(row['unit'])
        if not isinstance(row.get('object', ''), str) or not isinstance(row.get('sha256', ''), str):
            raise Unusable('manifest object path and digest require strings')
        if row['status'] == 'library' and row['kind'] != 'library':
            raise Unusable('library status requires a library unit')
        if row.get('object'):
            if (row['status'] not in ('built', 'cached', 'library') or
                    not isinstance(row.get('sha256'), str) or not re.fullmatch('[0-9a-f]{64}', row['sha256'])):
                raise Unusable('manifest object requires a successful status and SHA-256')
        elif row['status'] in ('built', 'cached', 'library'):
            raise Unusable('successful source unit has no object')
    return value['units']


def measure(program, manifest, *, manifest_directory=Path('.'), prepare=None):
    measurement = Measurement(program)
    layout, units = measurement.base.functions, measurement.base.units
    data_layout = measurement.base.data
    by_id = {identity(s): s for s in program.symtab}
    records = {key(u['table'], u['index']): u for u in units}
    manifests = {r['unit']: r for r in manifest}
    inputs = {}
    for unit_key, row in manifests.items():
        if row.get('object'):
            obj = ELF.read(manifest_directory/row['object'])
            if hashlib.sha256(obj.data).hexdigest() != row['sha256']:
                raise Unusable('manifest object digest mismatch: '+unit_key)
            inputs[unit_key] = obj
    sources = {records[k]['index']: obj for k, obj in inputs.items() if manifests[k]['kind'] != 'library'}
    libraries = [(records[k]['index'], obj) for k, obj in inputs.items() if manifests[k]['kind'] == 'library']
    runtime = select_runtime({records[k]['index']: obj for k, obj in inputs.items()})
    context = appended_context(program, sources, [obj for _, obj in libraries], [i for i, _ in libraries],
                               _measurement=measurement)
    if context:
        scoped = measurement.layout(context)
        layout = scoped.functions+tuple(r for r in layout if (r['symbol_table'], r['symbol_index']) in context)
        data_layout = scoped.data
    if prepare is not None:
        # Results of these units from other processes enter the measurement's tables (match.plain).
        prepare(measurement, [(records[k]['index'], manifests[k]['kind'], obj) for k, obj in sorted(inputs.items())],
                context, runtime)
    objects, reports, others, library_reports, other_records = {}, [], [], [], []
    measured = defaultdict(list)
    required = defaultdict(set)
    owner = {}
    for r in layout+data_layout:
        index = r['emitted_index'] if r['binding'] == 'weak' else r['unit_index']
        owner[r['symbol_table'], r['symbol_index']] = key(r['symbol_table'], index)
    for unit_key, row in sorted(manifests.items()):
        if not row.get('object'):
            continue
        obj = inputs[unit_key]
        if row['kind'] == 'library':
            index = records[unit_key]['index']
            report = measurement.other(obj, index, context)
            others.append(obj); library_reports.append(report)
            other_records.append(index)
        else:
            index = records[unit_key]['index']
            report, _ = measurement.source(obj, index, context, runtime)
            reports.append(report); objects[index] = obj
        # Only results of the function judge can produce exact function rows.
        for check in report['checks']+report['header_copies']:
            result = check.get('function')
            if result and 'original' in result:
                sid = result['original']['table'], result['original']['index']
                # A binding/layout failure cannot turn a content result into ownership.
                measured[sid].append((unit_key, row['kind'], result))
                if not owner.get(sid): owner[sid] = unit_key
    made = measurement.linker_sections([*objects.values(), *others])
    for s in program.symtab:
        if ((s.kind in (1, 2, 6) or s.scope is not None) and 0 < s.section < len(program.sections) and
                program.section(s.section).flags & 2 and s.section not in made):
            unit_key = key(*s.scope) if s.scope else owner.get(identity(s), '')
            if unit_key: required[unit_key].add(identity(s))
    other_covered = { (s['table'], s['index']) for r in library_reports if r['state'] == 'complete'
                     for s in r['symbols'] }
    supplied = {key(r['unit']['table'], r['unit']['index']) for r in reports}
    uncovered = [dict(unit=k, name=public(records[k]['file'])) for k, symbols in sorted(required.items())
                 if k not in supplied and not symbols <= other_covered]
    # An unassigned symbol can belong to an anchorless record. Missing candidate
    # records stay explicit until object evidence settles that ownership.
    tested = set(measured) | other_covered
    tested.update((e['table'], e['index']) for report in reports
                  for claim in report['claims'] for e in claim['claimed'])
    candidate_records = set()
    for r in layout+data_layout:
        sid = r['symbol_table'], r['symbol_index']
        if sid in tested or owner.get(sid) or by_id[sid].section in made:
            continue
        for candidate in json.loads(r['unit_candidates'] or '[]'):
            candidate_key = key(candidate['table'], candidate['index'])
            if candidate_key not in supplied and not manifests.get(candidate_key, {}).get('object'):
                candidate_records.add(candidate_key)
    for k in sorted(candidate_records-{r['unit'] for r in uncovered}):
        uncovered.append(dict(unit=k, name=public(records[k]['file']), basis='unsettled ownership'))
    joint, _ = _check_boundaries(program, reports, all_units=not uncovered, objects=objects,
                                 others=others, other_records=other_records, measurement=measurement)
    if uncovered:
        joint['state'] = 'partial'
    joint['uncovered'] = uncovered
    for row in joint['appended_symbols']:
        symbol = row['symbol']
        sid = symbol['table'], symbol['index']
        definitions = {key(*d['unit']) for d in row['definitions'] if 'unit' in d}
        definitions.update(key(program.symtab[0].table, other_records[d['other']])
                           for d in row['definitions'] if 'other' in d and other_records[d['other']] is not None)
        candidates = [v for v in measured[sid] if v[0] in definitions]
        candidates.sort(key=lambda v: (v[2]['state'] != 'exact', -v[2]['percentage'], v[0]))
        if candidates:
            owner[sid] = candidates[0][0]
    ledger = []
    for r in layout:
        sid = r['symbol_table'], r['symbol_index']
        s = by_id[sid]
        unit_key = owner.get(sid, '')
        candidates = [v for v in measured[sid] if not unit_key or v[0] == unit_key]
        # Established emission ownership requires that unit's own object. For
        # unsettled copies prefer exact, then percentage and file-record order.
        candidates.sort(key=lambda v: (v[2]['state'] != 'exact', -v[2]['percentage'], v[0]))
        state, percentage = 'todo', 0.0
        if candidates:
            tested_unit, kind, result = candidates[0]
            if not unit_key: unit_key = tested_unit
            state = 'library' if kind == 'library' else 'exact' if result['state'] == 'exact' else 'near'
            percentage = result['percentage']
        ledger.append(dict(name=public(s.name), file_record=unit_key, address=f'0x{s.value:08x}',
                           unit=unit_key, size=s.size, state=state, percentage=percentage))
    ledger.sort(key=lambda r: (r['name'], r['file_record'], r['address']))
    report_by_unit = {key(r['unit']['table'], r['unit']['index']): r for r in reports}
    settled = {key(*proof['unit']) for proof in joint['discarded']}
    table = []
    grouped = defaultdict(list)
    for row in ledger: grouped[row['unit']].append(row)
    for unit_key in sorted(records, key=lambda k: tuple(map(int, k.split(':')))):
        rows = grouped[unit_key]
        definition = manifests.get(unit_key, {})
        kind = definition.get('kind', 'source')
        report = report_by_unit.get(unit_key)
        failures = []
        if definition.get('status') == 'failed': verdict = 'failed'
        elif kind == 'library': verdict = 'library'
        elif report is None: verdict = 'no source'
        elif unit_key in settled: verdict = 'complete'
        else:
            bad = [r for r in report['checks'] if r['state'] not in ('exact', 'boundary')]
            failures = sorted({r['check']+':'+r['name'] for r in bad})
            verdict = ('complete' if report['state'] == 'complete' else
                       'different' if any(r['state'] in ('different', 'extra', 'missing') for r in bad) else 'unverified')
        table.append(dict(unit=unit_key, kind=kind, functions_exact=sum(r['state'] == 'exact' for r in rows),
                          functions_total=len(rows), code_bytes_exact=sum(r['size'] for r in rows if r['state'] == 'exact'),
                          code_bytes_total=sum(r['size'] for r in rows), verdict=verdict,
                          failing_checks=json.dumps(failures, ensure_ascii=True, separators=(',', ':'))))
    return dict(ledger=ledger, units=table, joint=joint,
                functions_exact=sum(r['state'] == 'exact' for r in ledger), functions_total=len(ledger),
                code_bytes_exact=sum(r['size'] for r in ledger if r['state'] == 'exact'),
                code_bytes_total=sum(r['size'] for r in ledger),
                units_complete=sum(r['verdict'] == 'complete' for r in table), units_total=len(table))


def csv_text(rows, fields):
    stream = io.StringIO(newline='')
    writer = csv.DictWriter(stream, fields, lineterminator='\n')
    writer.writeheader(); writer.writerows(rows)
    return stream.getvalue()


def progress(result):
    return ('# Matching progress\n\n'
            f"Functions exact: {result['functions_exact']} / {result['functions_total']}.\n\n"
            f"Code bytes exact: {result['code_bytes_exact']} / {result['code_bytes_total']}.\n\n"
            f"Units complete: {result['units_complete']} / {result['units_total']}.\n\n"
            f"Joint state: {result['joint']['state']}.\n")


def read_csv(path, fields):
    with Path(path).open(encoding='utf-8', newline='') as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != list(fields):
            raise Unusable('invalid gate table columns')
        rows = list(reader)
    if any(None in r or any(v is None for v in r.values()) for r in rows):
        raise Unusable('invalid gate table row')
    return rows


def regressions(result, ledger, units):
    findings = []
    measured = {(r['name'], r['file_record'], r['address']): r for r in result['ledger']}
    seen = set()
    for r in read_csv(ledger, LEDGER_FIELDS):
        k = r['name'], r['file_record'], r['address']
        if k in seen or r['state'] not in ('todo', 'near', 'exact', 'library'):
            raise Unusable('invalid or repeated gate function')
        seen.add(k)
        p = float(r['percentage'])
        if not math.isfinite(p) or not 0 <= p <= 100:
            raise Unusable('invalid gate percentage')
        actual = measured.get(k, dict(state='todo', percentage=0))
        mismatch = (r['state'] == 'library') != (actual['state'] == 'library')
        supported = (r['state'] == actual['state'] or r['state'] == 'todo' or
                     r['state'] == 'near' and actual['state'] == 'exact')
        if mismatch or not supported or p > actual['percentage']:
            findings.append('function '+r['name']+' '+r['file_record']+' '+r['address']+
                            (' kind mismatch' if mismatch else ''))
    measured_units = {r['unit']: r for r in result['units']}
    seen.clear()
    for r in read_csv(units, UNIT_FIELDS):
        if r['unit'] in seen or r['verdict'] not in (
                'complete', 'different', 'unverified', 'failed', 'no source', 'library'):
            raise Unusable('invalid or repeated gate unit')
        seen.add(r['unit'])
        for f in ('functions_exact', 'functions_total', 'code_bytes_exact', 'code_bytes_total'):
            if not r[f].isdecimal():
                raise Unusable('invalid gate unit count')
        actual = measured_units.get(r['unit'], {})
        excess = any(int(r[f]) > actual.get(f, 0) for f in ('functions_exact', 'code_bytes_exact'))
        mismatch = r['kind'] != actual.get('kind') or ((r['verdict'] == 'library') !=
                                                     (actual.get('verdict') == 'library'))
        if mismatch or r['verdict'] != actual.get('verdict') or excess:
            findings.append('unit '+r['unit']+(' kind mismatch' if mismatch else ''))
    return findings


def atomic_text(path, text):
    path = Path(path); path.parent.mkdir(parents=True, exist_ok=True)
    fd, temporary = tempfile.mkstemp(dir=path.parent, prefix='.'+path.name)
    try:
        with os.fdopen(fd, 'w', encoding='utf-8', newline='\n') as stream:
            stream.write(text); stream.flush(); os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        if os.path.exists(temporary): os.unlink(temporary)


def run(args):
    program = ELF.read(args.program)
    manifest = read_manifest(args.manifest, program)
    result = measure(program, manifest, manifest_directory=Path(args.manifest).resolve().parent)
    if args.check:
        findings = regressions(result, args.ledger, args.units)
        if args.json:
            print(json.dumps(dict(regressions=findings[:40], total=len(findings)), sort_keys=True))
        else:
            for row in findings[:40]: print(row)
            print(f'check: {len(findings)} overclaims')
        return int(bool(findings))
    destinations = [p for p in (args.ledger, args.units, args.progress) if p]
    inputs = {Path(args.program).resolve(), Path(args.manifest).resolve()}
    inputs.update((Path(args.manifest).resolve().parent/r['object']).resolve()
                  for r in manifest if r.get('object'))
    if len({Path(p).resolve() for p in destinations}) != len(destinations) or any(
            Path(p).resolve() in inputs for p in destinations):
        raise Unusable('output paths must be distinct and must not replace inputs')
    for path, content in ((args.ledger, csv_text(result['ledger'], LEDGER_FIELDS)),
                          (args.units, csv_text(result['units'], UNIT_FIELDS)),
                          (args.progress, progress(result))):
        if path: atomic_text(path, content)
    print(json.dumps(result, sort_keys=True, indent=2) if args.json else progress(result), end='\n' if args.json else '')
    return 0
