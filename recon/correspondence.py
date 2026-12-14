"""Advisory three-image function links with unverified Windows extents.

Recompute the bounded stream, event and clock observations on the originals.
The editor index supplies relocated table runs, never an asserted class name.
Confidence describes the correspondence, independently of Linux unit ownership.
This module writes nothing and supplies no input to the match tests.
"""
from collections import Counter, defaultdict
from contextlib import closing

from match import ELF
from match.layout import derive
from match.pe import PE
from . import (disasm, editor_index, editor_units, extract, retail, retail_dispatch as clock,
               retail_holdout as events, retail_interface, retail_streams as streams,
               retail_stream_checks, retail_tables, type_signatures)
from .config import ReconError
from .retail_event import Cursor, require
from .type_evidence import TypeEvidence, key, unique


CLIENT = 'bf2-client'
EDITOR = 'BF2_r.exe'


def _prefixes(tables):
    # A maximal relocated run can contain several adjoining tables.
    length = streams.PREFIX
    return [(t['rva']+4*i, t['slots'][i:i+length]) for t in tables
            for i in range(len(t['slots'])-length+1)]


def _streams(evidence, db, pe, fixups, tables):
    snapshot = streams.predictions(evidence, db, pe, fixups, _prefixes(tables), review=True)
    for label, row in {streams.SAMPLE: snapshot['development'], **snapshot['classes']}.items():
        if row['state'] != 'proposed' or len(row['candidates']) != 1:
            continue
        checks = retail_stream_checks.check(evidence.program, pe, fixups, row['methods'], review=True)
        if any(c['state'] == 'different' for c in checks):
            continue
        capabilities = {c['windows_slot']: c['state'] for c in checks}
        for method in row['methods']:
            slot = method['windows_slot']
            check = ''
            if slot == 3:
                check = 'queryInterface decisions'
            elif capabilities.get(slot) == 'agree':
                check = 'capability return expression'
            basis = f'{label} primary IStream prefix, {len(row["ids"])} interface IDs unique among supported tables'
            yield method, row, basis, check


def _events(evidence, pe, fixups):
    sample = retail_tables.predict(evidence, pe, fixups, events.SAMPLE)
    rows = {}
    for label in events.COHORT:
        try:
            parent = retail_interface.interface(evidence, label)['base']
            if not parent:
                continue
            base = type_signatures.qualified(parent).split('::')[-1]
            rows[label] = retail_tables.predict(evidence, pe, fixups, label, sample, review_base=base)
        except ValueError:
            rows[label] = dict(state='unresolved')
    retail_tables.exclude_collisions(sample, rows)
    if any(r['state'] == 'conflict' for r in rows.values()):
        return
    cohort = {events.SAMPLE: sample, **rows}
    checks, controls = events.getters(evidence, pe, fixups, cohort)
    if controls['agreements']:
        return
    for label, row in cohort.items():
        if (checks[label]['state'] != 'agree' or 'registration' not in row
                or row['registration']['table_rva'] != row['table_rva']):
            continue
        for method in row['methods']:
            getter = method['name'] == row['interface']['getter']
            basis = f'{label} registration and event number {checks[label]["linux_number"]} unique in the cohort'
            yield method, row, basis, 'named event number load' if getter else ''


def _clock(evidence, db, pe, fixups, editor):
    linux = clock._linux(evidence.program, db)
    if editor:
        # The editor constructor differs. Only the two padded wrappers have
        # identifiable entries. The third observation is an interior store.
        _, slot, sites = clock._sites(pe, fixups)
        windows = dict(slot=slot, sites=sites)
    else:
        windows = clock._windows(pe, fixups)
    for caller in clock._callers(linux, windows, {}):
        yield caller['linux_name'], dict(rva=caller['windows_rva'], call_rva=caller['windows_call_rva'],
                                         dispatch_slot=windows['slot'])


def _observe(evidence, db, pe, image, indexed=None):
    fixups = clock.highlow(pe)
    tables = editor_index.tables(pe, fixups)
    if indexed is not None:
        require(indexed['sha256'] == image['sha256'] and indexed['tables'] == tables,
                'stale image or incomplete editor index tables')
    uses = Counter(rva for table in tables for rva in table['slots'])
    targets = {table['rva']+4*i: rva for table in tables for i, rva in enumerate(table['slots'])}
    results = {}
    for reader, args in ((_streams, (evidence, db, pe, fixups, tables)), (_events, (evidence, pe, fixups))):
        try:
            observations = list(reader(*args))
        except ValueError:
            continue
        for method, row, basis, check in observations:
            table, slot = row['table_rva'], method['windows_slot']
            name, rva = method['name'], method['windows_rva']
            if (targets.get(table+4*slot) != rva or row['targets'][slot] != rva
                    or retail_tables._targets(Cursor(pe, fixups), table, len(row['targets'])) != row['targets']):
                continue
            site = dict(image, rva=rva, table_rva=table, slot=slot, references=uses[rva])
            results[basis, name] = dict(site=site, basis=basis, check=check, linux_slot=method['linux_slot'])
    try:
        basis = 'Two clock wrappers and a deadline store through one global receiver'
        for name, site in _clock(evidence, db, pe, fixups, image['program'] == EDITOR):
            results[basis, name] = dict(site=dict(image, **site), basis=basis, check='clock wrapper')
    except ValueError:
        pass
    return results


def _linux(evidence, db, rows, name):
    symbol, _, _ = clock._indexed(evidence.program, db, name)
    require(unique(evidence.methods[symbol.value], 'Linux method address') == symbol,
            'Linux method identity disagrees')
    prototype = type_signatures._prototype(db, symbol)
    type_signatures._parse(name, prototype)
    sid = key(symbol)
    row = rows[sid]
    unit = emitted = None
    if not row['unit_candidates'] and row['unit_basis'] in ('record', 'bounded', 'anchored'):
        if row['binding'] == 'weak' and row['emitted_index'] != '':
            emitted = f'{symbol.table}:{row["emitted_index"]}'
        elif row['binding'] == 'global' and row['unit_index'] != '':
            unit = f'{row["unit_table"]}:{row["unit_index"]}'
    return dict(program=retail.LINUX, symbol=sid, name=name, prototype=prototype, size=symbol.size,
                address=symbol.value, unit=unit, emitted_unit=emitted, binding=row['binding'])


def _link(linux, editor, retail_site):
    a, b = editor['site'], retail_site['site']
    if (editor['basis'] != retail_site['basis'] or editor.get('linux_slot') != retail_site.get('linux_slot')
            or a.get('slot') != b.get('slot') or a.get('dispatch_slot') != b.get('dispatch_slot')):
        return
    basis = [editor['basis']]
    ambiguity = []
    confidence = 'medium'
    if 'dispatch_slot' in a:
        basis.append('Retail and Linux clock construction and getter agree. Editor receiver construction unresolved.')
    elif editor['check'] and editor['check'] == retail_site['check']:
        basis.append('All three images agree on the '+editor['check'])
        confidence = 'high'
    else:
        basis.append('Virtual role projected from the primary table without a three-image body check')
    for site in (a, b):
        if site.get('references', 1) > 1:
            confidence = 'low'
            ambiguity.append(f'{site["program"]} entry shared by {site["references"]} relocated slots')
    if not linux['unit']:
        ambiguity.append('Linux source ownership unresolved')
    origin = dict(linux, slot=editor['linux_slot']) if 'linux_slot' in editor else linux
    return dict(confidence=confidence, basis=basis, ambiguity=ambiguity, linux=origin, editor=a, retail=b)


def _images(config, index):
    require(index.get('version') == 1, 'unsupported editor index')
    def indexed(kind):
        return unique([r for r in index['images'] if r['kind'] == kind and r['program'] == CLIENT],
                      kind+' client image')
    entry = indexed('editor')
    size, sha = extract.read_lock(config.root/'targets/sources/editor.lock')[EDITOR]
    require(entry['name'] == EDITOR and entry['sha256'] == sha, 'wrong editor image')
    folder = config.path(config.data['sources']['editor']['output'])
    pe = PE(b''.join(editor_units._cached_image(folder, EDITOR, size, sha)))
    yield pe, dict(program=EDITOR, name=EDITOR, sha256=sha), entry
    for program in (CLIENT, retail.PROGRAM):
        if program == retail.PROGRAM:
            try:
                config.original(program)
            except ReconError:
                continue
        pe, sha = retail._original(config, program, PE)
        name = config.data['programs'][program]['file']
        entry = indexed('retail') if program == CLIENT else None
        require(not entry or entry['name'].casefold() == name.casefold(), 'wrong retail image')
        yield pe, dict(program=program, name=name, sha256=sha), entry


def build(config, index, items=None):
    """Return zero or more hints per Linux symbol. None selects all supported families."""
    elf, original = retail._original(config, retail.LINUX, ELF)
    evidence = TypeEvidence(elf)
    rows = {f'{r["symbol_table"]}:{r["symbol_index"]}': r for r in derive(elf)[0]}
    selected = {}
    if items is not None:
        for item in items:
            require(selected.setdefault(item['symbol'], item) == item, 'conflicting requested Linux identity')
    db = disasm.open_index(config, retail.LINUX, expected_sha=original)
    require(db is not None, 'missing Linux disassembly')
    results = defaultdict(list)
    with closing(db):
        images = _images(config, index)
        editor = _observe(evidence, db, *next(images))
        methods = {}
        for _, name in editor:
            try:
                linux = _linux(evidence, db, rows, name)
            except ValueError:
                continue
            if items is not None:
                item = selected.get(linux['symbol'])
                if not item or any(k in item and item[k] != linux[k] for k in
                                   ('unit', 'name', 'prototype', 'address', 'size')):
                    continue
            methods[name] = dict(linux, sha256=original)
        for image in images:
            other = _observe(evidence, db, *image)
            for identity, observation in editor.items():
                name = identity[1]
                if name in methods and identity in other:
                    hint = _link(methods[name], observation, other[identity])
                    if hint:
                        results[methods[name]['symbol']].append(hint)
    return dict(results)
