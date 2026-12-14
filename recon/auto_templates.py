"""Private compiler controls for retained and discarded weak definitions."""
from hashlib import sha256
from pathlib import Path

from match import ELF
from match.layout import derive
from . import (assessment, auto, auto_coverage, auto_owners as owners, auto_plan, build,
               calibration, stream_units)
from .auto_owners import PROGRAM, RUNTIME, require
from .config import ReconError
from .util import atomic_json, digest, file_hash


# Each row varies one compiler setting or the declaration context. Never feed
# the result back as a production option set.
CONTROLS = ('-fstrict-aliasing', '-finline-limit=300', '-finline-limit=900',
            '-fno-default-inline', '-O3', 'iostream')
MAX_COPIES = 8


def _id(symbol):
    return f'{symbol.table}:{symbol.index}'


def _cached(config, owner):
    """Look up only objects that agree with the measured queue checkpoint."""
    hashes = {r['object_sha256'] for r in owner.rows.values()}
    require(len(hashes) == 1, 'mixed template object checkpoint')
    stamp, = hashes
    folder = build.tree_path(config.root, 'cache/comparison/'+PROGRAM+'/objects/'+owner.key.replace(':', '-'))
    if folder.resolve() != folder:
        return None
    for receipt in sorted(folder.glob('*/receipt.json'))[:512]:
        obj = receipt.parent/'unit.o'
        if (receipt.resolve() != receipt or obj.resolve() != obj or not obj.is_file()
                or receipt.stat().st_size > 2**20 or obj.stat().st_size > 16*2**20):
            continue
        if auto.read(receipt).get('sha256') == stamp:
            data = obj.read_bytes()
            if sha256(data).hexdigest() == stamp:
                return ELF(data)


def _copies(image, layout, obj):
    """Only one full-section definition and a unique, attributed linked function."""
    for fn in obj.symtab:
        if fn.kind != 2 or fn.binding != 2 or not fn.size or fn.visibility or not fn.section:
            continue
        section = obj.section(fn.section)
        if (section.kind != 1 or section.flags != 6 or fn.value or fn.size != section.size
                or section.name != '.gnu.linkonce.t.'+fn.name or obj.functions[fn.name] != [fn]):
            continue
        linked = image.functions.get(fn.name, [])
        if len(linked) != 1:
            continue
        kept = linked[0]
        row = layout.get((kept.table, kept.index))
        if (kept.kind != 2 or kept.binding != 2 or kept.visibility or not kept.size or not row
                or row['unit_basis'] not in ('anchored', 'bounded') or row['unit_candidates']
                or not row['emitted_index']):
            continue
        provider = image.file_record(row['emitted_index'])
        if provider.table == kept.table:
            yield kept, _id(provider), fn.size


def groups(config, image, queues):
    layout = {(r['symbol_table'], r['symbol_index']): r for r in derive(image)[0]}
    groups, missing = {}, []
    for key, owner in queues.items():
        obj = _cached(config, owner)
        if obj is None:
            missing.append(key)
            continue
        for symbol, provider, size in _copies(image, layout, obj):
            group = groups.setdefault(_id(symbol), dict(name=symbol.name, symbol=_id(symbol),
                                      owner=provider, linked_size=symbol.size, copies={}))
            group['copies'][key] = size
    return groups, sorted(missing)


def _inputs(owner, change):
    profile = owner.plan['profile']
    spec = profile['spec']
    require(owner.key not in owner.plan.get('experiments', {}) and
            (spec['kit'], spec['compiler']) == ('gcc336-i386', 'g++-3.3'), 'nonstandard template profile')
    tree = auto_plan.folder(owner.view)/'current'
    files = {name: build.tree_path(tree, name).read_bytes() for name in owners.project(owner.dependencies)}
    require(owners.hashes(files).items() <= owner.state['files'].items() and owner.path in files,
            'changed template dependencies')
    if change == 'iostream':
        # Including the standard stream declarations can affect allocator inlining.
        line = b'#include <iostream>\n'
        files[owner.path] = line + files[owner.path].removeprefix(line)
    elif change:
        require(change in CONTROLS and calibration.FLAG.fullmatch(change), 'invalid template option')
        spec = dict(spec, options=[*spec['options'], change])
    desc = owner.plan['description']
    record = desc['units'][owner.key]
    require(record['source'] == owner.path and record['kind'] == 'source' and
            desc['option_sets'][record['option_set']] == profile['spec'], 'unexpected template mapping')
    runtime = dict(name='crtstuff.c', kind='library', source='', option_set='probe',
                   input=stream_units.runtime_input(owner.view))
    mapping = dict(desc, option_sets={'probe': spec}, units={
        owner.key: dict(record, option_set='probe'), RUNTIME: runtime})
    return files, build.validate_description(mapping), dict(profile, spec=spec)


def _measure(owner, image, change, group):
    files, desc, profile = _inputs(owner, change)
    with calibration.workspace(owner.view) as work:
        rows = owners.compile_tree(owner.view, Path(work), files, desc, profile, {owner.key, RUNTIME})
        row = rows[owner.key]
        if not change:
            require(all(r['object_sha256'] == row['sha256'] for r in owner.rows.values()),
                    'template baseline did not reproduce')
        judge, report, results, complete = owners.compare(image, rows, owner.key, owner.items)
    copies = [r for r in report['checks']+report['header_copies']
              if r['check'] == 'headers' and r['name'] == group['name'] and 'function' in r]
    helper = dict(state='unresolved')
    if len(copies) == 1:
        result = copies[0]['function']
        original = result['original']
        require(f"{original['table']}:{original['index']}" == group['symbol'] and
                result['original_size'] == group['linked_size'], 'different retained template')
        fields = result.get('relocation_fields', [])
        helper = dict(state=result['state'], size=result['candidate_size'],
                      first_difference=result.get('first_differing_offset'),
                      percentage=result.get('percentage'), relocations=len(fields),
                      equal_relocations=sum(r['state'] == 'equal' for r in fields),
                      allocator_calls=[r['candidate_target'] for r in fields
                                       if 'alloc' in r.get('candidate_target', '')])
    lost = []
    for sid, prior in owner.rows.items():
        after = results[sid]
        if (assessment.regressions(prior, after) or prior['state'] == 'exact' and after['state'] != 'exact'
                or prior['percentage'] == 100 and after['percentage'] != 100):
            lost.append(sid)
    return dict(helper=helper, object_sha256=row['sha256'], unit=report['state'], complete=complete,
                total=len(results), exact=sum(r['state'] == 'exact' for r in results.values()),
                lost=sorted(lost), foreign_literals=auto_coverage.foreign_literals(judge, report))


def _control(config, image, queues, group, change):
    """Record a complete group, never a winning copy in isolation."""
    selected = {key: queues[key] for key in sorted(group['copies'])}
    # Another owner in the same queue may have advanced independently.
    inputs = dict(version=1, tool=file_hash(Path(__file__)), group=group, control=change,
                  checkpoints={key: digest([owner.plan, owner.rows]) for key, owner in selected.items()})
    path = build.tree_path(config.root, 'state/auto-templates/'+digest(inputs)+'.json')
    require(path.resolve() == path, 'linked template report')
    if path.exists():
        record = auto.read(path)
        require(record.pop('checksum') == digest(record) and record['inputs'] == inputs
                and record['measurements'].keys() == selected.keys(), 'changed template control')
        return record['measurements'], False
    measured = {}
    for key, owner in selected.items():
        owner.verify()
        measured[key] = _measure(owner, image, change, group)
    for owner in selected.values():
        owner.verify()
    record = dict(inputs=inputs, measurements=measured)
    atomic_json(path, dict(record, checksum=digest(record)))
    return measured, True


def _outcome(group, baseline, measured):
    require(measured.keys() == baseline.keys() == group['copies'].keys(), 'missing template consumer')
    if any(row['lost'] for row in measured.values()):
        return 'regression'
    for key, before in baseline.items():
        if (before['complete'] and not measured[key]['complete']
                or before['helper']['state'] == 'exact' and measured[key]['helper']['state'] != 'exact'):
            return 'regression'
    kept = group['owner']
    if measured[kept]['helper']['state'] != 'exact':
        return 'unresolved'
    if not all(row['complete'] for row in measured.values()):
        return 'needs owner replay'
    return 'candidate for independent validation'


def _select(groups, queues, waiting):
    for group in groups.values():
        key = group['owner']
        if key not in group['copies'] or len(group['copies']) < 2:
            continue
        consumers = [unit for unit, size in group['copies'].items() if unit != key and
                     size > group['linked_size'] and queues[unit].path in waiting.get(key, ())]
        if consumers:
            yield group, consumers


def run(config, limit=1):
    """Probe at most one waiting family and a fixed number of new settings."""
    if type(limit) is not int or not 1 <= limit <= len(CONTROLS):
        raise ReconError('invalid template experiment bound')
    waiting = auto_coverage.literal_providers(config)
    if not waiting:
        return dict(status='idle')
    queues = {o.key: o for o in owners.candidates(config)}
    image = ELF.read(config.original(PROGRAM))
    found, missing = groups(config, image, queues)
    choices = sorted(_select(found, queues, waiting), key=lambda pair: (-len(pair[1]), pair[0]['symbol']))
    summary = dict(status='waiting', missing_objects=missing, families=len(found), experiments=0,
                   scope='measured queue objects only')
    for group, consumers in choices:
        if (len(group['copies']) > MAX_COPIES or any(
                queues[k].path in waiting[group['owner']] for k in missing)):
            return dict(summary, status='deferred', group=group)
        baseline, _ = _control(config, image, queues, group, None)
        # A stale blocked-owner file cannot by itself trigger an option search.
        if not any(entry['symbol'] == group['symbol'] and entry['owner'] == group['owner']
                   for k in consumers for entry in baseline[k]['foreign_literals']):
            continue
        require(all(not r['lost'] for r in baseline.values()), 'template baseline lost evidence')
        trials = {}
        for change in CONTROLS:
            if auto.paused(config):
                return dict(summary, status='paused')
            rows, fresh = _control(config, image, queues, group, change)
            trials[change] = dict(outcome=_outcome(group, baseline, rows), measurements=rows)
            summary['experiments'] += int(fresh)
            if summary['experiments'] >= limit:
                break
        summary.update(status='measured', group=group, baseline=baseline, trials=trials)
        if summary['experiments']:
            break
    return summary
