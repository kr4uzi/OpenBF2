"""A registered, bounded Linux game study, independent of the earlier v2 receipts."""
from copy import copy
from hashlib import sha256
from types import SimpleNamespace

from match.layout import derive
from . import build, calibration, profiles, type_inventory
from .calibration import require
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, dumps, file_hash


PATH = 'targets/bf2-linux-ia32/extended.json'
ROOT = 'cache/calibration-inputs/extended/'
REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
UNITS = {'33:4544': 'IO/Console/LocalConsole.cpp',
         '33:4631': 'IO/Network/ProtocolLayer/NetServerThread.cpp'}
CHECKS = {
    '33:4544': {'destructor': [12214, 61111, 59090], 'accessor': [37981, 45270, 29977], 'call': [63197]},
    '33:4631': {'constructor': [20583, 11493], 'destructor': [17693, 37408, 15201]},
}
OMITTED = {
    '33:4544': {46346: 'local result string', 34449: 'line loop and local result string',
                25066: 'line loop and local result string', 27984: 'completion loops'},
    '33:4631': {37139: 'receive loop and local socket vector'},
}
RULE = ('All attributed strong wrapper methods without a local owning string, local container or iteration '
        'loop. Keep distinct ABI lifetime entries, connection state queries and the borrowed-output parser '
        'forwarder. Compile both complete translation units. Test only the winner. Require every probe.')
SETTINGS = ((), ('-msse', '-mfpmath=387'), ('-msse2', '-mfpmath=387'))


def _adapt(text):
    """Compile the complete interface and worker implementations as Linux C++98."""
    edits = (
        ('#if defined(_MSC_VER)\n        return _stricmp(a, b) < 0;\n#else\n'
         '        return strcasecmp(a, b) < 0;\n#endif', '        return strcasecmp(a, b) < 0;'),
        (' override;', ';'), (' = default;', ' {}'), ('std::string>>', 'std::string> >'),
        ('enum AccessType : int;', '#ifndef EXTENDED_ACCESS_TYPE\n#define EXTENDED_ACCESS_TYPE\n'
         'enum AccessType { AccessNone = 0, AccessMask = 7 };\n#endif'),
        ('enum PResult : int', 'enum PResult'),
        ('auto it = lines.begin()', 'std::list<std::string>::const_iterator it = lines.begin()'),
        ('const auto status =', 'const ResultType status ='),
        ('const auto* objects =', 'const std::vector<Object*>* objects ='),
        ('auto it = objects->begin()', 'std::vector<Object*>::const_iterator it = objects->begin()'),
        ('auto it = results.begin()', 'std::list<std::string>::iterator it = results.begin()'),
        ('#include <cstdint>', '#include <stdint.h>'), ('std::uintptr_t', 'uintptr_t'),
        ('#if !defined(_WIN32)\n#include <atomic>\n#endif', ''),
        # The pinned port labels this atomic field as a later POSIX choice.
        # Use the original Boolean declaration for layout. The loop is excluded.
        ('std::atomic<bool> m_shuttingDown;', 'bool m_shuttingDown;'),
        ('static_assert(sizeof(ConnectionStatus) == 0x1C, "ConnectionStatus telemetry layout");',
         'typedef char CheckConnectionStatus[(sizeof(ConnectionStatus) == 0x1C) ? 1 : -1];'),
    )
    for old, new in edits:
        text = text.replace(old, new)
    return text


def _bytes(data):
    return sha256(data).hexdigest()


def _materials(config):
    parent = profiles.plan(config.root/profiles._AUTO_PLAN)
    require(parent, 'missing earlier automatic plan')
    first, last = (profiles.component(config, parent[k])[0] for k in ('discovery', 'holdout'))
    profiles._registration(config, parent, first, last, config.root/profiles._AUTO_PLAN)
    old = first['pins'] | last['pins']
    prefix = profiles.AUTO_ROOT+'/'
    require(all(k.startswith(prefix) for k in old) and first['includes'] == last['includes'] == [prefix[:-1]],
            'unexpected earlier input path')
    files = {}
    for name, pin in old.items():
        data = build.tree_path(config.root, name).read_bytes()
        require(_bytes(data) == pin and first['pins'].get(name, pin) == pin, 'changed previous input '+name)
        files[ROOT+name[len(prefix):]] = data
    units = {u: ROOT+p[len(prefix):] for u, p in (first['units'] | last['units']).items()}
    options = first['axes']['settings'][0]
    discovery = dict(first, includes=[ROOT[:-1]], units=units, probes=first['probes']+last['probes'],
                     pins={p: _bytes(b) for p, b in files.items()},
                     axes=dict(settings=[options+list(extra) for extra in SETTINGS]))
    revision, reference = type_inventory.headers(config, sources=tuple(UNITS.values()))
    require(revision == REVISION, 'unexpected reference commit')
    graph = type_inventory.graph(reference)
    names = type_inventory.closure(graph, UNITS.values())
    require(not any(graph['unresolved'][p] for p in names), 'incomplete validation headers')
    for p in names:
        if ROOT+p not in files:
            files[ROOT+p] = _adapt(reference[p].decode('utf-8-sig')).encode()
    reserved = {k: ROOT+p for k, p in UNITS.items()}
    probes = [dict(unit=u, symbol='33:'+str(i), kind=kind, evidence=UNITS[u]+' at '+REVISION+' '+RULE)
              for u, checks in CHECKS.items() for kind, ids in checks.items() for i in ids]
    holdout = dict(discovery, units=reserved, axes={}, probes=probes,
                   pins={p: _bytes(b) for p, b in files.items() if p not in units.values()})
    return parent, discovery, holdout, files, {p: graph['sha256'][p] for p in names}


def _declaration(config):
    parent, train, test, files, refs = _materials(config)
    doc = dict(parent)
    for label, data in (('discovery', train), ('holdout', test)):
        path = 'cache/extended-'+label+'.json'
        files[path] = dumps(data).encode()
        doc[label] = dict(path=path, sha256=_bytes(files[path]))
    revealed = {name: profiles.plan((config.root/PATH).with_name(name))['holdout']
                for name in ('dice.json', 'stream-profile.json', 'auto-profile.json')}
    return dict(version=1, study=doc, prior_sha256=digest(parent), revealed_in_discovery=revealed,
                reference=REVISION,
                reference_pins=refs, eligibility=RULE, eligible=CHECKS,
                omitted={u: {'33:'+str(i): why for i, why in rows.items()} for u, rows in OMITTED.items()},
                ranking='Exact discovery functions, unique exact bytes, then declaration order.'), files


def _registered(config, publish):
    path = build.tree_path(config.root, PATH)
    declaration, files = _declaration(config)
    require(path.resolve() == path and path.read_bytes() == dumps(declaration).encode(),
            'changed registered compiler study')
    for name, data in files.items():
        target = build.tree_path(config.root, name)
        require(target.resolve() == target, 'linked compiler input')
        if publish and not target.exists():
            atomic_bytes(target, data)
        require(target.read_bytes() == data, 'changed compiler input '+name)
    return declaration


def _coverage(study, rows):
    train, test = study.discovery, study.holdout
    require(len(train.doc['units']) == 12 and set(test.doc['units']) == UNITS.keys()
            and train.doc['units'].keys().isdisjoint(UNITS) and profiles._REVEALED.isdisjoint(UNITS),
            'expected independent game records')
    require(len(train.dice) == 100 and set(study.doc['anchors']) <= train.dice.keys()
            and len(test.dice) == 12 and len({v['kind'] for v in test.dice.values()}) >= 3
            and any(v['size'] > 16 for v in test.dice.values()), 'incomplete game study')
    for u in UNITS:
        defined = {r['symbol_index'] for r in rows if r['binding'] == 'global'
                   and f"{r['symbol_table']}:{r['unit_index']}" == u}
        selected = {n for ids in CHECKS[u].values() for n in ids}
        require(defined == selected | OMITTED[u].keys() and selected.isdisjoint(OMITTED[u]),
                'unexpected wrapper methods '+u)
    probes = [*train.dice.values(), *test.dice.values()]
    require(all(r['size'] > 0 and r['unit'] and r['binding'] in ('local', 'global') for r in probes),
            'ambiguous or unsized probe')
    ranges = [(r['address'], r['size']) for r in probes]
    require(calibration.unique_bytes(ranges) == sum(n for _, n in ranges), 'overlapping probes')


def _prepare(config, *, publish):
    declaration = _registered(config, publish)
    doc = declaration['study']
    first, axes = profiles.component(config, doc['discovery'])
    last, reserved = profiles.component(config, doc['holdout'])
    require(not reserved and len(axes) == 1 and len({tuple(s) for s in axes[0]}) == 3 and
            all(first[k] == last[k] for k in
                ('program', 'program_sha256', 'kit', 'language', 'options', 'macros', 'includes')),
            'unexpected validation settings')
    for a, b in ((first, last), (last, first)):
        require({a['pins'][p] for p in a['units'].values()}.isdisjoint(b['pins'].values())
                and all(a['pins'][k] == b['pins'][k] for k in a['pins'].keys() & b['pins'].keys()),
                'overlapping source or conflicting headers')
    train = calibration.prepare(config, first, axes)
    test = copy(train)
    test.doc = last
    test.records = calibration.records_for(train.program, last)
    test.library, test.dice, test.units = calibration.corpus(train.program, last, test.records)
    inputs = dict(policy_sha256=file_hash(__file__), profiles_sha256=file_hash(profiles.__file__),
                  declaration=declaration, discovery=train.fingerprint, holdout=last, corpus=test.dice)
    test.fingerprint = digest(inputs)
    test.folder = config.root/'state/calibration'/test.fingerprint
    study = SimpleNamespace(discovery=train, holdout=test, doc=doc, inputs=inputs,
                            pins=first['pins'] | last['pins'], folder=test.folder, key=test.fingerprint)
    _coverage(study, derive(train.program)[0])
    return study


def run(config, limit):
    """Bound new experiments, count the locked evaluation once, and never switch on failure."""
    require(type(limit) is int and 1 <= limit <= 4, 'expected compiler study limit 1..4')
    try:
        return _run(config, limit)
    except (OSError, ValueError, ReconError) as error:
        return dict(status='blocked', profile=PATH, reason=str(error))


def _run(config, limit):
    study = _prepare(config, publish=True)
    train = study.discovery
    atomic_json(study.folder/'inputs.json', study.inputs)
    report = dict(status='blocked', profile=PATH, evidence=str(study.folder.relative_to(config.root)),
                  discovery=str(train.folder.relative_to(config.root)), total=train.total+1,
                  discovery_probes=len(train.dice), validation_probes=len(study.holdout.dice))
    missing = sum(not (train.folder/(str(i)+'.json')).is_file() for i in range(1, train.total+1))
    if missing:
        partial = calibration.flagsearch(config, study.doc['discovery']['path'], min(limit, missing))
        require(partial.get('evidence') == report['discovery'] and 'reason' not in partial,
                partial.get('reason', 'changed compiler discovery'))
        limit -= min(limit, missing)
    rows, choice = profiles.ranking(study)
    report.update(experiments=rows, completed=len(rows), phase='discovery')
    if any(row['status'] == 'measured' for row in rows.values()):
        report['status'] = 'measured'
    if not choice:
        if len(rows) == train.total:
            report.update(status='blocked', reason='need at least two complete discovery builds')
        return report
    report.update(winner=choice['winner'], tied=choice['tied'], phase='selected')
    saved = profiles.locked(study, choice, create=True)
    if not saved and limit:
        saved = profiles.validate(study, choice)
        atomic_json(study.folder/'validation.json',
                    dict(result=saved, fingerprint=digest([study.key, 'validation', saved])))
    if saved:
        require(saved['selection'] == choice, 'changed frozen choice')
        report.update(status=saved['status'], completed=train.total+1, phase='evaluated',
                      anchors=saved['anchors'], holdout=saved['holdout'],
                      failures={u: b['failure'] for u, b in saved['builds'].items() if 'failure' in b})
    return report


def select(config, experiment, unit, *, pilot=False):
    study = _prepare(config, publish=False)
    train = study.discovery
    require(unit in train.doc['units'], 'unit outside extended discovery scope')
    _, choice = profiles.ranking(study)
    require(choice and choice['winner'] == experiment, 'expected selected discovery experiment')
    saved = profiles.locked(study, choice, create=False)
    require(saved and (saved['status'] == 'validated' or pilot and saved['status'] == 'measured'),
            'validated game profile required for production')
    require(profiles.validate(study, choice) == saved, 'stale game profile evidence')
    return dict(program=train.doc['program'], program_sha256=train.doc['program_sha256'], kit=train.doc['kit'],
                language=train.doc['language'], unit_name=train.records[unit], override=None,
                experiment=experiment, spec=dict(saved['spec'], includes=study.doc['worker_includes']),
                status=saved['status'], pins=study.pins, fingerprint=digest([study.key, saved]), scope='game',
                **{k: train.inputs[k] for k in ('identity', 'compiler_sha256', 'judge_sha256', 'lock_sha256')})
