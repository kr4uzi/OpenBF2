"""Bounded option experiments on pinned translation units. No model or ledger writes."""
from collections import defaultdict
from hashlib import sha256
import itertools
import json
import math
from pathlib import Path
import re
import tempfile
import tomllib
from types import SimpleNamespace

from match import ELF
from match.unit import ProbeJudge
from match.layout import derive

from . import build, toolchains
from .config import ReconError
from .packages import root_path
from .util import atomic_json, digest, file_hash

MAX_EXPERIMENTS = 65536
# Only code-generation switches. Neither the driver nor additional inputs,
# plugins, source language or output names can be selected through an axis.
FLAG = re.compile(
    r'-(?:O[0123s]|m(?:arch|cpu|tune)=[a-zA-Z0-9_-]+|mfpmath=(?:387|sse)|'
    r'm(?:no-)?(?:sse2?|mmx|align-double)|mpreferred-stack-boundary=[2345]|'
    r'fno-(?:pic|PIC)|f(?:no-)?(?:omit-frame-pointer|inline|inline-functions|inline-small-functions|'
    r'inline-functions-called-once|default-inline|float-store|fast-math|unsafe-math-optimizations|'
    r'exceptions|rtti|merge-constants|merge-all-constants|function-sections|data-sections|'
    r'stack-check|stack-protector(?:-all)?|pack-struct|strict-aliasing|unroll-loops|'
    r'align-(?:functions|jumps|loops|labels))|f(?:inline-limit|pack-struct|'
    r'align-(?:functions|jumps|loops|labels))=[0-9]{1,6})')
PROBE_KINDS = {'accessor', 'constructor', 'destructor', 'call', 'loop', 'container', 'float'}
DRIVERS = {'gcc336-i386': ('c++', 'g++-3.3'), 'gcc424-i386': ('c', 'gcc-4.2')}


def require(condition, message):
    if not condition:
        raise ReconError('flagsearch: '+message)


def fields(row, required, optional=()):
    require(isinstance(row, dict), 'expected an object')
    missing = set(required.split()) - row.keys()
    unknown = row.keys() - set(required.split()) - set(optional)
    require(not missing, 'missing fields '+', '.join(sorted(missing)))
    require(not unknown, 'unexpected fields '+', '.join(sorted(unknown)))


def text(value):
    return isinstance(value, str) and value.strip() and '\0' not in value


def strings(items):
    return isinstance(items, list) and all(map(text, items))


def flags(items):
    require(strings(items), 'options must be arrays of flags')
    for item in items:
        require(FLAG.fullmatch(item), 'unsupported non-PIC option '+item)


def settings(config, row):
    flags(row['options'])
    require(strings(row['macros']) and all(re.fullmatch(r'[a-zA-Z_]\w*(?:=[\w.+/-]+)?', m)
                                           for m in row['macros']), 'invalid macro')
    require(strings(row['includes']), 'invalid include paths')
    for name in row['includes']:
        build.tree_path(config.root, name)


def declaration(config, path):
    def unique(pairs):
        row = dict(pairs)
        require(len(row) == len(pairs), 'duplicate manifest field')
        return row
    doc = json.loads(config.path(path).read_text(encoding='utf-8'), object_pairs_hook=unique)
    fields(doc, 'version program program_sha256 kit language options macros includes axes pins units probes',
           ('library', 'override'))
    require(type(doc['version']) is int and doc['version'] == 1 and text(doc['program']) and text(doc['kit']) and
            doc['language'] in ('c', 'c++') and text(doc['program_sha256']) and
            re.fullmatch('[a-f0-9]{64}', doc['program_sha256']), 'invalid version, scope or original digest')
    settings(config, doc)
    require(isinstance(doc['axes'], dict), 'expected axes by name')
    axes = []
    for name, choices in sorted(doc['axes'].items()):
        require(text(name) and isinstance(choices, list) and choices, 'empty search axis')
        for option in choices:
            flags(option)
        axes.append(choices)
    require(math.prod(map(len, axes)) <= MAX_EXPERIMENTS, 'option product exceeds bound')
    require(isinstance(doc['pins'], dict) and isinstance(doc['units'], dict) and
            isinstance(doc['probes'], list), 'invalid corpus declaration')
    for name, pin in doc['pins'].items():
        build.tree_path(config.root, name)
        require(text(pin) and re.fullmatch('[a-f0-9]{64}', pin), 'invalid pin for '+name)
    for source in doc['units'].values():
        require(text(source) and source in doc['pins'], 'each translation unit needs a source pin')
    if 'override' in doc:
        override = doc['override']
        fields(override, 'unit source evidence')
        require(all(map(text, override.values())), 'override requires a source and rationale')
        build.tree_path(config.root, override['source'])
    if 'library' in doc:
        lib = doc['library']
        fields(lib, 'name identity version coverage files functions evidence patches assumptions explanations',
               ('settings', 'assignments'))
        require(all(text(lib[k]) for k in ('name', 'version', 'evidence', 'assumptions')) and
                lib['identity'] in ('confirmed', 'uncertain') and lib['coverage'] in ('whole', 'subset')
                and strings(lib['files']) and lib['files'] and type(lib['functions']) is int
                and lib['functions'] > 0, 'invalid library declaration')
        require(strings(lib['patches']) and set(lib['patches']) <= doc['pins'].keys(), 'untracked patch')
        require(isinstance(lib['explanations'], dict) and all(map(text, lib['explanations'].values())),
                'residual explanations require symbol ids and reasons')
        if 'settings' in lib:
            fields(lib['settings'], 'options macros includes')
            settings(config, lib['settings'])
        require(isinstance(lib.get('assignments', {}), dict), 'invalid library assignments')
        for claim in lib.get('assignments', {}).values():
            fields(claim, 'unit evidence')
            require(all(map(text, claim.values())), 'assignment requires evidence')
    for probe in doc['probes']:
        fields(probe, 'unit symbol kind evidence')
        require(all(map(text, probe.values())) and probe['kind'] in PROBE_KINDS, 'invalid probe')
    return doc, axes


def language(name):
    if name.endswith(('.c', '.cpp', '.cc', '.cxx', '.C')):
        return build.language(name)
    return None


def records_for(program, doc):
    records = {build.record_key(s): s.name for s in program.symtab if s.kind == 4}
    for unit, path in doc['units'].items():
        require(records.get(unit) == Path(path).name and language(path) == doc['language'],
                'source spelling or language does not fit file record '+unit)
    if 'override' in doc:
        override = doc['override']
        require(records.get(override['unit']) == Path(override['source']).name and
                language(override['source']) == doc['language'], 'override does not fit file record')
    return records


def corpus(program, doc, records):
    """Freeze original symbol identities before building any option combination."""
    lib = doc.get('library', {})
    names = set(lib.get('files', []))
    require(names <= set(records.values()), 'component absent or missing declared file records')
    units = {u for u, name in records.items() if name in names}
    probes = {p['symbol']: p for p in doc['probes']}
    require(len(probes) == len(doc['probes']), 'repeated probe')
    claims = lib.get('assignments', {})
    library, dice = {}, {}
    if not names and not probes:
        return library, dice, units
    rows, _, _ = derive(program)
    for r in rows:
        table = r['symbol_table']
        sid = f"{table}:{r['symbol_index']}"
        index = r['emitted_index'] if r['binding'] == 'weak' else r['unit_index']
        owner = f'{table}:{index}' if index != '' else None
        choices = {f"{x['table']}:{x['index']}" for x in json.loads(r['unit_candidates'] or '[]')}
        entry = dict(symbol=sid, name=r['name'], address=r['address'], size=r['size'],
                     section=r['section'], binding=r['binding'])
        if sid in claims:
            unit = claims[sid]['unit']
            require(not owner and unit in units and (not choices or unit in choices),
                    'assignment contradicts ownership '+sid)
            owner = unit
        if not owner and len(choices) == 1:
            owner = next(iter(choices))
        if owner in units or (not owner and choices & units):
            library[sid] = dict(entry, unit=owner)
        if sid in probes:
            unit = probes[sid]['unit']
            require(sid not in library and unit not in units and unit in doc['units'] and
                    (owner == unit if owner else not choices or unit in choices),
                    'probe has missing source or conflicting ownership '+sid)
            dice[sid] = dict(entry, unit=owner, kind=probes[sid]['kind'])
    require(probes.keys() == dice.keys(), 'missing probe symbol')
    require(set(claims) <= {f"{r['symbol_table']}:{r['symbol_index']}" for r in rows},
            'assignment for unknown function')
    require(not {p['address'] for p in dice.values()} & {p['address'] for p in library.values()},
            'library and probe aliases overlap')
    require(set(lib.get('explanations', {})) <= library.keys(), 'explanation outside library')
    require(set(doc['units']) <= units | {p['unit'] for p in probes.values()}, 'unused input unit')
    return library, dice, units


def unique_bytes(ranges):
    covered, end = 0, 0
    for start, size in sorted(ranges):
        covered += max(0, start + size - max(start, end))
        end = max(end, start + size)
    return covered


def compare(row, judge):
    if not row['size']:
        return dict(state='ineligible', reason='zero-sized original')
    if not row['unit']:
        return dict(state='ambiguous', reason='unresolved file ownership')
    if judge is None:
        return dict(state='unverified', reason='no object for unit '+row['unit'])
    result = judge.compare(row['name'])
    original = result.get('original')
    if original:
        if f"{original['table']}:{original['index']}" != row['symbol']:
            return dict(state='ambiguous', reason='judge resolved another original symbol')
        symbols = judge.candidate.functions[row['name']]
        if len(symbols) != 1 or {0: 'local', 1: 'global', 2: 'weak'}.get(symbols[0].binding) != row['binding']:
            return dict(state='ambiguous', reason='repeated definition or binding mismatch')
    return result


def score(entries, program, objects):
    # A Judge indexes the entire linked program. Retain one at a time.
    by_unit, sizes, details = defaultdict(list), {}, {}
    different = set()
    for row in entries.values():
        by_unit[row['unit']].append(row)
    for unit, rows in by_unit.items():
        judge = ProbeJudge(program, objects[unit], file_record=int(unit.split(':')[1])) if unit in objects else None
        for row in rows:
            result = compare(row, judge)
            details[row['symbol']] = result
            if row['size']:
                address = row['address']
                sizes[address] = max(sizes.get(address, 0), row['size'])
                if result['state'] != 'exact':
                    different.add(address)
    exact = [(a, s) for a, s in sizes.items() if a not in different]
    return dict(symbols=len(entries), eligible=len(sizes), exact=len(exact),
                code_bytes=unique_bytes(sizes.items()), exact_bytes=unique_bytes(exact)), details


def gates(search, objects):
    doc, dice = search.doc, search.dice
    known, checks = score(search.library, search.program, objects)
    probes, probe_checks = score(dice, search.program, objects)
    lib = doc.get('library', {})
    residuals = {sid: row for sid, row in checks.items() if row['state'] not in ('exact', 'ineligible')}
    explained = all(row['state'] == 'different' and row['data'] == 'verified'
                    and all(f['state'] == 'different' for f in row['differing_relocations'])
                    and all(f['state'] != 'unresolved' for data in row['data_ranges']
                            for f in data.get('relocation_fields', []))
                    and sid in lib['explanations']
                    for sid, row in residuals.items())
    known.update(identity=lib.get('identity'), coverage=lib.get('coverage'), explained=explained,
                 expected=lib.get('functions'), missing_units=sorted(search.units - objects.keys()))
    known['passed'] = (known['identity'] == 'confirmed' and known['coverage'] == 'whole'
                       and not known['missing_units'] and known['eligible'] == known['expected'] and explained
                       and 100 * known['exact'] >= 95 * known['eligible'])
    kinds = {p['kind'] for p in dice.values()}
    # At least one call must exercise the judge's callee checks. Merely
    # labelling twelve accessors with different categories is insufficient.
    linked_call = any(p['kind'] == 'call' and any(
        r['kind'] == 'R_386_PC32' and r['state'] == 'equal'
        for r in probe_checks[sid].get('relocation_fields', [])) for sid, p in dice.items())
    diverse = (linked_call and any(p['size'] > 16 for p in dice.values())
               and {'accessor', 'call', 'float'} <= kinds and bool(kinds & {'loop', 'container'})
               and (doc['language'] == 'c' or {'constructor', 'destructor'} <= kinds))
    scoped = 'override' not in doc or any(p['unit'] == doc['override']['unit'] for p in dice.values())
    probes.update(diverse=diverse, scoped=scoped, passed=diverse and scoped and
                  probes['symbols'] == probes['eligible'] == probes['exact'] == 12)
    return dict(library=known, probes=probes), {**checks, **probe_checks}


def stamped(image, stamp):
    return any(stamp.encode() in image.bytes(i, 0, s.size).split(b'\0')
               for i, s in enumerate(image.sections) if s.name == '.comment')


def toolchain(config, doc, program):
    from . import remote
    kit = doc['kit']
    require(kit in DRIVERS, 'kit requires a supported Linux ia32 driver')
    source = config.root/'toolchains'/kit
    expected = tomllib.loads((source/'expect.toml').read_text())
    require(doc['language'] == expected.get('language') and
            (doc['language'], expected.get('compiler')) == DRIVERS[kit], 'language or driver does not match kit')
    require(text(expected.get('comment')) and stamped(program, expected['comment']),
            'expected compiler stamp missing from original')
    driver = expected['compiler']
    identity = build.kit_identity(config, kit)
    if remote.enabled(config):
        observed = remote.run(config, kit, [driver, '--version'])
        driver_hash = identity['compiler_sha256']
    else:
        observed = toolchains.run(config, kit, [driver, '--version'], checkout=False, capture=True)
        root = config.root/'cache/toolchains'/kit/'rootfs'
        driver_hash = file_hash(root_path(root, 'usr/bin/'+driver))
    require(observed.returncode in expected.get('compiler_exits', [0]) and
            observed.stdout.splitlines()[:1] == [expected.get('compiler_version')], 'compiler version mismatch')
    return dict(identity=identity, compiler=driver, compiler_version=expected['compiler_version'],
                comment=expected['comment'],
                compiler_sha256=driver_hash,
                lock_sha256=file_hash(source/'lock'), expect_sha256=file_hash(source/'expect.toml'))


def prepare(config, doc, axes):
    path = config.original(doc['program'])
    require(file_hash(path) == doc['program_sha256'], 'original SHA-256 mismatch')
    with path.open('rb') as stream:
        require(stream.read(2) != b'MZ', 'PE/COFF comparison is unsupported')
    program = ELF.read(path)
    require(sha256(program.data).hexdigest() == doc['program_sha256'], 'original changed')
    require(program.kind == 2 and len({s.table for s in program.symtab}) == 1,
            'requires a non-PIC ia32 executable with one .symtab')
    records = records_for(program, doc)
    library, dice, units = corpus(program, doc, records)
    inputs = dict(manifest=doc, judge_sha256=build.judge_hash(),
                  calibration_sha256=file_hash(__file__), build_sha256=file_hash(build.__file__),
                  corpus=dict(library=library, probes=dice), **toolchain(config, doc, program))
    fingerprint = digest(inputs)
    folder = config.root/'state/calibration'/fingerprint
    return SimpleNamespace(config=config, doc=doc, program=program, records=records, library=library,
                           dice=dice, units=units, inputs=inputs, folder=folder, fingerprint=fingerprint,
                           choices=itertools.product(*axes), total=math.prod(map(len, axes)))


def snapshot(search, root):
    for name, expected in search.doc['pins'].items():
        source = build.tree_path(search.config.root, name)
        require(source.is_file(), 'missing input '+name)
        data = source.read_bytes()
        require(sha256(data).hexdigest() == expected, 'changed input '+name)
        target = build.tree_path(root, name)
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open('xb') as stream:
            stream.write(data)


def workspace(config):
    # Keep every bind mount under the checkout shared with the Linux host.
    parent = config.root/'cache/work'
    parent.mkdir(parents=True, exist_ok=True)
    return tempfile.TemporaryDirectory(prefix='calibration-', dir=parent)


def spec(search, settings, choice=()):
    flags = settings['options'] + list(itertools.chain.from_iterable(choice))
    return dict(kit=search.doc['kit'], compiler=search.inputs['compiler'],
                options=flags+['-D'+m for m in settings['macros']], includes=settings['includes'])


def measure(search, work, option):
    doc = search.doc
    library = doc.get('library', {})
    specs = {'profile': option}
    if 'settings' in library:
        specs['library'] = spec(search, library['settings'])
    units = {u: dict(kind='source', source=p, name=search.records[u],
                     option_set='library' if 'library' in specs and u in search.units else 'profile')
             for u, p in doc['units'].items()}
    description = work/'build.json'
    atomic_json(description, dict(version=1, defaults={}, option_sets=specs, units=units))
    config = search.config
    isolated = SimpleNamespace(root=work/'tree', kit_config=config, original=config.original)
    manifest = build.build(isolated, doc['program'], units=tuple(units), description=description,
                           manifest=work/'manifest.json', cache=config.root/'cache/calibration'/search.fingerprint)
    require(manifest['program_sha256'] == doc['program_sha256'], 'original changed during compilation')
    objects, builds = {}, {}
    for row in manifest['units']:
        unit = row['unit']
        item = dict(source='/checkout/'+units[unit]['source'], identity=row['identity'],
                    dependencies=row.get('dependencies', {}), sha256=row['sha256'])
        builds[unit] = item
        if row['status'] not in ('built', 'cached'):
            item['failure'] = row.get('reason', row['status'])
            if row.get('log'):
                with Path(row['log']).open('rb') as stream:
                    item['diagnostics'] = stream.read(16384).decode('utf-8', 'replace')
            continue
        obj = ELF.read(row['object'])
        require(sha256(obj.data).hexdigest() == row['sha256'], 'object digest mismatch')
        require(row['identity'] == dict(search.inputs['identity'], options=specs[units[unit]['option_set']]),
                'build identity changed')
        if not stamped(obj, search.inputs['comment']):
            item['failure'] = 'compiler stamp missing from object'
            continue
        objects[unit] = obj
    scores, checks = gates(search, objects)
    passed = scores['library']['passed'] and scores['probes']['passed']
    status = 'blocked' if len(objects) != len(units) else 'validated' if passed else 'measured'
    return dict(spec=option, status=status, scores=scores, builds=builds, checks=checks)


def evidence(search, experiment):
    path = search.folder/(experiment+'.json')
    if path.is_file():
        saved = json.loads(path.read_text())
        require(isinstance(saved, dict) and 'result' in saved and
                saved.get('fingerprint') == digest([search.fingerprint, experiment, saved['result']]),
                'corrupt experiment evidence '+experiment)
        return saved['result']
    return None


def flagsearch(config, path, limit):
    """The bound counts new option combinations, including failed compiles."""
    require(type(limit) is int and 1 <= limit <= MAX_EXPERIMENTS, 'explicit positive limit required')
    doc, axes = declaration(config, path)
    summary = dict(status='blocked', completed=0, total=math.prod(map(len, axes)), experiments={})
    try:
        search = prepare(config, doc, axes)
        require(doc['units'] and (search.library or search.dice), 'missing pinned calibration corpus')
        summary['evidence'] = str(search.folder.relative_to(config.root))
        with workspace(config) as temp:
            work = Path(temp)
            snapshot(search, work/'tree')
            atomic_json(search.folder/'inputs.json', search.inputs)
            for number, choice in enumerate(search.choices, 1):
                experiment = str(number)
                result = evidence(search, experiment)
                if result is None:
                    if not limit:
                        break
                    limit -= 1
                    result = measure(search, work, spec(search, doc, choice))
                    atomic_json(search.folder/(experiment+'.json'), dict(
                        fingerprint=digest([search.fingerprint, experiment, result]), result=result))
                entry = dict(status=result['status'], spec=result['spec'], scores=result['scores'])
                entry['failures'] = {u: b['failure'] for u, b in result['builds'].items() if 'failure' in b}
                summary['experiments'][experiment] = entry
                summary['completed'] += 1
        states = {e['status'] for e in summary['experiments'].values()}
        summary['status'] = next(s for s in ('validated', 'measured', 'blocked') if s in states)
    except (OSError, ReconError, ValueError) as error:
        summary['reason'] = str(error)
    return summary


def select(config, path, experiment, unit, *, pilot=False):
    """Resolve one exact scope. A saved verdict alone never authorizes production."""
    doc, axes = declaration(config, path)
    search = prepare(config, doc, axes)
    require(unit in search.records and language(search.records[unit]) == doc['language'],
            'worker unit is outside profile language or program')
    override = doc.get('override')
    require(not override or unit == override['unit'], 'unit outside override scope')
    require(unit not in search.units, 'library units are outside the DICE profile')
    require(isinstance(experiment, str) and re.fullmatch('[1-9][0-9]{0,4}', experiment)
            and int(experiment) <= search.total, 'unknown experiment')
    choice = next(itertools.islice(search.choices, int(experiment)-1, None))
    option = spec(search, doc, choice)
    saved = evidence(search, experiment)
    require(pilot or saved and saved['status'] == 'validated', 'validated profile required for production')
    status = 'candidate'
    with workspace(config) as temp:
        work = Path(temp)
        snapshot(search, work/'tree')
        if saved:
            require(saved['status'] != 'blocked', 'blocked profile')
            fresh = measure(search, work, option)
            require(saved == fresh, 'stale profile evidence')
            status = fresh['status']
    return dict(program=doc['program'], program_sha256=doc['program_sha256'], kit=doc['kit'],
                language=doc['language'], unit_name=search.records[unit], override=override,
                experiment=experiment, spec=option, status=status, pins=doc['pins'],
                fingerprint=digest([search.fingerprint, experiment, option, saved]),
                **{k: search.inputs[k] for k in ('identity', 'compiler_sha256', 'judge_sha256', 'lock_sha256')})
