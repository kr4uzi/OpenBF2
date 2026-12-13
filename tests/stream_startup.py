"""Replay the two stream startup comparisons with and without the kit's crtbegin.o."""
import argparse
import json
from pathlib import Path
import sys
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from match import ELF
from match.unit import compare_unit
from recon import build, calibration, retail, stream_units, type_check, types
from recon.config import Config, ReconError
from recon.stream_units import HANDLE, INIT, KIT
from recon.type_evidence import key, unique
from recon.util import digest, dumps, file_hash


UNITS = {'33:4509': 'StreamUtil.cpp', '33:4677': 'MemStream.cpp'}


def require(value, reason):
    if not value:
        raise ValueError(reason)


def _objects(config, saved, program, pin):
    inputs, result = saved['inputs'], saved['result']
    doc, rows = inputs['manifest'], result['builds']
    search = SimpleNamespace(config=config, doc=doc, inputs=inputs, fingerprint=digest(inputs))
    require(saved['fingerprint'] == digest([search.fingerprint, result])
            and doc['program'] == retail.LINUX and doc['program_sha256'] == pin
            and inputs['judge_sha256'] == build.judge_hash() and doc['kit'] == KIT
            and len(rows) == 9 and UNITS.keys() <= rows.keys() == doc['units'].keys()
            and result['status'] in ('measured', 'validated'), 'unexpected stream measurement')
    names = calibration.records_for(program, doc)
    spec = calibration.spec(search, doc)
    require(all(names[k] == v for k, v in UNITS.items()) and result['spec'] == spec,
            'different stream inputs')
    for unit, row in rows.items():
        path = doc['units'][unit]
        require('failure' not in row and row['identity'] == dict(inputs['identity'], options=spec)
                and row['source'] == '/checkout/'+path
                and row['dependencies'][row['source']]['sha256'] == doc['pins'][path],
                'changed build identity or source '+unit)
    objects = type_check._objects(search, result)
    current = calibration.toolchain(config, doc, program)
    require(all(inputs[k] == v for k, v in current.items())
            and all(calibration.stamped(objects[k], current['comment']) for k in UNITS),
            'compiler identity changed')
    return objects


def _symbol(image, name, scope=None):
    return unique([s for s in image.symtab if s.name == name and (scope is None or s.scope == scope)], name)


def _runtime(image, obj):
    start = _symbol(image, '__DTOR_LIST__')
    end = _symbol(image, '__DTOR_END__')
    require(start.file == end.file == 'crtstuff.c' and start.scope != end.scope, 'unexpected runtime records')
    report, _ = compare_unit(image, obj, file_record=start.scope[1])
    data, dtors = [unique([c for c in report['contributions'] if c['input_name'] == name], name)
                   for name in ('.data', '.dtors')]
    entry = unique([r for r in report['checks'] if r['check'] == 'data' and r['name'] == '.data'], '.data')
    label = unique([r for r in report['checks'] if r['check'] == 'data' and r['name'] == 'p.0'], 'p.0')
    handle, definition = _symbol(image, HANDLE), _symbol(obj, HANDLE)
    pointer = _symbol(image, 'p.0', start.scope)
    located = unique(report['localized_symbols'], HANDLE)
    require(located['symbol']['index'] == handle.index and located['state'] == 'exact'
            and definition.binding == 1 and handle.binding == 0 and definition.visibility == handle.visibility == 2
            and definition.kind == handle.kind == 1 and definition.size == handle.size == definition.value == 0
            and data['input_section'] == definition.section and data['section'] == handle.section == pointer.section
            and data['start'] == handle.value == pointer.value-4 and data['size'] == 8
            and data['state'] == entry['state'] == 'exact' and label['state'] == 'unverified'
            and report['state'] == 'incomplete',
            'unexpected runtime data or handle')
    # p.0 points just past the input sentinel. Compare the arithmetic separately.
    rel = unique(obj.relocations[definition.section], 'runtime data field')
    raw = obj.bytes(definition.section, 0, data['size'])
    linked = image.bytes(*image.at(data['start'], data['size']), data['size'])
    addend = int.from_bytes(raw[4:], 'little')
    proof = entry.get('section_end', {})
    require(proof.get('anchor') == start.name and proof.get('target') == end.name
            and proof.get('place') == pointer.value and proof.get('offset') == addend
            and dtors['state'] == 'exact' and dtors['start'] == start.value
            and dtors['section'] == start.section == end.section and dtors['size'] == addend == 4
            and rel.kind == 1 and rel.offset == _symbol(obj, 'p.0').value == 4
            and rel.symbol.kind == 3 and rel.symbol.section == dtors['input_section'] and rel.symbol.value == 0
            and linked[:4] == raw[:4] == bytes(4)
            and int.from_bytes(linked[4:], 'little') == start.value+addend == end.value,
            'unexpected runtime pointer or destructor list')
    return dict(unit_state=report['state'], object_sha256=report['object_sha256'], unit=report['unit'],
                handle=located, data=data, dtors=dtors, section_end=proof, pointer_label=label,
                pointer=dict(name='p.0', offset=rel.offset, kind='R_386_32', target='.dtors',
                             addend=addend, one_past=True, end_symbol=key(end)))


def _stream(image, obj, unit, runtime):
    index = int(unit.split(':')[1])
    report, _ = compare_unit(image, obj, file_record=index)
    f = stream_units.startup(report)
    field = unique(f['differing_relocations'], 'startup residual')
    ref, fn = _symbol(obj, HANDLE), _symbol(obj, INIT)
    original = _symbol(image, INIT, (f['original']['table'], report['unit']['index']))
    require(f['state'] == 'different' and not f['differing_plain_bytes']
            and f['original_size'] == f['candidate_size'] == 66
            and field == dict(kind='R_386_32', offset=45, state='different',
                              candidate_target=HANDLE, original_target=HANDLE)
            and ref.kind == ref.section == ref.value == 0 and ref.binding == 1
            and obj.bytes(fn.section, fn.value+field['offset'], 4) == bytes(4)
            and original.index == f['original']['index'] and original.file == UNITS[unit]
            and int.from_bytes(image.bytes(*image.at(original.value+field['offset'], 4), 4), 'little')
            == _symbol(image, HANDLE).value, 'unexpected startup residual')
    assisted, _ = compare_unit(image, obj, file_record=index, runtime=runtime)
    proof = stream_units.runtime_proof(image, runtime, assisted)
    matched = stream_units.startup(assisted)
    resolved = unique([r for r in matched['relocation_fields'] if r['offset'] == field['offset']], HANDLE)
    require(assisted['state'] == 'complete' and matched['state'] == 'exact' and matched['original'] == f['original']
            and resolved == dict(field, state='equal') and not matched['differing_relocations'],
            'runtime did not settle startup reference')
    return dict(unit_state=assisted['state'], object_sha256=assisted['object_sha256'], symbol=key(original),
                state=matched['state'], resolved=resolved, runtime=proof, report_sha256=digest(assisted),
                unaided=dict(unit_state=report['state'], state=f['state'], residual=field,
                             differing_plain_bytes=f['differing_plain_bytes'], report_sha256=digest(report)))


def _check_replay(folder, saved, streams):
    report = json.loads((folder/'report.json').read_bytes(), object_pairs_hook=types.unique)
    require(report['scope'] == 'isolated' and report['status'] == 'measured' and not report['failures']
            and report['judge_sha256'] == saved['inputs']['judge_sha256'] == build.judge_hash()
            and report['measurements'][1] == digest(saved['result'])
            and file_hash(folder/'runtime/crtbegin.o') == stream_units.CRT_SHA,
            'stale stream comparison')
    for unit, row in streams.items():
        name = UNITS[unit]+'.json'
        require(report['runtime'] == row['runtime']
                and file_hash(folder/name) == row['report_sha256']
                and file_hash(folder/'unaided'/name) == row['unaided']['report_sha256'],
                'stream replay differs from saved unit reports')


def collect(config, path):
    saved = json.loads(path.read_bytes(), object_pairs_hook=types.unique)
    image, pin = retail._original(config, retail.LINUX, ELF)
    objects = _objects(config, saved, image, pin)
    runtime = stream_units.runtime_object(config, image)
    proof = _runtime(image, runtime[1])
    streams = {u: _stream(image, objects[u], u, runtime) for u in UNITS}
    _check_replay(path.parent.parent, saved, streams)
    return dict(scope='Isolated stream objects and the independently compared runtime contribution.',
                program_sha256=pin, measurement=saved['fingerprint'], identity=saved['inputs']['identity'],
                judge_sha256=saved['inputs']['judge_sha256'], runtime=proof, streams=streams)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--measurement', required=True, type=Path)
    args = parser.parse_args()
    try:
        print(dumps(collect(Config(Path(__file__).resolve().parents[1]), args.measurement)), end='')
    except (OSError, KeyError, TypeError, ValueError, ReconError) as exc:
        parser.error(str(exc))
