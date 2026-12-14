"""Isolated three-file comparison at fixed settings. Do not write production receipts."""
import argparse
from hashlib import sha256
import json
import time
from types import SimpleNamespace

import three_inputs as inputs
from recon import assessment, build, calibration, type_check
from recon.config import Config
from recon.journal import run_lock
from recon.util import atomic_bytes, atomic_json, digest, file_hash


def pins(sources):
    return {inputs.PREFIX+n: sha256(t.encode()).hexdigest() for n, t in sources.items()}


def replay(search, sources, path):
    doc = json.loads(path.read_bytes())
    manifest = dict(search.doc, pins=pins(sources))
    expected = dict(search.inputs, manifest=manifest)
    result = doc['result']
    if (doc['inputs'] != expected or doc['fingerprint'] != digest([digest(expected), result])
            or result['spec'] != calibration.spec(search, search.doc) or result['status'] != 'measured'
            or result['builds'].keys() != search.doc['units'].keys()):
        raise ValueError('changed measurement or incomplete builds')
    for key, row in result['builds'].items():
        name = '/checkout/'+search.doc['units'][key]
        if (row['identity'] != dict(expected['identity'], options=result['spec'])
                or row['source'] != name or name not in row['dependencies'] or 'failure' in row):
            raise ValueError('changed unit inputs '+key)
        for dep, entry in row['dependencies'].items():
            if dep.startswith('/checkout/') and (
                    entry['path'] != dep or manifest['pins'].get(dep.removeprefix('/checkout/')) != entry['sha256']):
                raise ValueError('changed dependency '+dep)
    ref = SimpleNamespace(config=search.config, fingerprint=digest(expected))
    objects = type_check._objects(ref, result)
    scores, checks = calibration.gates(search, objects)
    if scores != result['scores'] or checks != result['checks']:
        raise ValueError('independent comparison changed on replay')
    return result, objects


def measure(item, search, sources, name, root):
    start = time.monotonic()
    folder = root/name/digest(sources)
    if folder.resolve() != folder:
        raise ValueError('linked measurement directory')
    path = folder/'measurement.json'
    timing = folder/'timing.json'
    reused = timing.exists()
    if reused:
        saved = json.loads(timing.read_bytes())
        if path.is_symlink() or file_hash(path) != saved['measurement']:
            raise ValueError('changed measurement')
        result, objects = replay(search, sources, path)
    else:
        result, objects = type_check.measure(item, search, sources, folder)
        saved = dict(seconds=round(time.monotonic()-start, 3), measurement=file_hash(path))
        atomic_json(timing, saved)
    facts = {}
    for u, obj in objects.items():
        key = (u, sha256(obj.data).hexdigest())
        if key not in item.observations:
            item.observations[key] = type_check.facts(search.program, obj, u, None)
        facts[u] = item.observations[key]
    used = {path.removeprefix('/checkout/') for data in result['builds'].values()
            for path in data['dependencies'] if path.startswith('/checkout/')}
    if used != search.doc['pins'].keys():
        raise ValueError('unconsumed or unknown project input')
    verified = [sid for sid, row in result['checks'].items() if row['state'] == 'exact'
                and type_check.supported(facts[search.dice[sid]['unit']], sid)]
    row = dict(name=name, replay=reused, measurement=path.relative_to(search.config.root).as_posix(),
               seconds=saved['seconds'], elapsed=round(time.monotonic()-start, 3),
               digest=saved['measurement'], facts=facts, verified=sorted(verified),
               objects={k: v['sha256'] for k, v in result['builds'].items()},
               probes=result['scores']['probes'], checks=result['checks'])
    print(name, 'replayed' if reused else 'measured', 'in', row['elapsed'], 's, probes',
          row['probes']['exact'], 'settled', len(verified), flush=True)
    return row


def compare(before, after):
    """Preserve each verified fact and identity across the entire three-file group."""
    if before['facts'].keys() != after['facts'].keys() or before['checks'].keys() != after['checks'].keys():
        raise ValueError('changed trial membership')
    lost = {}
    for unit, facts in before['facts'].items():
        losses = assessment.regressions(facts, after['facts'][unit])
        if losses:
            lost[unit] = losses
    probes = [s for s, r in before['checks'].items()
              if r['state'] == 'exact' and after['checks'][s]['state'] != 'exact']
    removed = sorted(set(before['verified']) - set(after['verified']))
    added = sorted(set(after['verified']) - set(before['verified']))
    return dict(lost_facts=lost, lost_probes=sorted(probes), lost=removed, gained=added,
                keep=bool(added and not (removed or probes or lost)))


def totals(entries, row):
    """Count the whole attributed population and the class-method subset separately."""
    verified = set(row['verified'])
    if not verified <= entries.keys() or entries.keys() != row['checks'].keys():
        raise ValueError('missing or unknown original identity')

    def size(keys):
        return calibration.unique_bytes((entries[k]['address'], entries[k]['size']) for k in keys)

    def group(ids):
        exact = verified.intersection(ids)
        return dict(functions=len(ids), exact=len(exact), code_bytes=size(ids), exact_bytes=size(exact))

    units = {key: group([s for s, p in entries.items() if p['unit'] == key]) for key in inputs.UNITS}
    members = [s for s, p in entries.items() if p['binding'] == 'global']
    total = group(entries)
    return dict(total=total, members=group(members), units=units,
                linux_threshold=bool(total['functions'] and 10*total['exact'] >= 7*total['functions']),
                complete=[k for k, f in row['facts'].items() if f['unit_state'] == 'complete'])


def proposals(sources):
    # Each generator receives its own original ordered input, including if
    # a different file has already gained an initializer or a method.
    import three_math
    import three_vote
    for unit, symbol, module in [('33:3809', '33:25129', three_math), ('33:992', '33:30845', three_vote)]:
        path = inputs.UNITS[unit][0]
        for index, (label, text) in enumerate(module.variants(sources[path])):
            if index >= 2 or not label.replace('-', '').isalnum() or text == sources[path]:
                raise ValueError('expected at most two distinct body proposals per method')
            yield path, symbol, label, text


def save_tree(root, sources):
    """Keep a reusable measured snapshot without touching production."""
    tree = build.tree_path(root, 'candidates/'+digest(sources))
    if tree.resolve() != tree or any(p.is_symlink() or not p.is_dir() and
                                    p.relative_to(tree).as_posix() not in sources for p in tree.rglob('*')):
        raise ValueError('linked or unexpected candidate input')
    for name, text in sources.items():
        path = build.tree_path(tree, name)
        if path.resolve() != path or path.exists() and path.read_bytes() != text.encode():
            raise ValueError('changed or linked candidate file')
        if not path.exists():
            atomic_bytes(path, text.encode())
    return tree.relative_to(root).as_posix()


def run(config, stop):
    search, sources = inputs.prepare(config)
    root = build.tree_path(config.root, 'state/three-units/'+search.fingerprint)
    if root.resolve() != root:
        raise ValueError('linked pilot directory')
    item = SimpleNamespace(config=config, prefix=inputs.PREFIX, sources=sources, observations={})
    first = measure(item, search, sources, 'baseline', root)
    atomic_json(root/'baseline.json', first)
    if stop:
        print('Stopped after saving baseline', flush=True)
        return 130
    best, chosen = first, sources
    history = [first]
    trials = [(None, None, 'streams', None), (None, '33:38931', 'copy-constructor', None)]
    for path, sid, label, text in [*trials, *proposals(sources), (None, None, 'portable', None)]:
        if sid and sid in best['verified']:
            continue
        if path:
            if not chosen[path].endswith(sources[path]):
                raise ValueError('unexpected prior method edits in '+path)
            candidate = {**chosen, path: chosen[path][:-len(sources[path])]+text}
        elif label == 'copy-constructor':
            candidate = inputs.copy_constructor(search, chosen)
        elif label == 'portable':
            candidate = inputs.portable(chosen)
        else:
            candidate = inputs.streams(chosen)
        trial = measure(item, search, candidate, label, root)
        decision = compare(best, trial)
        trial.update(parent=best['name'], decision=decision, target=sid)
        if sid:
            decision.update(before=best['checks'][sid].get('percentage'),
                            after=trial['checks'][sid].get('percentage'))
            decision['keep'] &= sid in decision['gained']
        if label == 'portable':
            # Accept the smaller include closure for a compile-only comparison
            # when every Linux probe result and established unit fact survives.
            decision['keep'] |= bool(best['checks'] == trial['checks'] and not decision['lost_facts']
                                     and not decision['lost'])
        print(label, str(decision)[:500], flush=True)
        atomic_json(root/(label+'.json'), trial)
        history.append(trial)
        if decision['keep']:
            best, chosen = trial, candidate
    if file_hash(config.original(search.doc['program'])) != search.doc['program_sha256']:
        raise ValueError('original changed during pilot')
    summary = totals(search.dice, best)
    report = dict(scope='isolated', baseline=totals(search.dice, first), selected=best['name'],
                  best=summary, inputs=search.fingerprint, tree=save_tree(root, chosen),
                  revision=inputs.prepare_game.reference.REVISION, windows=None,
                  attempts=[{k: v for k, v in t.items() if k not in ('facts', 'checks')} for t in history],
                  functions={})
    for sid, probe in search.dice.items():
        unit = probe['unit']
        comparisons = []
        for trial in history:
            result = trial['checks'][sid]
            comparisons.append(dict(trial=trial['name'], state=result['state'],
                                    percentage=result.get('percentage'), settled=sid in trial['verified'],
                                    first_difference=result.get('first_differing_offset')))
        report['functions'][sid] = dict(unit=unit, name=probe['name'], size=probe['size'],
                                        comparisons=comparisons, settled=sid in best['verified'])
    atomic_json(root/'report.json', report)
    print('Selected', best['name'], summary)
    print((root/'report.json').relative_to(config.root))
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stop-after-baseline', action='store_true')
    args = parser.parse_args()
    config = Config(inputs.ROOT)
    with run_lock(config.root):
        return run(config, args.stop_after_baseline)


if __name__ == '__main__':
    raise SystemExit(main())
