"""Explain revealed lifetime misses in private builds without updating profile evidence."""
from copy import copy
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from recon import build, calibration, profiles
from recon.config import Config
from recon.util import atomic_bytes, atomic_json, digest, dumps, file_hash


CLASSES = {'33:2990': ('IObjectTemplate', 'm_weakRef'), '33:2996': ('IPlayer', 'm_weakControl')}


def revise(text, key, getter):
    name, member = CLASSES[key]
    ptr = 'WeakPtr<'+name+'>::Ctrl*'
    load = member if name == 'IPlayer' else 'static_cast<'+ptr+'>('+member+')'
    start = text.index('    '+ptr+' control =', text.index(name+'::~'+name+'()'))
    end = text.index('        if (control->refCount-- == 1)', start)
    # Read the member after invalidating the target, even in the deleting variant.
    text = (text[:start]+'    if ('+member+')\n    {\n        '+load+'->target = 0;\n'
            '        '+ptr+' control = '+load+';\n'+text[end:])
    if not getter:
        return text
    start = text.index('{', text.index(name+'::getWeakPtr()'))
    end = text.index('\n}', start)+2
    body = '''{
    typedef WeakPtr<CLASS> Handle;
    Handle::Ctrl* control = static_cast<Handle::Ctrl*>(FIELD);
    if (!control)
    {
        control = new Handle::Ctrl;
        control->refCount = 1;
        control->target = this;
        FIELD = control;
    }
    Handle result;
    result.m_ctrl = control;
    ++control->refCount;
    return result;
}'''
    return text[:start]+body.replace('CLASS', name).replace('FIELD', member)+text[end:]


def trial(study, saved, folder, getter):
    baseline = study.holdout
    search = copy(baseline)
    pins = dict(baseline.doc['pins'])
    if baseline.doc['units'].keys() != CLASSES.keys():
        raise ValueError('unexpected weak reference units')
    with calibration.workspace(search.config) as name:
        work = Path(name)
        calibration.snapshot(baseline, work/'tree')
        for key, path in baseline.doc['units'].items():
            target = build.tree_path(work/'tree', path)
            data = revise(target.read_text(), key, getter).encode()
            target.write_bytes(data)
            pins[path] = file_hash(target)
            atomic_bytes(folder/Path(path).name, data)
        search.doc = dict(baseline.doc, pins=pins)
        search.inputs = dict(baseline.inputs, manifest=search.doc, review=digest(saved))
        search.fingerprint = digest(search.inputs)
        result = calibration.measure(search, work, saved['spec'])
    if (result['status'] != 'measured' or result['checks'].keys() != saved['checks'].keys()
            or result['builds'].keys() != CLASSES.keys()):
        raise ValueError('incomplete review')
    for key, row in result['builds'].items():
        before = saved['builds'][key]
        source = before['source']
        deps = dict(before['dependencies'])
        deps[source] = dict(deps[source], sha256=pins[search.doc['units'][key]])
        if (row['identity'] != before['identity'] or row['source'] != source or row['dependencies'] != deps):
            raise ValueError('changed build or dependency '+key)
    for key, before in saved['checks'].items():
        if (before['state'] == 'exact' or not getter and baseline.dice[key]['kind'] == 'call') and (
                result['checks'][key] != before):
            raise ValueError('lost control '+key)
    atomic_json(folder/'measurement.json', dict(scope='review', inputs=search.inputs, result=result))
    misses = {s: dict(size=r['candidate_size'], original=r['original_size'], first=r['first_differing_offset'])
              for s, r in result['checks'].items() if r['state'] != 'exact'}
    return dict(counts=result['scores']['probes'], differences=misses)


def run(config):
    path = config.root/profiles._STREAM_PLAN
    study = profiles.prepare(config, profiles.plan(path), path=path)
    _, selection = profiles.ranking(study)
    saved = profiles.locked(study, selection, create=False) if selection else None
    if not saved or saved['selection'] != selection or saved['status'] != 'measured':
        raise ValueError('expected completed independent evaluation')
    folder = build.tree_path(config.root, 'state/stream-weak-review/'+study.key)
    if folder.resolve() != folder:
        raise ValueError('linked review folder')
    result = dict(scope='review', folder=str(folder.relative_to(config.root)), frozen=saved['holdout'])
    for label, getter in [('destructors', False), ('both', True)]:
        result[label] = trial(study, saved, folder/label, getter)
    if profiles.locked(study, selection, create=False) != saved:
        raise ValueError('changed independent evaluation')
    return result


if __name__ == '__main__':
    print(dumps(run(Config(Path(__file__).resolve().parents[1]))), end='')
