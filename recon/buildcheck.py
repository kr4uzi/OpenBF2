"""Mini target exercising the build cache and standalone program ledger in a kit."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace

from match import ELF
from . import build, unitcheck
from .util import atomic_json

from match import all as judge


def run(config, kit, compiler, program_bytes):
    checks = []
    work_cache = config.root/'cache/work'; work_cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='mini-', dir=work_cache) as temporary:
        root = Path(temporary)
        program_path = root/'program'; program_path.write_bytes(program_bytes)
        mini = SimpleNamespace(root=root, original=lambda name: program_path, kit_config=config)
        for path in (config.root/'tests/fixtures/unit').iterdir():
            if path.suffix in ('.h', '.cpp'):
                (root/path.name).write_bytes(path.read_bytes())
        desc = build.refresh(ELF(program_bytes))
        desc['option_sets']['fixture'] = dict(kit=kit, compiler=compiler, options=unitcheck.OPTIONS, includes=[])
        desc['defaults'] = {'c': 'fixture', 'c++': 'fixture'}
        for unit in desc['units'].values(): unit['source'] = unit['name']
        description = root/'build.json'; atomic_json(description, desc)
        def compile_target():
            return build.build(mini, 'mini', description=description)
        def measurement(manifest):
            return judge.measure(ELF(program_bytes), manifest['units'])
        base = compile_target(); measured = measurement(base)
        ledger, units = root/'ledger.csv', root/'units.csv'
        judge.atomic_text(ledger, judge.csv_text(measured['ledger'], judge.LEDGER_FIELDS))
        judge.atomic_text(units, judge.csv_text(measured['units'], judge.UNIT_FIELDS))
        checks.append(('mini base functions exact, units complete, joint closed',
                       bool(measured['ledger']) and all(r['state'] == 'exact' for r in measured['ledger']) and
                       all(r['verdict'] == 'complete' for r in measured['units']) and measured['joint']['state'] == 'closed'))
        cached = compile_target()
        checks.append(('mini second build cached with identical digests',
                       all(r['status'] == 'cached' for r in cached['units']) and
                       [r['sha256'] for r in base['units']] == [r['sha256'] for r in cached['units']]))
        def gate(manifest):
            file = root/'manifest.json'; atomic_json(file, manifest)
            arguments = SimpleNamespace(program=str(program_path), manifest=str(file), ledger=str(ledger),
                                        units=str(units), progress=None, check=True, json=False)
            with redirect_stdout(io.StringIO()) as output:
                code = judge.run(arguments)
            return code, output.getvalue()
        checks.append(('mini base ledger check exits 0', gate(base)[0] == 0))
        source = root/'alpha.cpp'; original = source.read_bytes()
        source.write_bytes(original.replace(b'int unit_one(int x) { return x + 1; }',
                                            b'int unit_one(int x) { return x + 9; }'))
        changed_manifest = compile_target()
        changed = measurement(changed_manifest)
        changed_rows = [(a, b) for a, b in zip(measured['ledger'], changed['ledger']) if a != b]
        alpha = next(k for k, v in desc['units'].items() if v['name'] == 'alpha.cpp')
        checks.append(('mini changed function near below 100, unit different, other rows unchanged',
                       len(changed_rows) == 1 and 'unit_one' in changed_rows[0][1]['name'] and
                       changed_rows[0][1]['state'] == 'near' and changed_rows[0][1]['percentage'] < 100 and
                       next(r for r in changed['units'] if r['unit'] == alpha)['verdict'] == 'different' and
                       all(a == b for a, b in zip(measured['units'], changed['units']) if a['unit'] != alpha)))
        gate_code, findings = gate(changed_manifest)
        checks.append(('mini changed ledger check exits 1 and names unit_one',
                       gate_code == 1 and 'unit_one' in findings))
        source.write_bytes(original)
        desc['units'][alpha]['source'] = ''; atomic_json(description, desc)
        absent = measurement(compile_target())
        checks.append(('mini absent source todo and joint partial naming record',
                       all(r['state'] == 'todo' for r in absent['ledger'] if r['unit'] == alpha) and
                       absent['joint']['state'] == 'partial' and
                       any(r['unit'] == alpha for r in absent['joint']['uncovered'])))
        desc['units'][alpha]['source'] = 'alpha.cpp'; atomic_json(description, desc)
        source.write_bytes(original+b'\nthis is a compile error\n')
        failed = compile_target()
        checks.append(('mini compile error failed, other units cached',
                       all(r['status'] == ('failed' if r['unit'] == alpha else 'cached') for r in failed['units'])))
        source.write_bytes(original); compile_target()
        header = root/'shared.h'; header.write_bytes(header.read_bytes()+b'\n/* dependency check */\n')
        rebuilt = compile_target()
        users = {k for k, v in desc['units'].items() if v['name'] != 'omega.cpp'}
        checks.append(('mini header change rebuilds exactly its users',
                       all(r['status'] == ('built' if r['unit'] in users else 'cached') for r in rebuilt['units'])))
    return checks, '\n## Mini target\n\n'+''.join(
        f'- {label}: {"PASS" if ok else "FAIL"}.\n' for label, ok in checks)
