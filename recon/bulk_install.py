"""Install the corpus files which reproduce original functions under src/ and include/.

An installed file can be unfinished. Every function in it which is not proven exact carries a mark.
"""
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
import json
import multiprocessing
import os
from pathlib import PurePosixPath
import re

from match import ELF, Unusable

from . import auto_build, build, bulk, bulk_join, bulk_marks, comparison
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


_measurement = None


def apply(config, *, checkpoint=None):
    """Measure, install and compile the installed corpus without dispatching work."""
    snapshot, result = bulk.measure(config)
    if checkpoint:
        checkpoint('installing bulk source', snapshot)
    installed = result['installed'] = install(config, snapshot)
    if checkpoint:
        checkpoint('building installed source')
    installed.update(compile_installed(config, snapshot))
    return result


def _load(path):
    global _measurement
    from match.measurement import Measurement
    _measurement = Measurement(ELF.read(path))


def _check(item):
    """The unit judge bounds its work per file. Such a file cannot take part in a joint measurement."""
    path, record = item
    try:
        report, _ = _measurement.source(ELF.read(path), record, frozenset(), None)
    except Unusable as error:
        return dict(reason=str(error), complete=False, missing=[])
    rows = {(f"{r['symbol']['table']}:{r['symbol']['index']}", r['name']) for r in report['checks']
            if r['state'] == 'missing' and r['check'] in ('functions', 'headers') and r.get('symbol')}
    return dict(reason='', complete=report['state'] == 'complete',
                missing=sorted(map(list, rows), key=lambda r: [int(n) for n in r[0].split(':')]))


def examine(config, objects):
    """{file record: result of the unit judge}. Known objects are not examined again."""
    path = bulk.folder(config)/'unit-judge.json'
    saved = bulk.read(path, {})
    rules = digest([2, build.judge_hash(), file_hash(config.original(bulk.PROGRAM))])
    known = saved.get('objects', {}) if saved.get('rules') == rules else {}
    keys = {record: record+' '+file_hash(obj) for record, obj in objects.items()}
    todo = sorted((r for r in objects if keys[r] not in known), key=lambda r: -objects[r].stat().st_size)
    if todo:
        count = max(1, min(5, (os.cpu_count() or 2)-2))
        with ProcessPoolExecutor(count, mp_context=multiprocessing.get_context('spawn'), initializer=_load,
                                 initargs=(str(config.original(bulk.PROGRAM)),)) as pool:
            items = [(str(objects[r]), int(r.split(':')[1])) for r in todo]
            known.update(zip((keys[r] for r in todo), pool.map(_check, items)))
    atomic_json(path, dict(rules=rules, objects={k: known[k] for k in keys.values()}))
    return {r: known[k] for r, k in keys.items()}


def selected(snapshot):
    """{file record: key of the unit which an installation takes}.

    A record has one translation unit. Where the corpus holds a generated module beside the reference
    source, the one with more exact bytes is taken, and the reference if both have as many. The unit of a
    generated main source of joined sources is not taken while bulk_join.INSTALL_GENERATED is False.
    """
    best, withheld = {}, bulk_join.withheld(snapshot.corpus)
    for key, unit in snapshot.units.items():
        if unit['origin'] == 'landed' or key in withheld:
            continue
        value = (sum(r[2] for r in snapshot.scores.get(key, ()) if r[3] == 'exact'), unit['origin'] == 'reference')
        if unit['record'] not in best or value > best[unit['record']][0]:
            best[unit['record']] = value, key
    return {record: key for record, (_, key) in best.items()}


def plan(config, snapshot):
    """Unmarked files, their corpus names and the file records of every unit with an exact function.

    A translation unit takes the file name of the original record and the seed of its compilation. Its
    first line names the folder of the reference and the file name of the record.
    """
    corpus = snapshot.corpus
    taken = set(selected(snapshot).values())
    files, units, keys = {}, {}, []
    for key, unit in snapshot.units.items():
        if key not in taken or not any(r[3] == 'exact' for r in snapshot.scores.get(key, ())):
            continue
        for name in corpus.closure(unit['name']):
            target = unit['path'] if name == unit['name'] else name
            if files.setdefault(target, name) != name:
                raise ReconError('bulk: two sources would be installed as '+target)
        keys.append(key)
        units[unit['record']] = dict(kind='source', name=PurePosixPath(unit['path']).name, source=unit['path'],
                                     option_set=unit['set'], **({'seed': unit['seed']} if 'seed' in unit else {}))
    if len({n.casefold() for n in files}) != len(files):
        raise ReconError('bulk: installed files differ only in case')
    return files, units, keys


def _marked(snapshot, files, units, keys, results):
    """{installed name: source with marks}. Files without a source function stay as they are."""
    marks = bulk_marks.source(snapshot, keys, sorted({n for n in files.values() if n.startswith(('src/', bulk.MODULES))}))
    records = {row['source']: record for record, row in units.items()}
    result = {}
    for name, origin in files.items():
        data = (snapshot.corpus.root/origin).read_bytes()
        labels, record = marks.get(origin, {}), records.get(name)
        finished = results[record]['complete'] if record else True
        if labels or not finished:
            data = bulk_marks.annotate(data.decode('utf-8'), labels, record or '',
                                       bulk_marks.missing(results[record]['missing']) if record else ()).encode('utf-8')
        result[name] = data
    return result


def _renamed(folder, name):
    """Remove a file whose name differs only in case, so that the new name takes effect."""
    for path in folder.iterdir() if folder.is_dir() else ():
        if path.name != name and path.name.casefold() == name.casefold():
            path.unlink()


def install(config, snapshot):
    """Write the planned files and the build description. Never replace a file edited by hand."""
    root = config.root
    origins, units, keys = plan(config, snapshot)
    record = root/bulk.INSTALLED
    previous = bulk.read(record, {}).get('files', {})
    for name in previous.keys() | origins.keys():
        path = build.tree_path(root, name)
        if not name.startswith(('src/', 'include/')) or path.resolve() != path:
            raise ReconError('bulk: unsafe installation path')
    target = build.description_path(config, bulk.PROGRAM)
    desc = build.validate_description(json.loads(target.read_bytes()))
    own = {row['source'] for row in desc['units'].values() if row.get('option_set') in snapshot.corpus.profile['sets']}
    if previous:
        edited = [n for n, h in previous.items() if (root/n).is_file() and file_hash(root/n) != h]
        if edited:
            raise ReconError('bulk: installed files were edited: '+', '.join(sorted(edited)[:8]))
    objects = {snapshot.units[k]['record']: snapshot.builds[k]['folder']/'unit.o' for k in keys}
    results = examine(config, objects)
    skipped = {k: r['reason'] for k, r in results.items() if r['reason']}
    files = _marked(snapshot, origins, units, keys, results)
    kept = {k: r for k, r in desc['units'].items()
            if k not in units and r['source'] not in own and r['source'] not in files}
    desc['option_sets'].update({name: snapshot.corpus.profile['sets'][name] for name in {u['option_set'] for u in units.values()}})
    desc['units'] = dict(kept, **{k: v for k, v in units.items() if k not in skipped})
    desc = build.validate_description(desc)
    hashes = {n: sha256(data).hexdigest() for n, data in files.items()}
    installed = dict(version=1, program=bulk.PROGRAM, files=hashes, unmeasured=skipped)
    if observe := getattr(config, 'bulk_outputs', None):
        observe({**dict.fromkeys(previous), **hashes, target.relative_to(root).as_posix(): digest(desc),
                 bulk.INSTALLED: digest(installed)})
    changed = 0
    for name, data in sorted(files.items()):
        path = root/name
        _renamed(path.parent, path.name)
        if not path.is_file() or path.read_bytes() != data:
            path.parent.mkdir(parents=True, exist_ok=True)
            atomic_bytes(path, data)
            path.chmod(0o644)
            changed += 1
    removed = [n for n in previous if n not in files and (root/n).is_file()]
    for name in removed:
        (root/name).unlink()
    if any(file_hash(root/n) != h for n, h in hashes.items()):
        raise ReconError('bulk: changed installed source')
    atomic_json(target, desc)
    atomic_json(record, installed)
    log('Bulk source installed', len(files), 'files', changed, 'changed', len(desc['units']), 'mapped', flush=True)
    return dict(files=len(files), changed=changed, removed=len(removed), mapped=len(desc['units']),
                unmeasured={k: units[k]['source'] for k in skipped})


def compile_installed(config, snapshot):
    """Build the installed files in the ordinary way and compare the objects with the measured ones."""
    inputs = comparison.source_inputs(config.root)
    manifest = auto_build.installed(config, bulk.PROGRAM, unchanged=lambda: inputs == comparison.source_inputs(config.root))
    rows = {r['unit']: r for r in manifest['units']}
    failed = sorted(k for k, r in rows.items() if r['status'] == 'failed')
    measured = selected(snapshot)
    differ = []
    for record, row in rows.items():
        key = measured.get(record)
        # A file landed by another stage can remain where the corpus has no exact function.
        if (row['object'] and row['option_set'] in snapshot.corpus.profile['sets']
                and key and snapshot.builds[key].get('status') == 'ok'):
            seeded = bool(snapshot.units[key].get('seed'))
            objects = ELF.read(row['object']), ELF.read(snapshot.builds[key]['folder']/'unit.o')
            if _content(objects[0], seeded) != _content(objects[1], seeded):
                differ.append(record)
    return dict(built=sum(bool(r['object']) for r in rows.values()), failed=failed, different=sorted(differ))


_ANONYMOUS = re.compile(rb'(_GLOBAL__N_[\w.]*?\.(?:cpp|c))\w{6}')


def _content(image, seeded=False):
    """Everything but the name of the source file and, without a seed, the random part of anonymous namespace names.

    A seed gives that part its original value, so a seeded object keeps it.
    """
    def plain(data):
        return data if seeded else _ANONYMOUS.sub(rb'\1', data)
    return ([(plain(s.name.encode()), s.kind, s.flags, s.size,
              plain(bytes(image.data[s.offset:s.offset+s.size])) if s.kind != 8 else b'')
             for s in image.sections if s.kind not in (2, 3)],
            [(plain(s.name.encode()), s.value, s.size, s.kind, s.binding, s.section)
             for s in image.symtab if s.kind != 4])
