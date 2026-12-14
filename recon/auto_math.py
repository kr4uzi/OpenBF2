"""Bounded Mat3 compiler diagnostic. Its observations never select a profile."""
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
from types import SimpleNamespace

from match import ELF
from match.layout import derive
from match.unit import run_unit
from . import assessment, auto_plan, build, calibration, comparison, stream_stage, stream_units
from .config import Config, ReconError
from .util import atomic_bytes, atomic_json, digest, dumps


UNIT = '33:3809'
INVERSE = '33:18277'
PRODUCT = '33:25129'
SYMBOLS = (INVERSE, '33:34328', '33:14114', '33:67821', PRODUCT)
PLAN = '23560b4c1f2207e7ee93739afa46e6035f2089e0b3ea45c557f35c2203cb3db5'
BASELINE_OBJECT = 'a2e51a80d1e3fc432609c5a0d13974b1f5c59ec7491bc186e4df9bc68997a1cf'
INPUT_SHA = 'f567e24478f4080a8ba3672dfdd0dc7e5824b032479de06b6f4d3f65ce5147f7'
OUTPUT_SHA = '87d51a1851403741d0c97a5ed446718ed5ee85b5c2f231b0bdaf37120a864978'
# These are observations from the linked instructions of this pinned plan.
# A worker must explain the arithmetic in ordinary source, never emit padding.
CONSTRAINTS = {
    INVERSE: dict(x87_multiply=4, x87_negate=2, movss=2,
                  hint='Both dot products use x87 multiply, add and negate. Two MOVSS instructions '
                       'only load a negative-zero constant and spill it to the stack. Preserve the '
                       'interleaved transposition and write zeros at indices 5 and 2, leaving index 8 untouched.'),
    PRODUCT: dict(x87_multiply=27, x87_add=18, movss=0, stack_rows=3,
                  hint='The product uses x87 arithmetic throughout. All nine results are rounded into '
                       'three separate stack rows before a three-iteration loop clears the return object. '
                       'Each iteration writes three floats. Then three whole rows are copied to the result.'),
}


def hint(plan, symbol):
    if symbol not in CONSTRAINTS or digest(plan) != PLAN:
        return ''
    return CONSTRAINTS[symbol]['hint']


def candidate(text):
    """Reverse the two chained zero stores in setInverse only, preserving mult."""
    if sha256(text.encode()).hexdigest() != INPUT_SHA:
        raise ReconError('expected the frozen marked Mat3.cpp')
    before = 'm[5] = m[2] = 0.0f;\n    m[7] = ty;'
    result = text.replace(before, 'm[2] = m[5] = 0.0f;\n    m[7] = ty;')
    if text.count(before) != 1 or sha256(result.encode()).hexdigest() != OUTPUT_SHA:
        raise ReconError('unexpected inverse assignment')
    return result


def settings(base):
    """Separate the instruction set from the floating-point arithmetic choice."""
    if base.count('-march=i686') != 1 or any(f.startswith(('-mfpmath=', '-msse')) for f in base):
        raise ReconError('unexpected Mat3 compiler baseline')
    options = {'baseline': list(base)}
    for label, flags in (('sse-387', ['-msse', '-mfpmath=387']),
                         ('sse2-387', ['-msse2', '-mfpmath=387']),
                         ('sse-arithmetic', ['-msse', '-mfpmath=sse']),
                         ('pentium3', ['-march=pentium3']), ('pentium4', ['-march=pentium4'])):
        calibration.flags(flags)
        options[label] = [f for f in base if f != '-march=i686' or not flags[0].startswith('-march=')]+flags
    return options


def compare(before, after):
    if set(before) != set(SYMBOLS) or set(after) != set(SYMBOLS):
        raise ReconError('expected all five matrix definitions')
    exact = sorted(s for s in SYMBOLS if after[s]['state'] == 'exact')
    gained = [s for s in exact if before[s]['state'] != 'exact']
    lost = sorted(s for s in SYMBOLS if before[s]['state'] == 'exact' and s not in exact)
    regressions = sorted({reason for s in SYMBOLS for reason in assessment.regressions(before[s], after[s])})
    return dict(exact=exact, gained=gained, lost=lost, regressions=regressions,
                improvement=bool(gained) and not lost and not regressions)


def _measure(config, folder, work, plan, image, targets, options):
    desc = deepcopy(plan['description'])
    profile = plan['profile']
    spec = dict(profile['spec'], options=options)
    desc['option_sets']['math'] = spec
    desc['units'][UNIT]['option_set'] = 'math'
    atomic_json(work/'build.json', desc)
    runtime = stream_stage.RUNTIME
    isolated = SimpleNamespace(root=work/'tree', original=config.original, kit_config=config)
    manifest = build.build(isolated, auto_plan.PROGRAM, units=[UNIT, runtime], description=work/'build.json',
                           manifest=work/'manifest.json', cache=folder/'objects')
    if manifest['program_sha256'] != profile['program_sha256'] or build.judge_hash() != profile['judge_sha256']:
        raise ReconError('changed Mat3 judge or original')
    objects = {}
    for row in manifest['units']:
        key = row['unit']
        inputs = profile['spec'] if key == runtime else spec
        if (row['status'] not in (('library',) if key == runtime else ('built', 'cached'))
                or row['identity'] != dict(profile['identity'], options=inputs)):
            raise ReconError('unavailable Mat3 build '+key+' '+row.get('reason', ''))
        for path, entry in row.get('dependencies', {}).items():
            if entry == 'kit' and not path.startswith('/checkout/'):
                continue
            name = path.removeprefix('/checkout/')
            if name not in plan['files'] or entry != dict(path=path, sha256=plan['files'][name]):
                raise ReconError('unexpected Mat3 dependency')
        obj = ELF.read(row['object'])
        if (sha256(obj.data).hexdigest() != row['sha256']
                or key == runtime and row['sha256'] != stream_units.CRT_SHA):
            raise ReconError('changed Mat3 input object')
        objects[key] = obj
    obj = objects[UNIT]
    provider = (int(runtime.split(':')[1]), objects[runtime])
    judge, report, _ = run_unit(image, obj, int(UNIT.split(':')[1]), runtime=provider)
    stream_units.runtime_proof(image, provider, report)
    results = {}
    for sid, target in targets.items():
        row = assessment.from_report(image, obj, target, judge, report, runtime=provider)
        results[sid] = dict(row, original_size=target.size, candidate_size=obj.function(target.name).size)
    return report['object_sha256'], results


def _correction(config, folder, work, plan, image, targets, options, baseline):
    """Replay the separate source hypothesis after the fixed settings test."""
    revised = deepcopy(plan)
    path = plan['units'][UNIT]
    staged = work/'tree'/path
    atomic_bytes(staged, candidate(staged.read_text(encoding='utf-8')).encode())
    revised['files'][path] = OUTPUT_SHA
    if comparison.source_inputs(work/'tree') != revised['files']:
        raise ReconError('changed Mat3 candidate snapshot')
    obj, rows = _measure(config, folder, work, revised, image, targets, options)
    result = dict(source_sha256=OUTPUT_SHA, object_sha256=obj, options=options, results=rows,
                  **compare(baseline, rows))
    atomic_json(folder/'corrected.json', result)


def diagnose(config):
    root = auto_plan.folder(config)
    plan = json.loads((root/'plan.json').read_bytes())
    if digest(plan) != PLAN or comparison.source_inputs(root/'baseline') != plan['files']:
        raise ReconError('changed frozen Mat3 plan or tree')
    image = ELF.read(config.original(auto_plan.PROGRAM))
    if sha256(image.data).hexdigest() != plan['profile']['program_sha256']:
        raise ReconError('changed Mat3 original')
    layout = {(r['symbol_table'], r['symbol_index']): r for r in derive(image)[0]}
    targets = {sid: assessment.resolve(image, UNIT, sid, layout=layout) for sid in SYMBOLS}
    options = settings(plan['profile']['spec']['options'])
    folder = build.tree_path(config.root, 'state/auto-math')
    if folder.resolve() != folder:
        raise ReconError('linked Mat3 diagnostic folder')
    inputs = dict(plan=PLAN, unit=UNIT, symbols=list(SYMBOLS), options=options, constraints=CONSTRAINTS)
    atomic_json(folder/'inputs.json', inputs)
    trials = {}
    with calibration.workspace(config) as temp:
        work = Path(temp)
        for name in plan['files']:
            atomic_bytes(work/'tree'/name, (root/'baseline'/name).read_bytes())
        if comparison.source_inputs(work/'tree') != plan['files']:
            raise ReconError('changed Mat3 snapshot')
        for label, flags in options.items():
            obj, results = _measure(config, folder, work, plan, image, targets, flags)
            if label == 'baseline':
                if obj != BASELINE_OBJECT:
                    raise ReconError('Mat3 baseline did not reproduce')
                baseline = results
            summary = compare(baseline, results)
            atomic_json(folder/(label+'.json'), dict(object_sha256=obj, results=results, **summary))
            rows = {s: {k: row[k] for k in ('state', 'percentage', 'original_size', 'candidate_size')}
                    for s, row in results.items()}
            trials[label] = dict(object_sha256=obj, checks=rows, **summary)
        _correction(config, folder, work, plan, image, targets, options['sse-387'], baseline)
    report = dict(inputs=inputs, trials=trials, improvements=[k for k, v in trials.items() if v['improvement']])
    atomic_json(folder/'report.json', report)
    return report


if __name__ == '__main__':
    print(dumps(diagnose(Config('.'))), end='')
