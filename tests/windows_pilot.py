"""Compare the saved three-unit Windows objects against provisional retail ranges offline."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re

from match.coff import COFF
from match.pe import PE
from match.windows import compare
from recon import kitproof
from recon.config import Config, ReconError
from recon.util import digest, dumps, file_hash
from three_windows import KIT, ROOTFS, UNITS, candidate, compile_command


PROGRAM = 'bf2-w32ded'
METHODS = {'Mat3': 5, 'ActionBuffer': 8, 'Vote': 14}
HINTS_SHA256 = 'ab0d58d19141ec602adeba272e2fac72b584256eaa629172c60dac1b7709fb3b'


def read_input(path):
    if path.resolve() != path or not path.is_file() or path.stat().st_size > 1024*1024:
        raise ValueError('missing, linked or oversized pilot input: '+path.name)
    return path.read_bytes()


def unique_keys(pairs):
    if len(dict(pairs)) != len(pairs):
        raise ValueError('duplicate key in compilation record')
    return dict(pairs)


def saved_objects(root, sources):
    key = digest(sources)
    folder = root/'state/win-three'/key
    record = read_input(folder/'results.json')
    saved = json.loads(record, object_pairs_hook=unique_keys)
    hashes = {name: sha256(text.encode()).hexdigest() for name, text in sources.items()}
    if not isinstance(saved, dict) or saved.get('candidate') != key or saved.get('sources') != hashes:
        raise ValueError('candidate or source hashes do not match saved compilation')
    pins = {name: file_hash(root/'toolchains'/KIT/name) for name in ('lock', 'expect.toml', 'media.lock')}
    identity = saved.get('identity')
    if (saved.get('pins') != pins or not isinstance(identity, dict)
            or set(identity) != {'kit', 'rootfs', 'image'} or identity['kit'] != KIT
            or identity['rootfs'] != ROOTFS or saved.get('rootfs', ROOTFS) != ROOTFS
            or not isinstance(identity['image'], str) or not re.fullmatch('[0-9a-f]{64}', identity['image'])):
        raise ValueError('kit inputs or identity do not match saved compilation')
    records = saved.get('compiles')
    if not isinstance(records, list) or len(records) != len(UNITS):
        raise ValueError('expected three saved compilations')
    objects = {}
    for unit, row in zip(UNITS, records):
        if (not isinstance(row, dict) or row.get('unit') != unit or row.get('command') != compile_command(unit)
                or type(row.get('status')) is not int or row['status'] != 0):
            raise ValueError('missing, changed or failed compilation for '+unit)
        group = Path(unit).stem
        data = read_input(folder/(group+'.obj'))
        if (type(row.get('bytes')) is not int or row['bytes'] != len(data)
                or row.get('sha256') != sha256(data).hexdigest()):
            raise ValueError('object size or digest mismatch for '+unit)
        if row.get('comp_id') != [96, 3077] or kitproof.comp_id(data) != (96, 3077):
            raise ValueError('wrong compiler identity for '+unit)
        objects[group] = COFF(data)
    return objects, sha256(record).hexdigest(), identity


def summary(rows):
    fields = Counter(field['state'] for row in rows for field in row['relocation_fields'])
    scored = [row for row in rows if row['percentage'] is not None]
    states = Counter(row['state'] for row in rows)
    return dict(methods=len(rows), scored=len(scored), exact=states['exact'], states=dict(states),
                full_byte_agreement=sum(r['percentage'] == 100 for r in scored),
                equal_bytes=sum(r['equal_bytes'] for r in scored),
                scored_original_bytes=sum(r['original_size'] for r in scored),
                scored_candidate_bytes=sum(r['candidate_size'] for r in scored),
                relocation_fields={state: fields[state] for state in ('equal', 'different', 'unresolved')})


def run(config, name, *, discovered=False):
    if discovered:
        from recon import retail
        report = retail.discover(config)
        manifest = retail.ranges(report)
        population = report['declarations']['methods']
        if not manifest['functions'] or report['summary']['conflicts']:
            raise ValueError('no usable or conflicting discovered ranges')
        hints = dumps(manifest).encode()
    else:
        hints = read_input(config.root/'targets'/PROGRAM/'three-hints.json')
        if sha256(hints).hexdigest() != HINTS_SHA256:
            raise ValueError('changed pilot hints')
        manifest = json.loads(hints)
        population = manifest['functions']
    sources = candidate(config.root, name)
    objects, receipt, identity = saved_objects(config.root, sources)
    pe = PE.read(config.original(PROGRAM))
    if sha256(pe.data).hexdigest() != manifest['program_sha256']:
        raise ValueError('wrong retail program digest')

    groups, rows = {}, []
    for group, count in METHODS.items():
        obj = objects[group]
        names = sorted(n for n in population if group+'@hfe@dice@@' in n)
        if len(names) != count or any(len(obj.functions.get(n, ())) != 1 for n in names):
            raise ValueError('missing or ambiguous candidate method in '+group)
        methods = []
        for symbol in names:
            (row,), status = compare(pe, obj, name=symbol, hints=hints)
            if (row['name'] != symbol or status not in (1, 2) or row['state'] == 'exact'
                    or row['verified_boundary']):
                raise ValueError('unexpected comparison result for provisional range')
            methods.append(dict(row, group=group, status=status))
        groups[group] = dict(summary(methods), object_sha256=sha256(obj.data).hexdigest())
        rows.extend(methods)
    return dict(scope='provisional-windows-methods', program=PROGRAM, program_sha256=manifest['program_sha256'],
                hints_sha256=sha256(hints).hexdigest(), candidate=digest(sources), compilation_record_sha256=receipt,
                **(dict(discovery_sha256=digest(report)) if discovered else {}),
                identity=identity, groups=groups, summary=summary(rows), rows=rows,
                limits=['Method names and ranges in the retail image are hypotheses. Even 100% agreement is provisional.',
                        'Only the 27 listed methods are compared. No unit, compiler profile or ledger is validated.',
                        'The replay checks saved inputs and outputs against the local compilation record. '
                        'It does not rebuild the objects or independently inspect the recorded container image.'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--discovered', action='store_true', help='derive ranges from original images and headers')
    parser.add_argument('candidate', type=Path)
    args = parser.parse_args()
    try:
        report = run(Config(Path.cwd()), args.candidate, discovered=args.discovered)
    except (OSError, ValueError, ReconError, RecursionError) as error:
        parser.error(str(error))
    print(dumps(report), end='')
    return 2 if any(row['status'] == 2 for row in report['rows']) else 0


if __name__ == '__main__':
    raise SystemExit(main())
