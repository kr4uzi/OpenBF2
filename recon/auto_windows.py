"""Bounded, advisory Windows comparison of the current Linux production sources."""
from collections import Counter
from contextlib import closing
from hashlib import sha256
import json
from pathlib import Path
import sqlite3

from match import ELF
from match.coff import COFF
from match.layout import derive
from match.pe import PE
from match.windows import compare
from . import (assessment, auto_slots, auto_windows_build as host, build, comparison, disasm,
               retail, type_signatures, windows_buffers, windows_exports, windows_streams,
               windows_validation)
from .config import ReconError
from .retail_event import require
from .type_evidence import key
from .util import atomic_json, digest, dumps, file_hash


def _inputs(config):
    raw = host.read_input(build.description_path(config, retail.LINUX))
    desc = build.validate_description(json.loads(raw, object_pairs_hook=host.unique_keys))
    files = {}
    for path, pin in comparison.source_inputs(config.root).items():
        require(path.startswith('src/'), 'only the shared src include root is supported')
        data = host.read_input(build.tree_path(config.root, path))
        require(sha256(data).hexdigest() == pin, 'changed shared file '+path)
        files[path[4:]] = data
    return desc, files, sha256(raw).hexdigest()


def _population(desc, files, elf, db):
    """Re-derive every recorded marker from Linux identity and checked source scope."""
    units, tasks = {}, {}
    layout = {(r['symbol_table'], r['symbol_index']): r for r in derive(elf)[0]}
    records = {key(s): s.name for s in elf.symtab if s.kind == 4}
    for unit, record in sorted(desc['units'].items()):
        if record['kind'] != 'source' or not record['source']:
            continue
        path = record['source'].removeprefix('src/')
        require(record['source'] == 'src/'+path and path in files and path.endswith('.cpp')
                and Path(path).name == records.get(unit) == record['name'] and record.get('bodies'),
                'expected a mapped C++ translation unit with body markers')
        units[unit] = path
        marked = plain = files[path].decode()
        prototypes = {}
        for sid, marker in sorted(record['bodies'].items()):
            symbol = assessment.resolve(elf, unit, sid, layout=layout)
            require(sid not in tasks and marker == 'slot_'+sid.replace(':', '_'), 'duplicate or unexpected marker')
            prototypes[sid] = type_signatures._prototype(db, symbol)
            plain = plain.replace('/* recon:'+marker+' */ ', '').replace(' /* end:'+marker+' */', '')
            tasks[sid] = dict(unit=unit, symbol=sid, linux_name=symbol.name, prototype=prototypes[sid])
        rebuilt, markers, rejected = auto_slots.map_slots(plain, prototypes)
        require(not rejected and markers == record['bodies'] and marked == rebuilt, 'changed slot mapping '+path)
    require(0 < len(units) <= 16 and len(tasks) <= 512, 'expected 1 to 16 sources and at most 512 marked methods')
    return units, tasks


def _ranges(config, elf, pe, files, tasks):
    """No object data or scores are available when selecting ranges."""
    report = retail.discover(config)
    require(not report['summary']['conflicts'] and report['program_sha256'] == sha256(pe.data).hexdigest()
            and report['linux_sha256'] == sha256(elf.data).hexdigest(), 'inconsistent original discovery')
    claims, gaps = {}, {}
    ranges = retail.ranges(report)['functions']
    for name, location in ranges.items():
        method = report['declarations']['methods'][name]
        if method['state'] != 'unique' or len(method['candidates']) != 1:
            continue
        target, = method['candidates']
        sid = target['symbol']
        if sid in tasks:
            require(sid not in claims and report['methods'][name]['linux_symbol'] == sid
                    and tasks[sid]['unit'] == target['unit'] and tasks[sid]['linux_name'] == target['name'],
                    'conflicting Linux identity')
            claims[sid] = dict(name=name, linux_name=target['name'], **location)
    if windows_streams.HEADER in files:
        try:
            found, skipped = windows_streams.discover(config, elf, pe, files[windows_streams.HEADER])
        except ValueError as error:
            gaps['streams'] = str(error)
        else:
            gaps.update({sid: reason for sid, reason in skipped.items() if sid in tasks})
            for sid, entry in found.items():
                if sid in tasks:
                    require(sid not in claims and tasks[sid]['linux_name'] == entry['linux_name'],
                            'conflicting stream identity')
                    claims[sid] = entry
    return claims, gaps, digest(report)


def summary(rows):
    fields = Counter(field['state'] for row in rows for field in row['relocation_fields'])
    scored = [row for row in rows if row['percentage'] is not None]
    states = Counter(row['state'] for row in rows)
    return dict(methods=len(rows), scored=len(scored), exact=states['exact'], states=dict(states),
                full_byte_agreement=sum(r['percentage'] == 100 for r in scored),
                equal_bytes=sum(r['equal_bytes'] for r in scored),
                scored_original_bytes=sum(r['original_size'] for r in scored),
                scored_candidate_bytes=sum(r['candidate_size'] for r in scored),
                relocation_fields={state: fields[state] for state in ('equal', 'different', 'unresolved')})


def _measure(pe, tasks, units, claims, data):
    functions = {r['name']: {k: r[k] for k in ('rva', 'size', 'evidence')} for r in claims.values()}
    require(len(functions) == len(claims), 'multiple claims for one Windows name')
    hints = dumps(dict(version=1, program_sha256=sha256(pe.data).hexdigest(), functions=functions)).encode()
    objects, failures = {}, {}
    for unit, source in units.items():
        name = Path(source).stem+'.obj'
        if name not in data:
            failures[unit] = 'compilation failed'
            continue
        try:
            objects[unit] = COFF(data[name])
        except ValueError as error:
            failures[unit] = 'unsupported COFF '+str(error)
    rows = []
    for sid, task in tasks.items():
        unit = task['unit']
        if sid not in claims or unit in failures:
            row = dict(state='unverified', reason=failures.get(unit, 'no unique independent range'),
                       percentage=None, relocation_fields=[])
        else:
            name = claims[sid]['name']
            (row,), status = compare(pe, objects[unit], name=name, hints=hints)
            require(row['name'] == name and status in (1, 2) and not row['verified_boundary']
                    and row['state'] != 'exact', 'unexpected verified Windows result')
        rows.append(dict(task, **row))
    groups = {unit: dict(source='src/'+path, **summary([r for r in rows if r['unit'] == unit]))
              for unit, path in units.items()}
    return dict(summary=summary(rows), units=groups, failures=failures, rows=rows,
                skipped=dict(Counter(r['reason'] for r in rows if r['percentage'] is None)))


def _record(folder, result, compile):
    info = folder/'observations.json'
    current = folder.parent/'current.json'
    index = dict(compilation_sha256=folder.name, observations_sha256=digest(result))
    if compile:
        if info.exists():
            require(host.read_input(info) == dumps(result).encode(), 'conflicting recorded Windows observations')
        else:
            atomic_json(info, result)
        atomic_json(current, index)
    else:
        require(host.read_input(info) == dumps(result).encode() and host.read_input(current) == dumps(index).encode(),
                'Windows replay differs from the saved observations')
    return info


def ensure(config):
    """Compile once per shared input set and replay on subsequent supervisor passes."""
    return run(config, compile=None)


def _additional_ranges(config, program, elf, db, pe, files, tasks):
    claims, gaps, previous = {}, {}, None
    if program == retail.PROGRAM:
        claims, gaps, previous = _ranges(config, elf, pe, files, tasks)
    elif windows_streams.HEADER in files:
        try:
            found, skipped = windows_streams.discover(config, elf, pe, files[windows_streams.HEADER])
        except ValueError as error:
            gaps['streams'] = str(error)
        else:
            claims.update({sid: entry for sid, entry in found.items() if sid in tasks})
            gaps.update({sid: reason for sid, reason in skipped.items() if sid in tasks})
    if all('Game/'+owner+'.h' in files for owner in windows_buffers.CLASSES):
        try:
            found = windows_buffers.discover(elf, db, pe, files)
        except ValueError as error:
            gaps['buffers'] = str(error)
        else:
            for sid, entry in found.items():
                if sid in tasks:
                    require(sid not in claims, 'multiple Windows roles for a Linux method')
                    claims[sid] = entry
    for sid, claim in claims.items():
        require(claim['linux_name'] == tasks[sid]['linux_name'], 'inconsistent shared method identity')
    return claims, gaps, previous


def _observation(config, result, save):
    info = config.root/'state/windows-identification'/(digest(result)+'.json')
    require(info.resolve() == info, 'linked Windows identification output')
    if info.exists():
        require(host.read_input(info) == dumps(result).encode(), 'changed Windows identification record')
    elif save:
        require(len(dumps(result).encode()) <= 1024*1024, 'oversized identification report')
        atomic_json(info, result)
    return info.relative_to(config.root).as_posix() if info.exists() else None


def additional(config, program, *, save=False):
    """Recheck one pinned image with the same shared objects. Never compile here.

    Keep these comparisons separate from the dedicated-server replay, whose
    exact observation record must still reproduce under its original rules.
    """
    try:
        inputs = _inputs(config)
        desc, files, mapping = inputs
        elf, linux = retail._original(config, retail.LINUX, ELF)
        pe = windows_exports.original(config, program)
        exports = windows_exports.inspect(pe, program)
        db = disasm.open_index(config, retail.LINUX, expected_sha=linux)
        require(db is not None, 'missing Linux listing')
        with closing(db):
            units, tasks = _population(desc, files, elf, db)
            claims, gaps, previous = _additional_ranges(config, program, elf, db, pe, files, tasks)
        sources = sorted(units.values())
        _, compilation, data = host.objects(config, files, sources, shared=True)
        measured = _measure(pe, tasks, units, claims, data)
        status = 'partial' if measured['failures'] else 'measured'
        if not measured['summary']['scored']:
            status = 'blocked'
        result = dict(version=1, status=status, scope='provisional', program=program,
                      program_sha256=exports['program_sha256'], linux_sha256=linux, mapping_sha256=mapping,
                      object_variant='dedicated', judge_sha256=build.judge_hash(), compiled=len(data),
                      attempted=len(units), compilation_sha256=digest(compilation), discovery_sha256=previous,
                      claims=claims, gaps=gaps, exports=exports['summary'], entries=exports['exports'], **measured)
        require(_inputs(config) == inputs and file_hash(config.original(retail.LINUX)) == linux
                and windows_exports.original(config, program).data == pe.data,
                'changed Windows study inputs')
        info = _observation(config, result, save)
        # Keep the original comparison and hint inputs byte-for-byte stable.
        # Candidate-dependent checks can never feed back into selection.
        review = windows_validation.check(pe, claims, tasks, units, data)
        sidecar = dict(version=1, scope='provisional', program=program, comparison_sha256=digest(result),
                       program_sha256=exports['program_sha256'], **review)
        validation = dict(review['summary'], report=_observation(config, sidecar, save))
        result = dict(result, summary=dict(result['summary'], validation=validation))
        return dict(report=info,
                    **{k: v for k, v in result.items() if k not in ('rows', 'claims', 'entries')})
    except (OSError, ValueError, KeyError, TypeError, AttributeError, IndexError, sqlite3.Error) as error:
        raise ReconError('Windows identification: '+str(error)) from error


def run(config, *, compile=False):
    """Called under the coordinator lock. Default replay never invokes a compiler."""
    try:
        inputs = _inputs(config)
        desc, files, mapping = inputs
        elf, linux = retail._original(config, retail.LINUX, ELF)
        pe, windows = retail._original(config, retail.PROGRAM, PE)
        db = disasm.open_index(config, retail.LINUX, expected_sha=linux)
        require(db is not None, 'missing Linux listing')
        with closing(db):
            units, tasks = _population(desc, files, elf, db)
        claims, gaps, discovered = _ranges(config, elf, pe, files, tasks)
        sources = sorted(units.values())
        if compile is None:
            compile = not host.recorded(config, files, sources)
        folder, compilation, data = host.objects(config, files, sources, compile=compile, shared=True)
        measured = _measure(pe, tasks, units, claims, data)
        errors = {row['unit']: dict(exit=row['status'], errors=row.get('errors', []))
                  for row in compilation['compiles'] if row['status']}
        status = 'partial' if measured['failures'] else 'measured'
        if not measured['summary']['scored']:
            status = 'blocked'
        result = dict(version=1, status=status, scope='provisional', program=retail.PROGRAM,
                      program_sha256=windows, linux_sha256=linux, mapping_sha256=mapping,
                      judge_sha256=build.judge_hash(), compiled=len(data), attempted=len(units),
                      compilation_sha256=digest(compilation), discovery_sha256=discovered,
                      claims=claims, gaps=gaps, compiler_errors=errors, **measured)
        require(_inputs(config) == inputs and file_hash(config.original(retail.LINUX)) == linux
                and file_hash(config.original(retail.PROGRAM)) == windows, 'changed Windows study inputs')
        info = _record(folder, result, compile)
        return dict(report=info.relative_to(config.root).as_posix(), replay=not compile,
                    **{k: v for k, v in result.items() if k not in ('rows', 'claims')})
    except (OSError, ValueError, KeyError, TypeError, AttributeError, IndexError, sqlite3.Error) as error:
        raise ReconError('Windows comparison: '+str(error)) from error
