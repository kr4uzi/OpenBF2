"""Offline unit-fixture driver and independent linker-map layout truth checks."""
import hashlib
from pathlib import Path
import re

from match import ELF, Unusable
from match.layout import derive
from match.unit import compare_unit
from match.ownership import check_boundaries

FILES = ('alpha.cpp', 'beta.cpp', 'gamma.cpp', 'omega.cpp')
ORDERS = (FILES, ('gamma.cpp', 'omega.cpp', 'alpha.cpp', 'beta.cpp'))
OPTIONS = ['-O2', '-fno-inline', '-fno-exceptions', '-fno-rtti', '-fno-pic', '-fno-common',
           '-fno-use-cxa-atexit', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables']
# Each source change is compiled under the base file's spelling and scope.
VARIANTS = {
    'function_order': ('alpha.cpp', 'int unit_one(int x) { return x + 1; }\nint unit_two(int x) { return x + 2; }',
                       'int unit_two(int x) { return x + 2; }\nint unit_one(int x) { return x + 1; }', 'order'),
    'missing_function': ('alpha.cpp', 'int unit_one(int x) { return x + 1; }', 'extern int unit_one(int);', 'functions'),
    'missing_global_data': ('alpha.cpp', 'int alpha_gap_after = 103;', 'extern int alpha_gap_after;', 'data'),
    'extra_function': ('alpha.cpp', 'int unit_one(int x) { return x + 1; }',
                       'int unit_extra(int x) { return x + 9; }\nint unit_one(int x) { return x + 1; }', 'functions'),
    'table': ('alpha.cpp', '{ unit_one, unit_two }', '{ unit_two, unit_two }', 'data'),
    'data_order': ('beta.cpp', 'int unit_data_one __attribute__((aligned(16))) = 31;\nint unit_data_two __attribute__((aligned(16))) = 47;',
                   'int unit_data_two __attribute__((aligned(16))) = 47;\nint unit_data_one __attribute__((aligned(16))) = 31;', 'order'),
    'data_spacing': ('beta.cpp', 'int unit_data_two __attribute__((aligned(16))) = 47;',
                     'int unit_data_two = 47;', 'data'),
    'missing_bss_tail': ('alpha.cpp', 'static volatile int bss_end;', 'extern volatile int bss_end;', 'bss'),
    'missing_header': ('gamma.cpp', 'template int unit_only<int>(int);\ntemplate class UnitOnlyVirtual<int>;', '', 'headers'),
    'virtual_order': ('shared.h', 'virtual int first(int);\n    virtual int second(int);',
                      'virtual int second(int);\n    virtual int first(int);', 'types'),
    'static_object': ('gamma.cpp', 'static UnitStatic unit_static;', '', 'startup'),
    'string': ('beta.cpp', '"unit string"', '"changed string"', 'rodata'),
    'inline': ('shared.h', 'return x + 3;', 'return x + 8;', 'headers'),
}


def contributions(text):
    """Read input-section ranges from the allocated part of a GNU linker map."""
    if len(text.encode()) > 16*1024*1024:
        raise Unusable('layout truth map exceeds bound')
    if 'Linker script and memory map' not in text:
        raise Unusable('layout truth map has no allocated contribution list')
    text = text.split('Linker script and memory map', 1)[1]
    result, section = [], ''
    full = re.compile(r'^\s+(\.\S+)\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+(\S+\.o)\s*$')
    split = re.compile(r'^\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+(\S+\.o)\s*$')
    for line in text.splitlines():
        m = full.fullmatch(line)
        if m:
            section, address, size, obj = m.groups()
        elif (m := split.fullmatch(line)) and section:
            address, size, obj = m.groups()
        else:
            section = line.strip() if re.fullmatch(r'\s+\.\S+\s*', line) else ''
            continue
        size, address = int(size, 16), int(address, 16)
        if size:
            result.append(dict(section=section, address=address, size=size, object=Path(obj).name))
        section = ''
    return result


def truth(program, objects, map_text):
    """Compare program-only assignment with actual linked input contributions.

    The map establishes which weak copy survived; link order alone is not truth.
    Object definitions must independently confirm each claimed contribution.
    """
    ranges = contributions(map_text)
    rows, _, _ = derive(program)
    records = {(s.table, s.index): Path(s.name).name for s in program.symtab if s.kind == 4}
    output = {kind: {basis: dict(right=0, wrong=0, undecided=0) for basis in
                      ('record', 'anchored', 'bounded', 'ambiguous')} for kind in ('functions', 'weak')}
    findings = []
    for r in rows:
        possible = set()
        for c in ranges:
            if not c['address'] <= r['address'] < c['address']+c['size']:
                continue
            obj = objects.get(c['object'])
            if obj is None:
                continue
            for s in obj.symtab:
                if (s.kind == 2 and s.name == r['name'] and 0 < s.section < len(obj.sections) and
                        obj.section(s.section).name == c['section'] and c['address']+s.value == r['address']):
                    possible.add(c['object'].removesuffix('.o')+'.cpp')
        basis = r['unit_basis'] or 'ambiguous'
        kind = 'weak' if r['binding'] == 'weak' else 'functions'
        index = r['emitted_index'] if kind == 'weak' else r['unit_index']
        key = (r['symbol_table'], index) if kind == 'weak' else (r['unit_table'], index)
        assigned = records.get(key)
        state = 'undecided' if not assigned or len(possible) != 1 else 'right' if assigned in possible else 'wrong'
        output[kind][basis][state] += 1
        if state != 'right':
            findings.append(dict(name=r['name'], basis=basis, state=state, assigned=assigned, truth=sorted(possible)))
    # Missing truth evidence is itself a failing check; an undecided derivation
    # with known truth is listed but does not become a wrong assignment.
    covered = all(len(f['truth']) == 1 for f in findings)
    return dict(counts=output, findings=findings, passed=bool(rows) and covered and not any(
        n['wrong'] for group in output.values() for n in group.values()))


def assess_units(base, variants, boundaries=None):
    checks = [('unit base '+file, result['state'] == 'complete') for file, result in base.items()]
    for variant, results in variants.items():
        changed, _, _, check = VARIANTS[variant]
        impacted = set(FILES[:-1]) if changed.endswith('.h') else {changed}
        detected = False
        unaffected = []
        for file, result in results.items():
            matches = [r for r in result['checks'] if r['check'] == check and r['state'] in ('different', 'missing', 'extra')]
            headers = [r for r in result['header_copies'] if r['check'] == check and r['state'] == 'different']
            detected |= bool(matches or headers)
            if file not in impacted:
                unaffected.append(result['state'] == 'complete')
            elif variant == 'inline':
                checks.append((variant+' '+file, bool(matches or headers)))
        checks.append((variant+' unaffected units', all(unaffected)))
        if variant == 'data_spacing':
            detected = any(r['check'] == 'data' and r['state'] == 'different' and
                           'spacing' in r.get('reason', '') for r in results[changed]['checks'])
        if variant == 'missing_header' and boundaries is not None:
            rows = boundaries[variant].get('weak_symbols', [])
            missing = [r for r in rows if r['state'] == 'open' and not r['definitions']]
            function = any('unit_only' in r['symbol']['name'] for r in missing)
            vtable = any(r['symbol']['name'].startswith('_ZTV') and 'UnitOnlyVirtual' in r['symbol']['name'] for r in missing)
            detected = function and vtable and boundaries[variant]['state'] == 'open'
            checks.append((variant+' weak function and vtable omission gate', detected))
        if variant in ('missing_function', 'missing_global_data', 'missing_bss_tail') and boundaries is not None:
            changed_unit = results[changed]
            detected |= boundaries[variant]['state'] == 'open'
            checks.append((variant+' omission gate', detected or changed_unit['state'] != 'complete'))
        checks.append((variant+' named check', detected))
    return checks


def build(execute, work, source, compiler, commands, checks):
    """Only compilation and linking: all judge logic runs after container exit."""
    sources = {p.name: p.read_bytes() for p in sorted(source.iterdir()) if p.suffix in ('.h', '.cpp')}
    for name, data in sources.items():
        (work/name).write_bytes(data)
    hashes = {name: hashlib.sha256(data).hexdigest() for name, data in sources.items()}
    def run(argv, label):
        commands.append(argv)
        result = execute(argv, capture=True, merged=True)
        checks.append((label, result.returncode == 0))
        return result.returncode == 0
    ok = True
    for file in FILES:
        ok &= run([compiler, *OPTIONS, '-c', file, '-o', file[:-4]+'.o'], 'unit compile '+file)
    if ok:
        for n, order in enumerate(ORDERS):
            run([compiler, '-nostdlib', '-Wl,-e,_Z11match_entryv', '-Wl,-Map,layout'+str(n)+'.map',
                 *[f[:-4]+'.o' for f in order], '-o', 'unit-program'+str(n)], 'unit link '+str(n))
    for variant, (changed, old, new, _) in VARIANTS.items():
        data = sources[changed].decode()
        if data.count(old) != 1:
            raise Unusable('unit fixture variant must change exactly one source occurrence')
        (work/changed).write_text(data.replace(old, new), newline='\n')
        for file in FILES if changed.endswith('.h') else (changed,):
            run([compiler, *OPTIONS, '-c', file, '-o', variant+'-'+file[:-4]+'.o'], variant+' compile '+file)
        (work/changed).write_bytes(sources[changed])
    return hashes


def inspect(read):
    objects = {f[:-4]+'.o': ELF(read(f[:-4]+'.o')) for f in FILES}
    base, variants, layouts, boundaries, variant_boundaries = {}, {}, [], {}, {}
    omissions = {}
    for n in range(len(ORDERS)):
        program = ELF(read('unit-program'+str(n)))
        results = {}
        for file in FILES:
            records = [s for s in program.symtab if s.kind == 4 and s.name == file]
            if len(records) != 1:
                raise Unusable('unit fixture has no unique program file record: '+file)
            results[file], _ = compare_unit(program, objects[file[:-4]+'.o'], file_record=records[0].index)
        base[str(n)] = results
        supplied = {next(s.index for s in program.symtab if s.kind == 4 and s.name == f): objects[f[:-4]+'.o']
                    for f in FILES}
        boundaries[str(n)], _ = check_boundaries(program, list(results.values()), all_units=True, objects=supplied)
        # Exercise omitted reports separately from changed candidate objects,
        # including inputs with no private symbol anchors.
        omissions[str(n)] = {}
        for omitted in FILES:
            index = next(s.index for s in program.symtab if s.kind == 4 and s.name == omitted)
            omissions[str(n)][omitted], _ = check_boundaries(program,
                [r for f, r in results.items() if f != omitted], all_units=True,
                objects={i: o for i, o in supplied.items() if i != index})
        layouts.append(truth(program, objects, read('layout'+str(n)+'.map').decode()))
        variants[str(n)], variant_boundaries[str(n)] = {}, {}
        for variant, (changed, _, _, _) in VARIANTS.items():
            v = variants[str(n)][variant] = {}
            variant_objects = {}
            for file in FILES:
                obj = ELF(read(variant+'-'+file[:-4]+'.o')) if changed.endswith('.h') or file == changed else objects[file[:-4]+'.o']
                record = next(s for s in program.symtab if s.kind == 4 and s.name == file)
                variant_objects[record.index] = obj
                v[file], _ = compare_unit(program, obj, file_record=record.index)
            variant_boundaries[str(n)][variant], _ = check_boundaries(program, list(v.values()),
                                                                     all_units=True, objects=variant_objects)
    checks = []
    for n in base:
        checks += [('order '+n+' '+label, ok) for label, ok in assess_units(base[n], variants[n], variant_boundaries[n])]
    checks += [('layout truth '+str(n), r['passed']) for n, r in enumerate(layouts)]
    checks += [('unit boundaries '+n, r['state'] == 'closed') for n, r in boundaries.items()]
    for n, group in omissions.items():
        for file, r in group.items():
            caught = any(c['state'] == 'open' for c in r.get('coverage', []))
            checks.append(('order '+n+' omitted report '+file+' allocated-symbol coverage',
                           r['state'] == 'open' and caught and r.get('objects_checked', False)))
    for n, group in variants.items():
        for variant, results in group.items():
            changed, _, _, _ = VARIANTS[variant]
            checks.append(('order '+n+' '+variant+' unchanged reports', all(
                result == base[n][file] for file, result in results.items()
                if file != changed and not changed.endswith('.h'))))
    text = '\n## Unit matching\n\n'
    def joint(r):
        findings = '; '.join(c.get('name', c.get('input_name', 'other'))+
                             (f" 0x{c['start']:x}..0x{c['end']:x}" if 'start' in c else '')+
                             ': '+c['state']+(' ('+c['reason']+')' if c.get('reason') else '')
                             for c in r.get('contributions', []) if c['state'] != 'closed')
        return r['state']+(' ('+findings+')' if findings else '')
    def compact(file, r):
        summary = ', '.join(f'{key} {value}' for key, value in r['counts'].items())
        rows = [row for row in r['checks'] if row['state'] != 'exact']
        rows += [dict(row, check='header '+row['check']) for row in r['header_copies'] if row['state'] != 'exact']
        # Keep every nonexact row, grouping parallel findings on one line.
        findings = '; '.join(f"{row['check']} {row['name']}: {row['state']}"+
                             (' ('+row['reason']+')' if row.get('reason') else '') for row in rows)
        return f'- {file}: {r["state"]}; {summary}'+('; '+findings if findings else '')+'.\n'
    for n, results in base.items():
        text += '\n### Base order '+n+'\n\n'
        for file, r in results.items():
            text += compact(file, r)
        text += '- Boundaries: '+joint(boundaries[n])+'.\n'
        for file, r in omissions[n].items():
            reasons = sorted({c['reason'] for c in r.get('coverage', []) if c['state'] == 'open'})
            text += '- Omitted report '+file+': '+r['state']+'; allocated-symbol coverage: '+', '.join(reasons)+'.\n'
    for n, group in variants.items():
        for variant, results in group.items():
            text += 'Order '+n+' '+variant+'; boundaries '+joint(variant_boundaries[n][variant])+':\n'
            for file, r in results.items():
                text += compact(file, r)
    text += '\n## Layout truth\n'
    for n, layout in enumerate(layouts):
        text += f'\n### Order {n}\n\n| Kind | Basis | Right | Wrong | Undecided |\n|---|---|---:|---:|---:|\n'
        for kind, group in layout['counts'].items():
            for basis, counts in group.items():
                text += f'| {kind} | {basis} | {counts["right"]} | {counts["wrong"]} | {counts["undecided"]} |\n'
        for f in layout['findings']:
            text += f'- {f["name"]}: {f["basis"]}, {f["state"]}; truth {", ".join(f["truth"])}.\n'
    return checks, text
