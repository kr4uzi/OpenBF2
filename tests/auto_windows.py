"""Compile the marked pilot baseline once and replay provisional Windows comparisons.

Run PYTHONPATH=. python3 -B tests/auto_windows.py --compile for the first run.
Omit --compile for an offline replay against the pinned originals and saved objects.
Use --portable separately for the three-unit header compatibility control.
Exit 1 reports failed compilations even when their offline replay agrees.
"""
import argparse
from collections import Counter, defaultdict
from difflib import unified_diff
from hashlib import sha256
import json
from pathlib import Path
import re

from match.coff import COFF
from match.pe import PE
from match.windows import compare
from recon import build, retail
from recon.config import Config, ReconError
from recon.util import atomic_bytes, atomic_json, digest, dumps
from recon.auto_windows_build import objects
from three_windows import FILES, UNITS
from windows_pilot import read_input, summary, unique_keys


def baseline(root):
    """Use the same marked files and symbol population as the Linux baseline."""
    base = root/'state/auto'
    plan = json.loads(read_input(base/'plan.json'), object_pairs_hook=unique_keys)
    units = plan['units']
    pilot = plan['pilot']
    files = {}
    if plan.get('version') != 1 or len(pilot) != 100 or len({r['symbol'] for r in pilot}) != 100 or len(units) != 8:
        raise ValueError('unexpected pilot population')
    if set(units) != {r['unit'] for r in pilot} or any(
            not re.fullmatch('33:[1-9][0-9]*', key) for key in [*units, *(r['symbol'] for r in pilot)]):
        raise ValueError('invalid pilot identities')
    for name, pin in plan['files'].items():
        if not name.startswith('src/'):
            raise ValueError('unexpected pilot input')
        path = build.tree_path(base/'baseline', name)
        data = read_input(path)
        if path.stat().st_nlink != 1 or sha256(data).hexdigest() != pin:
            raise ValueError('changed marked pilot source '+name)
        files[name[4:]] = data
    if (len(files) > 512 or sum(map(len, files.values())) > 16*1024*1024
            or any(path not in plan['files'] or not path.endswith('.cpp') for path in units.values())):
        raise ValueError('invalid pilot translation units')
    for task in pilot:
        unit, sid = task['unit'], task['symbol']
        record = plan['description']['units'][unit]
        marker = 'slot_'+sid.replace(':', '_')
        content = files[units[unit][4:]]
        if (record['source'] != units[unit] or record['bodies'].get(sid) != marker
                or any(content.count(f'/* {label}:{marker} */'.encode()) != 1 for label in ('recon', 'end'))):
            raise ValueError('missing or misplaced baseline slot '+sid)
    return plan, files


def observations(pe, report, plan, data):
    """Associate selected symbols by original identity, never by the candidate score."""
    if report['summary']['conflicts'] or report['program_sha256'] != sha256(pe.data).hexdigest():
        raise ValueError('inconsistent original method evidence')
    hints = dumps(retail.ranges(report)).encode()
    claims = defaultdict(list)
    for name, row in report['methods'].items():
        if row['state'] != 'corroborated':
            continue
        method = report['declarations']['methods'][name]
        if method['state'] != 'unique' or len(method['candidates']) != 1:
            continue
        target, = method['candidates']
        if row['linux_symbol'] != target['symbol']:
            raise ValueError('contradictory original identity')
        claims[target['unit'], target['symbol']].append(name)
    objects_by_unit, failed = {}, {}
    for unit, source in plan['units'].items():
        key = Path(source).stem+'.obj'
        if key not in data:
            failed[unit] = 'compilation failed'
            continue
        try:
            objects_by_unit[unit] = COFF(data[key])
        except ValueError as error:
            failed[unit] = 'unsupported COFF: '+str(error)
    rows = []
    for task in plan['pilot']:
        unit, symbol = task['unit'], task['symbol']
        names = claims[unit, symbol]
        if len(names) != 1 or unit in failed:
            rows.append(dict(unit=unit, symbol=symbol, state='unverified', percentage=None,
                             reason=failed.get(unit, 'no unique independent retail range'),
                             relocation_fields=[]))
            continue
        name, = names
        (row,), status = compare(pe, objects_by_unit[unit], name=name, hints=hints)
        if row['name'] != name or status not in (1, 2) or row['verified_boundary'] or row['state'] == 'exact':
            raise ValueError('unexpected verified result for a provisional range')
        rows.append(dict(row, unit=unit, symbol=symbol))
    return dict(summary=summary(rows), rows=rows, failures=failed,
                skipped=dict(Counter(r['reason'] for r in rows if r['percentage'] is None)),
                hints_sha256=sha256(hints).hexdigest(), discovery_sha256=digest(report))


def portable_control(plan, files):
    """Apply the earlier compatibility reduction only in its three-unit scope."""
    from three_inputs import portable
    source = {key: files[key].decode() for key in FILES}
    modified = portable(source)
    changed = {name for name in source if source[name] != modified[name]}
    if changed != {'Platform/X87Compat.h', 'Game/Common/PlayerActionArithmetic.h'}:
        raise ValueError('unexpected compatibility edits')
    patch = ''.join(line for path in sorted(changed)
                    for line in unified_diff(source[path].splitlines(True), modified[path].splitlines(True),
                                             'a/src/'+path, 'b/src/'+path))
    units = {k: value for k, value in plan['units'].items() if value.removeprefix('src/') in UNITS}
    pilot = [r for r in plan['pilot'] if r['unit'] in units]
    return dict(units=units, pilot=pilot), {k: text.encode() for k, text in modified.items()}, patch.encode()


def run(config, *, compile=False, portable=False):
    plan, files = baseline(config.root)
    # Discover original ranges before reading any candidate code from an object.
    report = retail.discover(config)
    pe = PE.read(config.original(retail.PROGRAM))
    if (plan['profile']['program'] != report['linux_program']
            or plan['profile']['program_sha256'] != report['linux_sha256']):
        raise ValueError('pilot targets a different Linux original')
    selected = plan
    if portable:
        selected, files, delta = portable_control(plan, files)
    units = [name.removeprefix('src/') for name in sorted(selected['units'].values())]
    folder, record, data = objects(config, files, units, compile=compile)
    comparison = observations(pe, report, selected, data)
    if baseline(config.root)[0] != plan:
        raise ValueError('pilot plan changed during comparison')
    result = dict(scope='provisional', program=retail.PROGRAM, program_sha256=report['program_sha256'],
                  linux_sha256=report['linux_sha256'], plan_sha256=digest(plan), judge=build.judge_hash(),
                  compilation_sha256=digest(record), compiled=len(data), attempted=len(units),
                  limits=['No trusted retail PDB was supplied. All retail ranges are provisional.',
                          'Only independent, unique cross-platform declarations with ranges can be scored.',
                          'No Windows compiler settings, function identity or unit completeness are certified.'],
                  **comparison)
    if portable:
        result.update(scope='provisional three-unit compatibility control',
                      header_delta_sha256=sha256(delta).hexdigest())
        result['limits'].append('Two headers differ from the frozen baseline. All marked bodies are unchanged.')
        if compile:
            atomic_bytes(folder/'headers.patch', delta)
        elif read_input(folder/'headers.patch') != delta:
            raise ValueError('changed compatibility delta')
    return folder, result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compile', action='store_true', help='compile the selected marked units once')
    parser.add_argument('--portable', action='store_true', help='separate three-unit header compatibility control')
    args = parser.parse_args()
    try:
        config = Config(Path.cwd())
        folder, result = run(config, compile=args.compile, portable=args.portable)
        path = folder/'observations.json'
        if args.compile:
            atomic_json(path, result)
        elif json.loads(read_input(path), object_pairs_hook=unique_keys) != result:
            raise ValueError('replayed Windows observations differ')
        print(dumps(dict(report=path.relative_to(config.root).as_posix(),
                         **{k: v for k, v in result.items() if k != 'rows'})), end='')
    except (OSError, ValueError, KeyError, TypeError, ReconError) as error:
        parser.error(str(error))
    return int(bool(result['failures']))


if __name__ == '__main__':
    raise SystemExit(main())
