"""Measure a complete ordinary interval before trying further receiver declarations."""
from hashlib import sha256
from pathlib import Path

from match import ELF, Unusable
from match.ownership import Ownership

from . import (auto, auto_console, auto_console_inventory, auto_console_module, auto_enum_streams,
               auto_module_source,
               auto_owners, auto_plan, build, calibration, comparison, stream_units, type_check, type_inventory)
from .config import ReconError
from .util import atomic_bytes, digest, file_hash


def _interval(image, key, operators):
    """Require the ordinary functions to connect both ends of a single original gap."""
    record = tuple(map(int, key.split(':')))
    ownership = Ownership(image)
    anchor = auto_console._CONSTANT
    gap, = [g for g in ownership.gaps if g['after'] == list(record)
            and g['entries'][0]['name'] == anchor]
    symbols = {(s.table, s.index): s for s in image.symtab}
    functions = [symbols[e['table'], e['index']] for e in gap['entries']]
    items = {build.record_key(s): s for s in functions}
    if (len(items) != len(functions) or len(operators) != 38 or len(items) != len(operators)+6
            or not operators.keys() <= items.keys()
            or any(s.binding != 1 or s.kind != 2 or not s.size for s in functions)
            or any(a.value+a.size > b.value for a, b in zip(functions, functions[1:]))):
        raise ValueError('inconsistent module interval')
    return items


def _input(parent, image, headers, variant=None):
    folder = auto_plan.folder(parent.view)/'current'
    raw = build.tree_path(folder, parent.path).read_bytes()
    if sha256(raw).hexdigest() != parent.plan['files'][parent.path]:
        raise ReconError('changed private module')
    owner = auto_console_inventory.inventory(parent.view, image, units=[parent.key])[parent.key]
    if (owner['file'] != Path(parent.path).name
            or parent.plan['reference'] != sha256(headers[auto_module_source.MODULE]).hexdigest()):
        raise ReconError('changed module reference')
    if variant:
        raw = variant[parent.path]
    text = raw.decode()
    for slot in parent.plan['description']['units'][parent.key]['bodies'].values():
        text = text.replace('/* recon:'+slot+' */ ', '').replace(' /* end:'+slot+' */', '')
    data, operators = auto_module_source.generate(image, owner, headers, text, receiver=bool(variant))
    return data, _interval(image, parent.key, operators)


def _compile(config, parent, image, files, work):
    key, profile, runtime = parent.key, parent.plan['profile'], auto_owners.RUNTIME
    desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={
        key: dict(kind='source', name=Path(parent.path).name, source=parent.path, option_set='candidate'),
        runtime: dict(kind='library', source='', name='crtstuff.c', option_set='candidate',
                      input=stream_units.runtime_input(config))})
    rows = auto_owners.compile_tree(config, Path(work), files, desc, profile, {key, runtime})
    judge, report, _, _ = auto_owners.compare(image, rows, key, {})
    return judge, report


def _score(judge, report, items, hooks):
    facts = type_check.unit_facts(judge, report, None)
    pairs = {build.record_key(s) for s in judge.pairs.values()}
    mapped = pairs & items.keys()
    exact = {sid for sid in mapped if type_check.supported(facts, sid)}
    weak = [sid for sid in hooks if sid in pairs and type_check.supported(facts, sid)]
    checks = {row['name']: row['function'] for row in report['checks']
              if row.get('check') == 'functions' and 'function' in row}
    differences = {}
    for sid, fn in items.items():
        if sid in exact:
            continue
        row = checks.get(fn.name, {})
        differences[sid] = dict(name=fn.name, size=fn.size, percentage=row.get('percentage'),
                                differing_plain_bytes=row.get('differing_plain_bytes'),
                                relocations=len(row.get('differing_relocations', [])),
                                first_difference=row.get('first_differing_offset'))
    return dict(status='measured', scope='private', paired=len(mapped), ordinary=len(items),
                ordinary_bytes=sum(s.size for s in items.values()), matched=sorted(exact),
                matched_bytes=sum(items[s].size for s in exact), hooks=len(weak), selected_hooks=len(hooks),
                unit_state=report['state'], differences=differences, object_sha256=report['object_sha256'])


def _variant(parent, folder, name, record):
    """Reuse only an immutable receiver queue whose own checkpoint can still be reproduced."""
    from . import auto_receiver
    view = auto_receiver._view(parent, folder, name)
    root = auto_plan.folder(view)
    plan, base, state = (auto.read(root/(key+'.json')) for key in ('plan', 'baseline', 'run'))
    if (plan['receiver']['parent'] != parent.checkpoint or plan['receiver']['name'] != name
            or plan['profile'] != parent.plan['profile'] or plan['description'] != parent.plan['description']
            or state['files'] != plan['files'] or state.get('finished') or state.get('batch')):
        raise ReconError('different module receiver inputs')
    owner = auto_owners.Owner(view, state, plan, parent.key, parent.items, auto.latest(root, base, state))
    owner.verify()
    if owner.checkpoint != record['checkpoint']:
        raise ReconError('changed module receiver checkpoint')
    files = {f: build.tree_path(root/'current', f).read_bytes() for f in state['files']}
    if auto_owners.hashes(files) != state['files']:
        raise ReconError('changed module receiver files')
    return files, plan['console_subset']


def _split(parent, image, headers, name, files, subset, part):
    """Use the original generator to bound the hook population, retaining the whole gap."""
    from . import auto_receiver
    owner = auto_console_inventory.inventory(parent.view, image, units=[parent.key])[parent.key]
    layout, = [v for v in auto_receiver.receivers.layouts(image, owner, headers, auto_console.eligible(owner))
               if v['name'] == name]
    bindings = sorted(layout['bindings'], key=lambda i: i['row']['number'])
    numbers = sorted(parent.plan['console_subset']['numbers']+[i['row']['number'] for i in bindings])
    if len(bindings) < 2 or numbers != subset['numbers']:
        raise ReconError('different module receiver bindings')
    middle = len(bindings)//2
    selected = bindings[:middle] if part == 'first' else bindings[middle:]
    headers_only = {k: v for k, v in files.items() if k != parent.path}
    plan, files = auto_receiver._offer(parent, owner, headers, image, dict(layout, bindings=selected), headers_only)
    return files, plan['console_subset']['hooks']


def _pending(trials, done):
    variants = [name for name, row in trials.items() if row.get('checkpoint') and row.get('layout')]
    variants.sort(key=lambda name: (-trials[name].get('hooks', 0), name))
    candidates = ['baseline'] + variants
    for name in variants:
        if done.get(name, {}).get('status') == 'comparison_limit' and trials[name].get('bindings', 0) > 1:
            candidates.extend([name+'-first', name+'-second'])
    return [name for name in candidates if name not in done]


def advance(config, parent, folder, record):
    """One new compiler comparison per pass. A receipt is never publication evidence."""
    from . import auto_receiver
    rules = [file_hash(m.__file__) for m in (auto_module_source, auto_enum_streams, auto_console_module)]
    key = digest([file_hash(__file__), rules, parent.checkpoint, record])
    home = build.tree_path(folder, 'ordinary/'+key)
    if home.resolve() != home:
        raise ReconError('linked module root')
    path = home/'comparisons.json'
    done = auto_receiver._load(path) or {}
    pending = _pending(record['trials'], done)
    if not pending:
        return dict(status='idle', measured=len(done), scope='private')
    name = pending[0]
    receiver, _, part = name.partition('-')
    image = ELF.read(config.original(auto_console.PROGRAM))
    profile = auto_console.compiler_profile(config, image)
    if profile != parent.plan['profile'] or '-DDEDICATED=1' not in profile['spec']['options']:
        raise ReconError('changed module profile')
    files, hooks = {}, parent.plan['console_subset']['hooks']
    revision, headers = type_inventory.headers(config, sources=[*auto_enum_streams.SOURCES, auto_module_source.REGISTRY])
    if parent.plan['revision'] != revision:
        raise ReconError('changed ordinary module reference')
    if name != 'baseline':
        files, subset = _variant(parent, folder, receiver, record['trials'][receiver])
        hooks = subset['hooks']
        if part:
            files, hooks = _split(parent, image, headers, receiver, files, subset, part)
    data, items = _input(parent, image, headers, files)
    files[parent.path] = data
    if auto.paused(parent.view):
        raise ReconError('pause file')
    parent.verify()
    try:
        with calibration.workspace(config) as work:
            judge, report = _compile(config, parent, image, files, work)
            result = _score(judge, report, items, hooks)
    except Unusable as error:
        # Keep the unit judge's data bound. Exhaustion is specific to this object.
        if str(error) != 'unit data work bound exceeded':
            raise
        result = dict(status='comparison_limit', scope='private', reason=str(error))
    except comparison.CompileError as error:
        if 'build_host:' in str(error):
            raise
        result = dict(status='compile_failed', scope='private', reason=str(error)[:512])
    parent.verify()
    result.update(unit=parent.key, variant=name, inputs=auto_owners.hashes(files))
    atomic_bytes(build.tree_path(home, name+'/'+Path(parent.path).name), data)
    done[name] = result
    auto_receiver._save(path, done)
    return dict({k: v for k, v in result.items() if k not in ('differences', 'inputs')},
                comparison='ordinary module', remaining=len(_pending(record['trials'], done)))


def run(config):
    from . import auto_receiver
    parent = auto_receiver._candidate(config)
    if not auto_receiver._eligible(parent) or auto.paused(parent.view):
        return dict(status='idle')
    folder = auto_receiver._folder(parent)
    record = auto_receiver._load(folder/'trials.json')
    if not record or not record['complete']:
        return dict(status='idle')
    if record['parent'] != parent.checkpoint:
        raise ReconError('different module parent')
    return advance(config, parent, folder, record)
