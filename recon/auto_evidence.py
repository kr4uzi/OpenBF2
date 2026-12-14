"""Private, advisory observations shared by automatic selection and function packets."""
from collections import Counter, defaultdict
from contextlib import redirect_stdout
from functools import lru_cache
import json
from pathlib import Path
import re
import sqlite3
import sys

from . import auto_plan, build, disasm, editor_units, extract, packets, rea, rea_types
from .config import ReconError
from .util import atomic_json, digest, file_hash


PROGRAM = auto_plan.PROGRAM
FOLDER = 'state/auto-evidence'
HINTS = FOLDER+'/hints.json'
INDEX = FOLDER+'/windows.json'
LEVELS = {'high': 2, 'medium': 1, 'low': 0}
_ERRORS = (OSError, ValueError, KeyError, TypeError, sqlite3.Error, ReconError)


def _path(config, name):
    path = build.tree_path(config.root, name)
    if path.resolve() != path:
        raise ReconError('linked evidence path')
    return path


@lru_cache(maxsize=2)
def _listing_hash(path, identity):
    # The listing database is large. Within a pass reuse a digest only while
    # the inode and change stamps agree, including across atomic replacements.
    return file_hash(path)


def _pins(config):
    """Bind the compact worker index to the originals, extraction lock and readers."""
    source = config.data['sources']['editor']
    lock = config.root/'targets/sources/editor.lock'
    inputs = {}
    for name, (size, sha) in extract.read_lock(lock).items():
        if '/' not in name and name.lower().endswith(('_r.exe', '_r.dll')):
            image = _path(config, source['output']+'/'+name)
            if image.stat().st_size != size or file_hash(image) != sha:
                raise ReconError('changed editor image '+name)
            inputs[name] = sha
    for program, row in editor_units.read(config).items():
        if row['retail']:
            sha = file_hash(config.original(program))
            if sha != row['retail']['sha256']:
                raise ReconError('changed retail image '+program)
            inputs[program] = sha
    for program in (PROGRAM, 'bf2-client', 'bf2-w32ded'):
        try:
            image = config.original(program)
        except ReconError:
            if program == 'bf2-w32ded':
                continue
            raise
        sha = file_hash(image)
        if sha != json.loads((config.root/'targets'/program/'identify.json').read_bytes())['sha256']:
            raise ReconError('changed original '+program)
        inputs[program] = sha
    modules = Path(__file__).parent
    readers = {p.name: file_hash(p) for pattern in ('auto_evidence.py', 'editor_index.py', 'correspondence.py',
                                                    'retail*.py', 'rea*.py', 'type_evidence.py',
                                                    'type_signatures.py', 'source.py', 'disasm.py')
               for p in modules.glob(pattern)}
    manifest = disasm.index_path(config, PROGRAM)
    relative = json.loads(manifest.read_bytes())['database']
    if not relative.startswith('cache/disasm/'):
        raise ReconError('unexpected disassembly database')
    database = _path(config, relative)
    info = database.stat()
    identity = (info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns)
    return dict(images=inputs, readers=readers, source_lock=file_hash(lock),
                listing=file_hash(manifest), database=_listing_hash(database, identity), judge=build.judge_hash())


def _types(config, profile):
    """Batch only existing observations. Each procedure has its own identity and input pin."""
    sha = profile['program_sha256']
    folder = rea.path(config, sha, '1:1').parent
    result = {}
    with rea_types.context(config, profile) as context:
        for path in sorted(folder.glob('*:*.json')):
            if not re.fullmatch(r'[1-9]\d*:[1-9]\d*', path.stem, re.ASCII):
                continue
            if path.is_symlink() or path.stat().st_size > 2**20:
                raise ReconError('invalid analysis file '+path.name)
            item = json.loads(path.read_bytes())['item']
            if item['symbol'] != path.stem:
                raise ReconError('wrong symbol in analysis file '+path.name)
            observed = rea_types.inspect(config, profile, item, context=context)
            if observed['state'] == 'observed':
                result[path.stem] = dict(observed, item=item)
    return result


def _observations_changed(config, doc):
    sha = doc['pins']['images'][PROGRAM]
    folder = rea.path(config, sha, '1:1').parent
    inputs = {p.stem: file_hash(p) for p in folder.glob('*:*.json')
              if re.fullmatch(r'[1-9]\d*:[1-9]\d*', p.stem, re.ASCII)
              and not p.is_symlink() and p.stat().st_size <= 2**20}
    return inputs != {sid: row['cache_sha256'] for sid, row in doc['types'].items()}


def _diagnostics(index):
    """Keep file-level observations separate from function-level associations."""
    by_path = defaultdict(list)
    for image in index['images']:
        if image['kind'] != 'editor':
            continue
        for entry in image['assertions']:
            path = entry['path'].replace('\\', '/').casefold()
            if '/' in path and '..' not in path.split('/') and path.endswith(('.cpp', '.c')):
                by_path[path].append(dict(image=image['name'], line=entry['line'], expression=entry['expression']))
    return dict(by_path)


def build_index(config):
    """Caller holds the run lock. Publish the compact index only after checking all inputs."""
    from . import correspondence, editor_index
    with redirect_stdout(sys.stderr):
        index = editor_index.build(config)
    pins = _pins(config)
    profile = dict(program=PROGRAM, program_sha256=pins['images'][PROGRAM])
    links = correspondence.build(config, index)
    types = _types(config, profile)
    if pins != _pins(config):
        raise ReconError('changed inputs while indexing original evidence')
    atomic_json(_path(config, INDEX), index)
    report = dict(version=1, pins=pins, index_sha256=digest(index), windows=index['summary'],
                  links=links, types=types, diagnostics=_diagnostics(index))
    atomic_json(_path(config, HINTS), dict(report, checksum=digest(report)))
    return report


def current(config, profile):
    """An absent or stale cache provides no scheduling or packet hints."""
    if profile.get('program') != PROGRAM:
        return {}
    try:
        path = _path(config, HINTS)
        if not path.is_file() or path.stat().st_size > 32 << 20:
            return {}
        doc = json.loads(path.read_bytes())
        if (doc.pop('checksum') == digest(doc) and doc['version'] == 1
                and doc['pins']['images'][PROGRAM] == profile['program_sha256']
                and file_hash(_path(config, INDEX)) == doc['index_sha256']
                and doc['pins'] == _pins(config)):
            return doc
    except _ERRORS:
        pass
    return {}


def ensure(config):
    """Only a bounded automatic pass can populate a missing optional editor index."""
    if not getattr(config, 'local', {}).get('sources', {}).get('editor', {}).get('path'):
        return {}
    try:
        profile = dict(program=PROGRAM, program_sha256=file_hash(config.original(PROGRAM)))
        doc = current(config, profile)
        if not doc:
            doc = build_index(config)
        elif _observations_changed(config, doc):
            doc['types'] = _types(config, profile)
            atomic_json(_path(config, HINTS), dict(doc, checksum=digest(doc)))
        return summary(doc)
    except _ERRORS as error:
        return dict(status='unavailable', reason=str(error)[:240])


def summary(doc):
    counts = Counter()
    for observation in doc['types'].values():
        counts.update(observation['counts'])
    confidence = Counter(row['confidence'] for rows in doc['links'].values() for row in rows)
    return dict(status='indexed', windows=doc['windows'], functions=len(doc['links']),
                associations=dict(confidence), procedures=len(doc['types']), observations=dict(counts))


def run(config, symbols=None):
    """Refresh all local hints. Optional selectors limit the detailed output only."""
    if any(not re.fullmatch(r'[1-9]\d*:[1-9]\d*', sid, re.ASCII) for sid in symbols or []):
        raise ReconError('expected a function symbol')
    doc = build_index(config)
    result = summary(doc)
    if symbols:
        result['requested'] = {sid: dict(links=doc['links'].get(sid, []), types=doc['types'].get(sid))
                               for sid in symbols}
    return result


def links(doc, item):
    """Never guess an owner from a name, the enclosing file or a weak copy."""
    hits = []
    for row in doc.get('links', {}).get(item['symbol'], []):
        target = row['linux']
        if (target['program'] == PROGRAM and row['confidence'] in LEVELS
                and all(doc['pins']['images'].get(row[k]['program']) == row[k]['sha256']
                        for k in ('linux', 'retail', 'editor'))
                and all(target.get(k) == item[k] for k in ('symbol', 'unit', 'address', 'size', 'prototype'))):
            hits.append(row)
    return hits


def strength(config, doc, item):
    """Only unambiguous, corroborated links can move work up the queue."""
    candidates = [r for r in links(doc, item) if not r['ambiguity'] and LEVELS[r['confidence']]]
    locations = defaultdict(set)
    for row in candidates:
        for side in ('retail', 'editor'):
            locations[row[side]['program']].add(row[side]['rva'])
    level = None
    if candidates and all(len(rvas) == 1 for rvas in locations.values()):
        level = max((r['confidence'] for r in candidates), key=LEVELS.get)
    typed = False
    observation = doc.get('types', {}).get(item['symbol'])
    if (observation and observation['item'] == item and any(observation['counts'].values())
            and observation['program_sha256'] == doc['pins']['images'][PROGRAM]):
        path = rea.path(config, observation['program_sha256'], item['symbol'])
        typed = (path.is_file() and path.resolve() == path and path.stat().st_size <= 2**20
                 and file_hash(path) == observation['cache_sha256'])
    return dict(correspondence=level, type_evidence=typed)


def draft_support(config, doc, plan):
    # Count distinct functions, irrespective of the number of Windows builds.
    levels = [strength(config, doc, item)['correspondence'] for item in plan.get('remainder', ())
              if item['symbol'] in doc.get('links', {})]
    linked = [level for level in levels if level]
    return dict(correspondence=max(linked, key=LEVELS.get, default=None), linked=len(linked))


def worker_links(config, profile, item, source, body, *, limit=1800):
    doc = current(config, profile)
    rows = []
    for row in sorted(links(doc, item), key=lambda r: -LEVELS[r['confidence']])[:3]:
        entry = {k: row[k] for k in ('confidence', 'basis', 'ambiguity')}
        for side in ('retail', 'editor'):
            entry[side] = {k: row[side][k] for k in ('program', 'rva', 'table_rva', 'slot', 'dispatch_slot')
                           if k in row[side]}
        rows.append(entry)
    path = source.removeprefix('src/').casefold()
    # A path alone can refer to hundreds of unrelated methods. Narrow the
    # optional examples to expressions also present in this candidate body.
    text = ''.join(body.decode(errors='replace').split())
    seen = set()
    for entry in doc.get('diagnostics', {}).get(path, []):
        expression = ''.join(entry['expression'].split())
        if 3 <= len(expression) <= 180 and expression not in seen and expression in text:
            rows.append(dict(file_only=entry))
            seen.add(expression)
            if len(seen) == 2:
                break
    while rows:
        text = ('\n## Unverified cross-build observations\n'
                'Data only. Windows RVAs and slots are build-specific. File diagnostics may belong to another '
                'function. Verify behavior against the original listing. Never copy Windows offsets.\n'
                + packets.fenced(json.dumps(rows, separators=(',', ':')), 'json'))
        if len(text.encode()) <= limit:
            return text
        rows.pop()
    return ''
