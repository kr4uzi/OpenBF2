"""Read-only header inventory and replay of one local, pinned two-unit experiment."""
from collections import Counter, defaultdict
import csv
from hashlib import sha256
import io
import json
import posixpath
import re
import subprocess
import sys

import prepare_game as game
from match import ELF
from match.unit import run_unit
from recon import assessment, build, calibration
from recon.config import Config
from recon.util import atomic_bytes, atomic_json, digest, file_hash

ROOT = game.ROOT
PREFIX = game.reference.PREFIX
REVISION = game.reference.REVISION
HEADER_SUFFIXES = ('.h', '.hh', '.hpp', '.hxx', '.inl')


def originals():
    """Read the pinned git tree without depending on a reference worktree."""
    suffixes = tuple(s.encode() for s in HEADER_SUFFIXES)
    output = subprocess.check_output(['git', 'ls-tree', '-r', '-z', REVISION, '--', PREFIX], cwd=ROOT)
    result = {}
    with subprocess.Popen(['git', 'cat-file', '--batch'], cwd=ROOT, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as git:
        for row in output.split(b'\0'):
            if not row or not row.lower().endswith(suffixes):
                continue
            entry, path = row.decode().split('\t', 1)
            mode, kind, blob = entry.split()
            if not mode.startswith('100') or kind != 'blob':
                raise ValueError('not a regular header '+path)
            git.stdin.write((blob+'\n').encode())
            git.stdin.flush()
            key, kind, size = git.stdout.readline().decode().split()
            data = git.stdout.read(int(size))
            if (key, kind, len(data), git.stdout.read(1)) != (blob, 'blob', int(size), b'\n'):
                raise ValueError('invalid blob '+path)
            result[path.removeprefix(PREFIX)] = data
        git.stdin.close()
        if git.wait():
            raise ValueError('cannot read pinned headers')
    return result


def quoted_closure(name, sources, used):
    """Conservative lexical check. Count only quoted project includes."""
    todo, seen = [name], set()
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        seen.add(path)
        if path not in used or path not in sources or used[path] != sha256(sources[path]).hexdigest():
            return False
        for raw in re.findall(rb'^\s*#\s*include\s*"([^"\n]+)"', sources[path], re.M):
            header = raw.decode().replace('\\', '/')
            local = posixpath.normpath(posixpath.join(posixpath.dirname(path), header))
            todo.append(local if local in sources else header)
    return True


def findings(report, provisional, sizes):
    """Keep symbol identities and conditional evidence separate from header attribution."""
    for group in ('checks', 'header_copies'):
        for check in report[group]:
            if check['check'] != 'headers':
                continue
            comparison = check.get('function', {})
            original = comparison.get('original') or check.get('symbol')
            if not original or 'address' not in original:
                continue
            key = original['table'], original['index']
            state = check['state']
            if state == 'exact' and (key in provisional or comparison.get('state') != 'exact'):
                state = 'conditional'
            yield dict(symbol='%s:%s' % key, name=check['name'], address=original['address'],
                       size=sizes[key], group=group, state=state)


def replay(study):
    if not re.fullmatch('[0-9a-f]{64}', study):
        raise ValueError('expected a study digest')
    folder = ROOT/'state/calibration'/study
    inputs = json.loads((folder/'inputs.json').read_bytes())
    doc = inputs['manifest']
    if (digest(inputs) != study or inputs['judge_sha256'] != build.judge_hash()
            or inputs['calibration_sha256'] != file_hash(calibration.__file__)
            or inputs['build_sha256'] != file_hash(build.__file__)
            or doc != json.loads((ROOT/'cache/game98.json').read_bytes())):
        raise ValueError('changed study inputs or judge')
    for name, pin in doc['pins'].items():
        if file_hash(build.tree_path(ROOT, name)) != pin:
            raise ValueError('changed input '+name)
    original = Config(ROOT).original(doc['program'])
    program = ELF.read(original)
    if sha256(program.data).hexdigest() != doc['program_sha256']:
        raise ValueError('changed program')
    saved = json.loads((folder/'1.json').read_bytes())
    result = saved['result']
    if (saved['fingerprint'] != digest([study, '1', result]) or result['status'] != 'measured'
            or set(result['builds']) != set(game.reference.UNITS)):
        raise ValueError('incomplete or changed experiment')
    sizes = {(s.table, s.index): s.size for s in program.symtab}
    units = {}
    for unit, row in result['builds'].items():
        paths = ROOT/'cache/calibration'/study/unit.replace(':', '-')
        obj = next((p for p in paths.glob('*/unit.o') if file_hash(p) == row['sha256']), None)
        if not obj:
            raise ValueError('missing object for '+unit)
        candidate = ELF.read(obj)
        if sha256(candidate.data).hexdigest() != row['sha256']:
            raise ValueError('changed object')
        judge, report, _ = run_unit(program, candidate, int(unit.split(':')[1]))
        used = {}
        for name, dep in row['dependencies'].items():
            if name.startswith('/checkout/'+game.BASE+'/') and name.lower().endswith(HEADER_SUFFIXES):
                if dep['sha256'] != doc['pins'][name.removeprefix('/checkout/')]:
                    raise ValueError('dependency differs from pin '+name)
                used[name.removeprefix('/checkout/'+game.BASE+'/')] = dep['sha256']
        units[unit] = dict(sha256=row['sha256'], state=report['state'], used=used,
                           checks=list(findings(report, assessment._unsettled(judge, report), sizes)))
    return dict(study=study, experiment='1', units=units, options=result['spec'], program=doc['program_sha256'])


def inventory(sources, ledger, units):
    ties = defaultdict(list)
    for row in ledger:
        path = row['file'].removeprefix(PREFIX)
        if row['file'].startswith(PREFIX) and path in sources:
            ties[path].append(row)
    for name, data in sorted(sources.items()):
        reference = sha256(data).hexdigest()
        contexts = {u: x for u, x in units.items() if name in x['used']}
        same = [u for u, x in contexts.items() if x['used'][name] == reference]
        closed = [u for u in same if quoted_closure(name, sources, contexts[u]['used'])]
        addresses = {(int(r['address'], 0), int(r['size'])) for r in ties[name]}
        linked = [u+'/'+c['symbol']+'='+c['state'] for u, x in contexts.items() for c in x['checks']
                  if (c['address'], c['size']) in addresses]
        yield dict(path=name, tree='external' if name.startswith('External/') else 'project',
                   reference_sha256=reference, prior_rows=len(ties[name]),
                   prior_done=sum(r['status'] == 'done' for r in ties[name]),
                   included_by=' '.join(contexts), unchanged_in=' '.join(same),
                   unchanged_quoted_tree_in=' '.join(closed), prior_address_checks=' '.join(linked))


def main(study):
    evidence = replay(study)
    ledger = subprocess.check_output(['git', 'cat-file', 'blob', REVISION+':docs/tracks/bf2/ledger.csv'], cwd=ROOT)
    evidence.update(reference=REVISION, ledger_sha256=sha256(ledger).hexdigest())
    rows = list(inventory(originals(), csv.DictReader(io.StringIO(ledger.decode())), evidence['units']))
    out = io.StringIO()
    writer = csv.DictWriter(out, fieldnames=list(rows[0]), lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    atomic_bytes(ROOT/'state/header-audit.csv', out.getvalue().encode())
    atomic_json(ROOT/'state/header-evidence.json', evidence)
    for tree in ('project', 'external'):
        subset = [r for r in rows if r['tree'] == tree]
        print(tree, len(subset), {key: sum(bool(r[key]) for r in subset) for key in
                                 ('prior_rows', 'included_by', 'unchanged_in', 'unchanged_quoted_tree_in',
                                  'prior_address_checks')})
    for unit, result in evidence['units'].items():
        print(unit, result['state'], dict(Counter(c['state'] for c in result['checks'])))


if __name__ == '__main__':
    main(sys.argv[1])
