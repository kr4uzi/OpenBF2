"""Compile disposable Linux header consumers. These observations carry no match credit."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from contextlib import nullcontext
from hashlib import sha256
import json
from pathlib import Path
import re
from types import SimpleNamespace

from match import ELF, Unusable
from . import (auto, auto_dedicated, auto_discover, auto_evidence, auto_extend, auto_plan,
               auto_storage, build, calibration, comparison, header_drafts, remote,
               type_declarations, type_inventory)
from .config import Config, ReconError
from .util import atomic_json, digest, file_hash


PATH = auto_evidence.FOLDER+'/header-pool.json'
UNIT = 'src/ReconHeaderPool.cpp'
SIZES = 'ReconHeaderPoolSizes'
SCOPE = 'compiler inputs only'


def _eligible(name):
    return (type_inventory._safe(name) and remote.safe_name(name) and name.lower().endswith(type_inventory.SUFFIXES)
            and not name.casefold().startswith('external/')
            and bool(re.fullmatch(r'[a-zA-Z0-9_./+-]+', name)))


def _pins(config):
    folder = auto_plan.folder(auto_extend.extended(config))
    plan = auto.read(folder/'plan.json')
    profile = plan['profile']
    spec = profile['spec']
    if (auto.read(folder/'baseline.json')['plan'] != digest(plan)
            or comparison.source_inputs(folder/'baseline') != plan['files']
            or profile['program_sha256'] != file_hash(config.original(auto_plan.PROGRAM))
            or profile['judge_sha256'] != build.judge_hash()
            or not auto_dedicated._enabled(profile)
            or auto_dedicated._conditions(spec) != auto_dedicated._LINUX_SERVER
            or profile['kit'] != spec['kit'] or spec['includes'] != ['src', 'include']):
        raise ReconError('changed Linux header probe inputs')
    pinned = {n[4:]: (folder/'baseline'/n).read_bytes() for n in plan['files']
              if n.startswith('src/') and not n.endswith('.cpp')}
    if any(sha256(data).hexdigest() != plan['files']['src/'+n] for n, data in pinned.items()):
        raise ReconError('changed pinned header')
    return profile, pinned


def inventory(profile, files, pinned):
    files = files | pinned
    files.update(auto_storage.declarations(files, pinned))
    graph = type_inventory.graph(files)
    drafts, closures, skipped = {}, {}, {}
    for name, data in sorted(files.items()):
        if _eligible(name):
            drafts[name] = ((data, [], []) if name in pinned
                            else auto_discover.header_draft(profile, name, data, graph))
    for name in drafts:
        try:
            members = auto_discover.dependencies(name, graph)
            for dep in members:
                if dep not in drafts:
                    raise ValueError('unsupported dependency '+dep)
                if drafts[dep][2]:
                    raise ValueError(dep+' '+drafts[dep][2][0])
            header_drafts.check_discovery({'src/'+n: drafts[n][0] for n in members}, drafts)
            closures[name] = members
        except (ValueError, ReconError, RecursionError) as error:
            skipped[name] = str(error)[:240]
    return {n: d[0] for n, d in drafts.items() if not d[2]}, closures, skipped


def _classes(text):
    try:
        rows = type_declarations.analyze(text.decode('utf-8-sig'))['declarations']
    except (ValueError, RecursionError):
        return []
    counts = Counter(r['name'] for r in rows)
    return sorted(r['name'] for r in rows if not r['issues'] and counts[r['name']] == 1
                  and re.fullmatch(r'[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*', r['name'], re.ASCII))[:64]


def _sizes(obj, names):
    if obj.kind != 1:
        raise ReconError('header probe object is not relocatable')
    if not names:
        return {}
    symbols = [s for s in obj.symtab if s.name == SIZES]
    if len(symbols) != 1:
        raise ReconError('ambiguous header probe sizes')
    symbol, = symbols
    section = obj.section(symbol.section)
    if ((symbol.kind, symbol.binding, symbol.size) != (1, 1, 4*len(names))
            or (section.name, section.kind, section.flags) != ('.data', 1, 3)
            or symbol.value % 4 or any(r.offset < symbol.value+symbol.size and r.offset+4 > symbol.value
                                      for r in obj.relocations.get(symbol.section, ()))):
        raise ReconError('invalid header probe sizes')
    data = obj.bytes(symbol.section, symbol.value, symbol.size)
    sizes = [int.from_bytes(data[i:i+4], 'little') for i in range(0, len(data), 4)]
    if not all(0 < size <= 1 << 24 for size in sizes):
        raise ReconError('unsupported header probe size')
    return dict(zip(names, sizes, strict=True))


def _compile(config, profile, path, inputs, names):
    if not _eligible(path) or path not in inputs or not all(map(_eligible, inputs)):
        raise ReconError('invalid header probe input')
    unit = '#include "'+path+'"\n'
    if names:
        unit += 'unsigned int '+SIZES+'[] = {'+', '.join('sizeof(::'+n+')' for n in names)+'};\n'
    sources = {'src/'+n: data for n, data in inputs.items()} | {UNIT: unit.encode()}
    spec = profile['spec']
    with calibration.workspace(config) as tmp:
        root, work = Path(tmp)/'tree', Path(tmp)/'output'
        work.mkdir()
        for name, data in sources.items():
            dest = build.tree_path(root, name)
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open('xb') as stream:
                stream.write(data)
        includes = [arg for name in spec['includes'] for arg in ('-I', '/checkout/'+name)]
        command = [spec['compiler'], *spec['options'], *includes, '-MD', '-MF', 'unit.d', '-MT',
                   'unit.o', '-c', '/checkout/'+UNIT, '-o', 'unit.o']
        result = build.compile_step(SimpleNamespace(root=root, kit_config=config), spec['kit'], command, work)
        if result.returncode:
            message = (result.stdout or result.stderr or '').strip()
            if result.returncode != 1 or not message or 'internal compiler error' in message:
                raise ReconError('header probe compiler unavailable or failed unexpectedly')
            return dict(status='failed', reason=message[:768])
        dependencies = build.dependency_hashes(root, build.dependencies((work/'unit.d').read_text()))
        used = {r['path'].removeprefix('/checkout/'): r['sha256']
                for r in dependencies.values() if r != 'kit'}
        if (not {UNIT, 'src/'+path} <= used.keys() or not used.keys() <= sources.keys()
                or any(sha256(sources[n]).hexdigest() != h for n, h in used.items())):
            raise ReconError('inconsistent header probe dependencies')
        obj = ELF.read(work/'unit.o')
        return dict(status='compiled', source_sha256=used.pop(UNIT), headers=used,
                    sizes=_sizes(obj, names), object_sha256=sha256(obj.data).hexdigest())


def probe(config, profile, name, inputs):
    names = _classes(inputs[name]) if not any(SIZES.encode() in data for data in inputs.values()) else []
    row = _compile(config, profile, name, inputs, names)
    if names and row['status'] == 'failed':
        row = dict(_compile(config, profile, name, inputs, []), size_failure=row['reason'])
    return row


def _report(profile, revision, probes, skipped, candidates):
    headers = {}
    for root, row in probes.items():
        if row['status'] == 'compiled':
            if (root not in row['headers'] or not re.fullmatch('[0-9a-f]{64}', row['object_sha256'])
                    or not re.fullmatch('[0-9a-f]{64}', row['source_sha256'])):
                raise ValueError('incomplete header observation')
            for name, sha in row['headers'].items():
                if (not name.startswith('src/') or not _eligible(name[4:])
                        or not re.fullmatch('[0-9a-f]{64}', sha) or headers.setdefault(name, sha) != sha):
                    raise ValueError('inconsistent header observation')
        elif row['status'] != 'failed':
            raise ValueError('unknown header probe status')
    summary = dict(candidates=candidates, skipped=len(skipped), attempted=len(probes),
                   compiled=sum(r['status'] == 'compiled' for r in probes.values()),
                   headers=len(headers), sizes=sum(len(r.get('sizes', {})) for r in probes.values()))
    return dict(version=1, scope=SCOPE, revision=revision, profile=digest(profile), headers=headers,
                probes=probes, skipped=skipped, summary=summary)


def _read(config, profile):
    try:
        path = auto_evidence._path(config, PATH)
        if path.stat().st_size > 32*1024*1024:
            return {}
        doc = auto.read(path)
        if doc.pop('checksum') != digest(doc):
            return {}
        expected = _report(profile, config.data['reference']['commit'], doc['probes'],
                           doc['skipped'], doc['summary']['candidates'])
        return doc if doc == expected else {}
    except (OSError, LookupError, AttributeError, ValueError, TypeError, RecursionError, ReconError):
        return {}


def observed(config, profile):
    """A scheduling hint only. Callers must also match their own dependency digests."""
    return _read(config, profile).get('headers', {})


def hints(config, profile, item, dependencies):
    """Only describe classes on the signature with the same measured include closure."""
    pins = {d['path']: d['sha256'] for d in dependencies.values() if d != 'kit'}
    results = {}
    for path, row in _read(config, profile).get('probes', {}).items():
        if (row['status'] != 'compiled' or '/checkout/'+path not in pins
                or any(pins.get('/checkout/'+name) != value for name, value in row['headers'].items())):
            continue
        sizes = row.get('sizes')
        if not isinstance(sizes, dict):
            continue
        for cls, size in sizes.items():
            if (not re.fullmatch(r'[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*', cls, re.ASCII)
                    or len(cls) > 160 or type(size) is not int or not 0 < size <= 1 << 24
                    or not re.search(r'(?<![\w:])'+re.escape(cls)+r'(?!\w)', item['prototype'])):
                continue
            if results.setdefault(cls, size) != size:
                results[cls] = None
    lines = [f'// sizeof({name}) = {size}' for name, size in sorted(results.items()) if size]
    if not lines:
        return ''
    return ('\n// Isolated compiler measurements of candidate declarations. Original sizes remain unproven.\n'
            +'\n'.join(lines[:6])+'\n')


def refresh(config, drafts, units):
    """Spend a bounded probe allowance only on the exact bytes requested by current owners."""
    demand = Counter((path, pin) for plan, _ in drafts.values()
                     for path, pin in plan['files'].items() if path.endswith(type_inventory.SUFFIXES))
    if not demand:
        return
    return run(config, compile=True, limit=min(8, units), workers=1, demand=demand)


def run(config, *, compile=False, limit=None, workers=2, demand=None):
    if not 1 <= workers <= 2 or limit is not None and limit < 1:
        raise ReconError('expected one or two probe workers and a positive limit')
    profile, pinned = _pins(config)
    revision, files = type_inventory.headers(config)
    stamp = digest([revision, profile, {name: sha256(value).hexdigest() for name, value in pinned.items()}])
    cached = getattr(config, '_header_candidates', None) if demand is not None else None
    if cached and cached[0] == stamp:
        drafts, closures, skipped = cached[1]
    else:
        drafts, closures, skipped = inventory(profile, files, pinned)
        if demand is not None:
            config._header_candidates = stamp, (drafts, closures, skipped)
    hashes = {n: sha256(data).hexdigest() for n, data in drafts.items()}
    inputs = {name: digest([1, name, {n: hashes[n] for n in members}])
              for name, members in closures.items()}
    earlier = _read(config, profile).get('probes', {})
    # Keep deterministic failures too, so a bounded resume cannot spend its
    # entire allowance repeating an unchanged set of ill-formed headers.
    probes = {key: row for key, row in earlier.items() if key.startswith('src/') and key[4:] in inputs
              and row.get('inputs') == inputs[key[4:]]
              and (row['status'] == 'failed' or
                   all(hashes.get(n[4:]) == sha for n, sha in row['headers'].items()))}

    def report():
        return _report(profile, revision, probes, skipped, len(closures))

    if not compile:
        return report()['summary']
    path = auto_evidence._path(config, PATH)
    fresh = [name for name in closures if 'src/'+name not in probes]
    if demand is None:
        fresh.sort(key=lambda n: (len(closures[n]), n))
    else:
        # Probe shared declarations first. A transitive observation can
        # supply a hash, but only a direct probe can measure class sizes.
        fresh = [n for n in fresh if demand.get(('src/'+n, hashes[n]))]
        fresh.sort(key=lambda n: (-demand['src/'+n, hashes[n]], len(closures[n]), n))
        if not fresh:
            doc = report()
            if earlier != probes:
                atomic_json(path, dict(doc, checksum=digest(doc)))
            return dict(doc['summary'], refreshed=0)
    width = min(workers, max(1, config.data.get('run', {}).get('compile_workers', 1)))
    if demand is None:
        print('Header candidates', len(closures), 'reused', len(probes), 'workers', width, flush=True)

    def check(name):
        row = probe(config, profile, name, {n: drafts[n] for n in closures[name]})
        return 'src/'+name, dict(row, inputs=inputs[name])

    def save():
        doc = report()
        atomic_json(path, dict(doc, checksum=digest(doc)))
        if demand is None:
            print('Header probes', doc['summary'], flush=True)

    # A supervisor owns its channels and concurrency limits for the whole run.
    channels = remote.pool(config, width) if demand is None else nullcontext()
    with channels, ThreadPoolExecutor(max_workers=min(workers, remote.connections(config, width))) as pool:
        if build.kit_identity(config, profile['kit']) != profile['identity']:
            raise ReconError('header probe compiler identity differs')
        selected = fresh[:limit]
        for start in range(0, len(selected), 16):
            for name, row in pool.map(check, selected[start:start+16]):
                probes[name] = row
            save()
        if not selected:
            save()
    summary = report()['summary']
    if demand is not None:
        summary['refreshed'] = len(selected)
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compile', action='store_true')
    parser.add_argument('--limit', type=int)
    parser.add_argument('--workers', type=int, default=2)
    args = parser.parse_args()
    try:
        print(json.dumps(run(Config('.'), **vars(args)), sort_keys=True))
    except (ReconError, OSError, ValueError, Unusable) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
