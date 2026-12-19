"""Read-only scheduling hints from one current production replay.

An isolated queue can retain an older, different implementation. Never change
its verdicts, account a worker attempt or award a match from this lookup.
"""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re

from . import assessment, build, comparison, headers, ownership_profile, source, stream_units
from .config import ReconError
from .util import digest, file_hash


def _check(value):
    if not value:
        raise ValueError('inconsistent production evidence')


def partial_symbols(row):
    """Check the exact subset in an incomplete source receipt, independently of any queue."""
    after = row['after']
    partial, exact = row['partial'], row['exact_symbols']
    _check(isinstance(partial, dict) and isinstance(exact, list) and exact
           and all(isinstance(s, str) and re.fullmatch(r'[1-9]\d*:[1-9]\d*', s, re.ASCII)
                   for s in [row['unit'], *partial, *exact])
           and all(state in ('different', 'unverified') for state in partial.values())
           and exact == sorted(set(exact)) and partial.keys().isdisjoint(exact)
           and row['symbol'] in exact and after['state'] == 'exact' and after['unit_state'] == 'incomplete'
           and 'joint_discard' not in row and isinstance(after['facts'], list)
           and all(isinstance(f, str) for f in after['facts']) and after['facts_sha256'] == digest(after['facts']))
    facts = Counter(after['facts'])
    _check(not facts['unit complete'] and facts['unit '+row['unit']+' '+row['program_sha256']] == 1
           and all(facts['checks function '+s] == facts['binding '+s] == 1 for s in exact)
           and not any(facts['checks function '+s] and facts['binding '+s] for s in partial))
    return set(exact)


def _joint(row, objects, complete, entry):
    after, key = row['after'], row['unit']
    _check(after['object_sha256'] == objects[key])
    if key in complete:
        _check('joint_discard' not in row and 'unit complete' in after['facts'])
    elif 'partial' not in row:
        proof = row['joint_discard']
        owner = '%d:%d' % tuple(proof['owner'])
        _check(after['unit_state'] == 'incomplete' and owner in complete
               and '%d:%d' % tuple(proof['unit']) == key
               and proof['object_sha256'] == objects[key] and proof['owner_sha256'] == objects[owner])
    if ('runtime' in row or 'runtime' in entry or 'runtime_proof' in row or key in stream_units.TARGETS
            or key in comparison._EXTRA_RUNTIME_UNITS):
        runtime = row['runtime']
        proof = row['runtime_proof']
        provider = comparison._RUNTIME_UNIT
        _check(entry.get('runtime', provider) == runtime['unit'] == provider
               and objects[provider] == runtime['object_sha256'] == proof['object_sha256'] == stream_units.CRT_SHA
               and '{table}:{index}'.format(**proof['unit']) == provider
               and proof['data']['state'] == proof['dtors']['state'] == 'exact')


def _symbols(root, profile, desc, live, receipt):
    records = desc['units']
    units = {k for k, r in records.items() if r['kind'] == 'source'}
    rows = receipt['units']
    joint = receipt['joint']
    objects = joint['objects']
    partials = {k for k, r in records.items() if 'partial' in r}
    _check(len(rows) == len(units) and {r['unit'] for r in rows} == units
           and set(receipt['order']) == receipt['owners'].keys() <= units and receipt['owners']
           and partials == {r['unit'] for r in rows if 'partial' in r}
           and (type(joint['complete']) is int and joint['complete'] == len(units)-len(partials)
                if partials else len(units) <= joint['complete'] <= len(records))
           and objects.keys() == records.keys()
           and re.fullmatch('[0-9a-f]{64}', rows[0]['profile'])
           and all(re.fullmatch('[0-9a-f]{64}', sha) for sha in objects.values()))
    complete = {r['unit'] for r in rows if r['after']['unit_state'] == 'complete'}
    expected = dict(program=profile['program'], program_sha256=profile['program_sha256'],
                    judge=profile['judge_sha256'], description=digest(desc), options=profile['spec'],
                    toolchain=profile['identity'], assessment=file_hash(assessment.__file__),
                    comparison=file_hash(comparison.__file__))
    result = {}
    seen = set()
    for row in rows:
        key, after = row['unit'], row['after']
        entry = records[key]
        name, slots = entry['source'], entry['bodies']
        option = entry.get('option_set', desc['defaults'].get(build.language(name)))
        _check(all(row[k] == v for k, v in expected.items()) and desc['option_sets'][option] == row['options']
               and re.fullmatch('[0-9a-f]{64}', row['compiler_sha256'])
               and row['compiler_sha256'] == profile['identity'].get('compiler_sha256', rows[0]['compiler_sha256'])
               and row['profile'] == rows[0]['profile'] and row['experiment'] == rows[0]['experiment']
               and row['source'] == name and name.startswith('src/') and entry['name'] == Path(name).name
               and after['source_sha256'] == live[name] and after['state'] == 'exact'
               and slots and row['symbol'] in slots and isinstance(after['facts'], list)
               and after['facts_sha256'] == digest(after['facts']))
        deps = after['dependencies']
        _check('/checkout/'+name in deps and build.dependency_hashes(root, deps) == deps)
        _joint(row, objects, complete, entry)
        facts = Counter(after['facts'])
        _check(facts['unit '+key+' '+profile['program_sha256']] == 1)
        text = headers._path(root, name).read_text()
        _check(seen.isdisjoint(slots))
        seen.update(slots)
        if key in partials:
            from . import auto_partial
            exact = partial_symbols(row)
            _check(row['partial'] == entry['partial'] and exact | row['partial'].keys() == slots.keys()
                   and auto_partial.validate_marks(text, key, slots, row['partial']))
        else:
            _check('exact_symbols' not in row)
            exact = slots.keys()
        marks = [m[0] for m in source.MASK.finditer(text) if m[0].startswith(('/* recon:', '/* end:'))]
        for sid, marker in slots.items():
            start, end = ('/* '+tag+':'+marker+' */' for tag in ('recon', 'end'))
            _check(re.fullmatch(r'[1-9]\d*:[1-9]\d*', sid, re.ASCII)
                   and marker == 'slot_'+sid.replace(':', '_') and marks.count(start) == marks.count(end) == 1
                   and marks.index(end) == marks.index(start)+1)
            if sid in exact:
                _check(facts['checks function '+sid] == facts['binding '+sid] == 1)
                result[sid] = key
    _check((not partials or type(joint['functions']) is int) and joint['functions'] >= len(result))
    return result


def _same_object(root, row, entry, previous, current):
    """Accept one checked body replacement only if the complete object is unchanged."""
    from .loop import session_key
    old = row['after']
    name = row['source']
    _check(old['source_sha256'] == previous and old['unit_state'] == 'complete'
           and old['facts_sha256'] == digest(old['facts']))
    for sid, slot in entry['bodies'].items():
        key = session_key(row['program_sha256'], sid, False)
        path = headers._path(root, 'results/functions/'+key+'.json')
        if not path.is_file():
            continue
        record = json.loads(path.read_bytes())
        new = record['after']
        if record['before'] != previous or new['source_sha256'] != current:
            continue
        identity, settings = record['identity'], record['profile']
        _check(file_hash(path) == digest(record) and identity['symbol'] == sid
               and all(identity[k] == row[k] for k in ('program', 'program_sha256', 'unit', 'source',
                                                       'description', 'judge', 'assessment', 'comparison'))
               and identity.get('runtime') == row.get('runtime')
               and settings['status'] == 'validated' and settings['fingerprint'] == identity['profile']
               and settings['identity'] == row['toolchain'] and settings['spec'] == row['options'])
        body = (root/name).read_bytes().partition(('/* recon:'+slot+' */').encode())[2]
        body = comparison.body_bytes(body.partition(('/* end:'+slot+' */').encode())[0])
        _check(sha256(body).hexdigest() == record['candidate'] and record['baseline'] == old['facts_sha256']
               and all(new[k] == old[k] for k in ('facts', 'state', 'unit_state', 'object_sha256')))
        dep = '/checkout/'+name
        _check(old['dependencies'][dep] == dict(path=dep, sha256=previous)
               and new['dependencies'] == old['dependencies'] | {dep: dict(path=dep, sha256=current)})
        return dict(row, after=headers._summary(new))
    raise ValueError('no matching production function receipt')


def _installed(config, profile):
    """Identify one authenticated installation before considering its judge."""
    try:
        root = config.root
        program = profile['program']
        _check(program == stream_units.PROGRAM and profile['judge_sha256'] == build.judge_hash()
               and not (root/'state/journal.json').exists())
        mapping = 'targets/'+program+'/build.json'
        target = headers._path(root, mapping)
        if not target.is_file():
            return None
        desc = build.validate_description(json.loads(target.read_bytes()))
        live = comparison.source_inputs(root) | {mapping: file_hash(target)}
        _check(live[mapping] == digest(desc) and file_hash(config.original(program)) == profile['program_sha256'])
        matches = []
        for path, receipt in headers._receipts(root):
            _check(receipt['applied'])
            if path.name.startswith('owners-'):
                prior = receipt['before'] | receipt['outputs']
                if prior.keys() != live.keys() or prior[mapping] != live[mapping]:
                    continue
                changed = {p for p in live if live[p] != prior[p]}
                if changed - {row['source'] for row in receipt['units']}:
                    continue
                _check(path.name == 'owners-'+digest(dict(receipt, applied=False))+'.json'
                       and file_hash(path) == digest(receipt) and receipt['selection'] == ownership_profile.PATH
                       and mapping in receipt['outputs'])
                if changed:
                    rows = [_same_object(root, row, desc['units'][row['unit']], prior[row['source']], live[row['source']])
                            if row['source'] in changed else row for row in receipt['units']]
                    receipt = dict(receipt, units=rows)
                matches.append(receipt)
        if len(matches) == 1:
            return desc, live, matches[0]
    except (OSError, ValueError, LookupError, TypeError, AttributeError, RuntimeError, ReconError):
        pass
    return None


def refresh(config, study):
    """Warm the applying supervisor from a fresh replay of an older installation."""
    from match import ELF
    from . import auto, auto_plan, auto_promote
    if getattr(config, 'production_objects', None) is None or study.get('status') != 'validated':
        return
    path = auto_plan.folder(config)/'plan.json'
    if not path.is_file():
        return
    profile = auto.read(path)['profile']
    installed = _installed(config, profile)
    if not installed:
        return
    desc, live, receipt = installed
    if not isinstance(receipt['units'][0], dict):
        return
    judge = receipt['units'][0].get('judge')
    if judge == profile['judge_sha256'] or not isinstance(judge, str) or not re.fullmatch('[a-f0-9]{64}', judge):
        return
    key = digest([live, receipt, profile['judge_sha256']])
    if getattr(config, 'production_hints', (None,))[0] == key:
        return
    root = config.root
    # The archived receipt must be consistent apart from its judge. Its
    # symbols are never returned directly or used as fresh comparison facts.
    prior = _symbols(root, dict(profile, judge_sha256=judge), desc, live, receipt)
    auto_promote._guard(root, None)
    baseline = auto_promote._live(root)
    _check(auto_promote.hashes(baseline) == live)
    files = {k: v for k, v in baseline.items() if k != auto_promote.MAPPING}
    # Prefer a discovery unit so this check never needs the pool it is about to schedule.
    unit = next((k for k in stream_units.TARGETS if k in desc['units']), receipt['units'][0]['unit'])
    selected = ownership_profile.select(config, study['winner'], unit)
    image = ELF.read(config.original(profile['program']))
    _check(selected['status'] == 'validated' and sha256(image.data).hexdigest() == profile['program_sha256']
           and all(selected[k] == profile[k] for k in ('program', 'program_sha256', 'judge_sha256', 'identity', 'spec')))
    units, joint = auto_promote.replay(config, image, baseline, files, desc, {}, selected, {})
    current = dict(receipt, units=units, joint=joint)
    _check(_installed(config, profile) == installed and _symbols(root, profile, desc, live, current) == prior)
    config.production_hints = key, units, joint


def covered(config, profile):
    """Return scheduling hints only for a fully accounted production snapshot."""
    installed = _installed(config, profile)
    if installed:
        desc, live, receipt = installed
        try:
            hints = getattr(config, 'production_hints', None)
            if hints and hints[0] == digest([live, receipt, profile['judge_sha256']]):
                receipt = dict(receipt, units=hints[1], joint=hints[2])
            return _symbols(config.root, profile, desc, live, receipt)
        except (OSError, ValueError, LookupError, TypeError, AttributeError, RuntimeError, ReconError):
            pass
    return {}
