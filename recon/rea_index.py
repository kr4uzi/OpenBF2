"""Advisory per-image call edges and member observations for worker packets.

Build under the coordinator lock. The read path never invokes a decompiler,
opens Git, walks a source tree or constructs an ELF reader. Missing optional
evidence leaves the independent observations available.
"""
from collections import Counter, defaultdict
from contextlib import closing
from functools import lru_cache
from hashlib import sha256
from itertools import zip_longest
import json
from pathlib import Path
import re
import sqlite3
from tempfile import TemporaryDirectory

from . import disasm, packets, rea, rea_types, type_catalog, type_inventory, virtual_context
from .config import ReconError
from .type_evidence import key
from .util import atomic_json, digest, file_hash


VERSION = 1
FIELDS = ('symbol', 'unit', 'address', 'size', 'prototype')
ERRORS = (OSError, ValueError, LookupError, TypeError, AttributeError, OverflowError, RecursionError,
          ReconError, sqlite3.Error)
LIMIT = 128
READERS = ('rea_index.py', 'rea_types.py', 'rea.py', 'type_catalog.py', 'type_declarations.py',
           'type_inventory.py', 'type_signatures.py', 'type_evidence.py', 'virtual_context.py',
           'disasm.py', 'retail_calls.py')


def _require(ok):
    if not ok:
        raise ValueError('unusable cross-reference evidence')


def _text(value):
    # No filesystem paths, source snippets or raw decompiler text in this index.
    return value[:140] if isinstance(value, str) and re.fullmatch(r'[\w:~.,*()&<>\[\] +$@-]+', value) else '?'


def _path(config, profile, item):
    program, sha, sid = profile['program'], profile['program_sha256'], item['symbol']
    _require(re.fullmatch('[a-z0-9][a-z0-9-]*', program) and re.fullmatch('[a-f0-9]{64}', sha)
             and re.fullmatch(r'[1-9]\d*:[1-9]\d*', sid))
    path = config.root/'state/rea-index'/program/sha/(sid+'.json')
    _require(path.resolve() == path)
    return path


def _stamp(path):
    stat = path.stat()
    return [stat.st_dev, stat.st_ino, stat.st_size, stat.st_mtime_ns, stat.st_ctime_ns]


@lru_cache(maxsize=2)
def _readers(stamps):
    return digest({name: file_hash(Path(__file__).with_name(name)) for name in READERS})


def _pins(config, profile):
    program = profile['program']
    _require(re.fullmatch('[a-z0-9][a-z0-9-]*', program))
    manifest = disasm.index_path(config, program)
    raw = manifest.read_bytes()
    doc = json.loads(raw)
    relative = Path(doc['database'])
    _require(doc['sha256'] == profile['program_sha256'] and '..' not in relative.parts
             and doc['logic_version'] == disasm.LOGIC_VERSION
             and doc['symbols_logic_version'] == disasm.symbols.LOGIC_VERSION
             and relative.parts[:2] == ('cache', 'disasm'))
    db = config.root/relative
    _require(db.resolve() == db and db.is_file())
    stamps = tuple(tuple(_stamp(Path(__file__).with_name(name))) for name in READERS)
    return dict(version=VERSION, program=program, program_sha256=doc['sha256'],
                image=_stamp(config.original(program)), listing_sha256=sha256(raw).hexdigest(),
                database=_stamp(db), reader_sha256=_readers(stamps))


def _read(path, pins, item):
    try:
        _require(path.stat().st_size <= 1 << 20)
        row = json.loads(path.read_bytes())
        if row.pop('checksum') == digest(row) and row['pins'] == pins and row['item'] == digest(item):
            return row
    except ERRORS:
        pass


def _branch(address, raw):
    return (address+len(raw)+int.from_bytes(raw[1:], 'little', signed=True)) & 0xffffffff


def _listing(ctx, symbol):
    """Validate identity, complete instruction coverage and original bytes."""
    fn = disasm.read_function(ctx.db, symbol.name)
    _require(fn is not None)
    code = virtual_context._instructions(ctx.reader.program, symbol, fn)
    sites = {}
    address = symbol.value
    for raw in code:
        sites[address] = raw
        address += len(raw)
    return fn, sites


def _entry(reader, addr):
    symbols = reader.methods.get(addr, ())
    if len(symbols) == 1:
        s, = symbols
        section = reader.program.section(s.section)
        if (s.size and section.kind == 1 and section.flags & 6 == 6
                and reader.program.at(s.value, s.size)[0] == s.section):
            return s


def _edge(fn, target, offset, kind):
    return dict(site=offset, kind=kind, symbol=key(target), name=_text(fn['prototype'] if fn else target.name))


def _candidates(db):
    """Only a shortlist. Every returned caller is checked at the point of use."""
    query = ('SELECT f.address, l.content FROM functions f JOIN listings l ON f.listing=l.id '
             "WHERE f.coverage=1 AND f.failure=''")
    for start, content in db.execute(query):
        try:
            for ins in json.loads(content)['instructions']:
                if ins['bytes'][:2].lower() in ('e8', 'e9'):
                    raw = bytes.fromhex(ins['bytes'])
                    if len(raw) == 5:
                        yield _branch(start+ins['offset'], raw), start
        except ERRORS:
            continue


def _reverse(ctx, folder, pins):
    """Make the full listing scan a one-off cost per original and listing."""
    path = folder/'reverse.sqlite'
    _require(path.resolve() == path)
    identity = digest(pins)
    if path.is_file():
        db = sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)
        try:
            if db.execute('SELECT id FROM identity').fetchone() == (identity,):
                db.execute('SELECT target,caller FROM edge LIMIT 1')
                return db
        except sqlite3.Error:
            pass
        db.close()
    folder.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=folder) as temp:
        dest = Path(temp)/'edges'
        with closing(sqlite3.connect(dest)) as db:
            db.execute('CREATE TABLE identity(id TEXT)')
            db.execute('INSERT INTO identity VALUES(?)', (identity,))
            db.execute('CREATE TABLE edge(target INTEGER, caller INTEGER, PRIMARY KEY(target,caller)) WITHOUT ROWID')
            db.executemany('INSERT OR IGNORE INTO edge VALUES(?,?)', _candidates(ctx.db))
            db.commit()
        dest.replace(path)
    return sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)


def _incoming(ctx, folder, pins, targets):
    """Check shortlisted caller listings. Do not infer a caller by proximity."""
    with closing(_reverse(ctx, folder, pins)) as db:
        callers = {address for target in targets for address, in db.execute(
            'SELECT caller FROM edge WHERE target=?', (target,))}
    result = defaultdict(list)
    for start in sorted(callers):
        try:
            caller = _entry(ctx.reader, start)
            if not caller:
                continue
            fn, sites = _listing(ctx, caller)
        except ERRORS:
            continue
        for site, raw in sites.items():
            if len(raw) != 5 or raw[0] not in (0xe8, 0xe9):
                continue
            target = _branch(site, raw)
            if target in targets and (raw[0] == 0xe8 or not start <= target < start+caller.size):
                kind = 'call' if raw[0] == 0xe8 else 'jump'
                result[target].append(_edge(fn, caller, site-start, kind))
    return result


def _argument(sites):
    """Track the first stack argument in a standard frame, stopping on uncertainty.

    The first argument may also be hidden result storage or an ordinary
    parameter of a static member. Keep this separate from receiver identity.
    """
    seq = list(sites.items())
    if [raw for _, raw in seq[:2]] != [b'\x55', b'\x89\xe5']:
        return
    known = set()
    for address, raw in seq[2:]:
        op = raw[0]
        if (len(raw) == 3 and raw.startswith(b'\x83\xec') or len(raw) == 6 and raw.startswith(b'\x81\xec')
                or len(raw) == 1 and 0x50 <= op <= 0x57):
            continue
        if len(raw) < 2:
            return
        reg, base, mode = (raw[1] >> 3) & 7, raw[1] & 7, raw[1] >> 6
        if op == 0x8b and mode == 1 and base == 5 and len(raw) == 3 and reg not in (4, 5):
            known.discard(reg)
            if raw[2] == 8:
                known.add(reg)
        elif op == 0x89 and mode == 1 and base == 5 and len(raw) == 3 and raw[2] >= 128:
            continue
        elif op in (0x89, 0x8b) and mode == 3 and len(raw) == 2:
            src, dest = (reg, base) if op == 0x89 else (base, reg)
            if dest in (4, 5):
                return
            if src in known:
                known.add(dest)
            else:
                known.discard(dest)
        elif base in known and (field := rea_types._memory(raw)) and field[0] == 'access':
            _, offset, width = field
            write = op in (0x89, 0x88, 0xc6, 0xc7) or op in (0xd9, 0xdd) and reg in (2, 3)
            yield dict(site=address-seq[0][0], offset=offset, width=width,
                       operand={0xd9: 'float', 0xdd: 'double'}.get(op, 'untyped'),
                       operation='write' if write else 'read', base='first argument')
            if op == 0x8b:
                if reg in (4, 5):
                    return
                known.discard(reg)
            elif op == 0x8a:
                known.discard(reg & 3)
        else:
            return


def _core(ctx, item, incoming):
    reader = ctx.reader
    symbol = _entry(reader, item['address'])
    _require(symbol and key(symbol) == item['symbol'] and symbol.size == item['size'])
    fn, sites = _listing(ctx, symbol)
    _require(item['prototype'] == fn['prototype'] and item['unit'] == f"{fn['unit_table']}:{fn['unit_index']}")
    out, open_sites = [], []
    for addr, raw in sites.items():
        site = addr-symbol.value
        if len(raw) == 5 and raw[0] in (0xe8, 0xe9):
            dest = _branch(addr, raw)
            kind = 'call' if raw[0] == 0xe8 else 'jump'
            if kind == 'jump' and symbol.value <= dest < symbol.value+symbol.size:
                continue
            if target := _entry(reader, dest):
                row = _edge(None, target, site, kind)
                label = fn['listing'].get('callee_prototypes', {}).get(target.name)
                if label:
                    row['name'] = _text(label)
                out.append(row)
            elif dest in reader.program.plt:
                out.append(dict(site=site, kind=kind+' PLT', name=_text(reader.program.plt[dest])))
            else:
                open_sites.append(dict(site=site, kind=kind, reason='unnamed or ambiguous target'))
        elif len(raw) >= 2 and raw[0] == 0xff and raw[1] & 0x38 in (0x10, 0x20):
            row = dict(site=site, kind='indirect call' if raw[1] & 0x38 == 0x10 else 'indirect jump')
            if (field := rea_types._memory(raw)) and field[0] == 'dispatch':
                row['displacement'] = field[1]
            open_sites.append(row)
    owner, table, bases = rea_types._table(reader, symbol, item['prototype'])
    groups = dict(incoming=incoming, outgoing=out, unresolved=open_sites, accesses=list(_argument(sites)))
    return dict(symbol=key(symbol), unit=item['unit'], name=_text(symbol.name), owner=owner,
                listing_sha256=digest(fn), table=table['table'] if table else None, bases=bases[:16],
                slots=rea_types._memberships(table, symbol)[:16], counts={k: len(v) for k, v in groups.items()},
                **{k: v[:LIMIT] for k, v in groups.items()})


def _production(config):
    files, total = {}, 0
    for root in (config.root/'src', config.root/'include'):
        _require(not root.is_symlink())
        for path in root.rglob('*'):
            if not path.name.lower().endswith(type_inventory.SUFFIXES):
                continue
            _require(path.resolve() == path and path.is_file())
            n = path.stat().st_size
            total += n
            _require(n <= type_inventory.MAX_HEADER and total <= type_inventory.MAX_TOTAL
                     and len(files) < type_inventory.MAX_HEADERS)
            files[path.relative_to(config.root).as_posix()] = path.read_bytes()
    return files


def _classes(files, owners):
    """Parse potential definitions once per batch, retaining duplicate classes."""
    if not files or not owners:
        return {}
    names = {name.split('::')[-1].encode() for name in owners}
    match = re.compile(rb'\b(?:'+b'|'.join(sorted(map(re.escape, names)))+rb')\b')
    _, groups, problems = type_catalog.declarations({p: b for p, b in files.items() if match.search(b)})
    classes = {}
    for name in sorted(owners & groups.keys()):
        if len(groups[name]) != 1:
            classes[name] = dict(state='ambiguous', count=len(groups[name]))
            continue
        decl, = groups[name]
        path = decl['path']
        fields = [dict(name=_text(f['name']), type=_text(f['type']), offset=f['offset'], line=f['line'])
                  for f in decl['fields']]
        classes[name] = dict(state='partial' if decl['issues'] or path in problems else 'declaration',
                             path=path, sha256=sha256(files[path]).hexdigest(), line=decl['line'],
                             fields=fields)
    return classes


def _width(typ):
    """Known ia32 scalar widths only. Do not attempt layout from declarations."""
    if typ.endswith('*'):
        return 4
    typ = re.sub(r'^(?:signed|unsigned) ', '', typ)
    return {'bool': 1, 'char': 1, 'short': 2, 'short int': 2, 'int': 4, 'long': 4, 'unsigned': 4,
            'signed': 4, 'float': 4, 'double': 8, 'long long': 8}.get(typ)


def _correlate(core, decl, production):
    """Keep unannotated declarations separate from numeric coincidences."""
    if not decl or decl['state'] == 'ambiguous':
        return decl
    offsets = defaultdict(set)
    for access in core['accesses']:
        offsets[access['offset']].add(access['width'])
    fields = sorted(decl['fields'], key=lambda f: f['offset'] not in offsets)
    counts = Counter(f['offset'] for f in fields)
    value = dict(decl, fields=fields[:32], total=len(fields))
    if not production:
        del value['path']
    for f in value['fields']:
        off = f['offset']
        if off not in offsets:
            continue
        # Multiple fields at this offset (unions, conditionals) remain open.
        # Offsets in comments can also refer to a different target ABI.
        width = _width(f['type'])
        if counts[off] != 1:
            label = 'ambiguous_offsets'
        elif not width:
            label = 'unknown_width'
        elif offsets[off] != {width}:
            label = 'width_conflicts'
        else:
            label = 'possible_fields'
        if off not in value.setdefault(label, []):
            value[label].append(off)
    return value


def _analysis(config, profile, item):
    try:
        source = rea.path(config, profile['program_sha256'], item['symbol'])
        if source.is_file() and source.resolve() == source and source.stat().st_size <= 1 << 20:
            return file_hash(source)
    except ERRORS:
        pass


def _pseudo(config, profile, item, ctx, core, sha):
    if sha:
        try:
            row = rea_types.inspect(config, profile, item, context=ctx)
            if (row['state'] == 'observed' and row['listing_sha256'] == core['listing_sha256']
                    and row['cache_sha256'] == sha):
                for call in row['calls']:
                    call['name'] = _text(call['name'])
                return row
        except ERRORS:
            pass


def _revision(config):
    value = getattr(config, 'data', {}).get('reference', {}).get('commit')
    if isinstance(value, str) and re.fullmatch(r'[0-9a-f]{40}(?:[0-9a-f]{24})?', value):
        return value


def build(config, profile, items):
    """Refresh graph and optional hints for this batch, never invoke an analyzer."""
    try:
        return _build(config, profile, items)
    except ERRORS:
        # Optional context must not surface local filenames in queue logs.
        return dict(status='unavailable', reason='missing, changed or unsupported image, listings or cache')


def _build(config, profile, items):
    pins = _pins(config, profile)
    revision = _revision(config)
    try:
        live = _production(config)
        headers = digest({p: sha256(b).hexdigest() for p, b in live.items()})
    except ERRORS:
        live, headers = {}, None
    summary = dict(program=pins['program'], program_sha256=pins['program_sha256'], indexed=0, reused=0,
                   incoming=0, outgoing=0, unresolved=0, accesses=0, reference=0, production=0,
                   pseudocode=0, ambiguous=0, failed=0, errors=[])
    owners = set()

    def count(row):
        core = row['core']
        summary['indexed'] += 1
        if core['owner']:
            owners.add(core['owner'])
        for label, n in core['counts'].items():
            summary[label] += n
        for label in ('reference', 'production', 'pseudocode'):
            if row[label] and row[label].get('state') == 'ambiguous':
                summary['ambiguous'] += 1
            else:
                summary[label] += int(bool(row[label]))

    def fail(symbol, reason):
        summary['failed'] += 1
        if len(summary['errors']) < 16:
            summary['errors'].append(dict(symbol=symbol, reason=reason))

    pending, seen = {}, set()
    for raw in items:
        try:
            item = {k: raw[k] for k in FIELDS}
            path = _path(config, profile, item)
            _require(type(item['address']) is int and 0 <= item['address'] <= 0xffffffff
                     and type(item['size']) is int and 0 < item['size'] <= 65536
                     and isinstance(item['prototype'], str) and isinstance(item['unit'], str))
        except ERRORS:
            fail('?', 'invalid item')
            continue
        sid = item['symbol']
        if sid in seen:
            continue
        seen.add(sid)
        row = _read(path, pins, item)
        analysis = _analysis(config, profile, item)
        if (row and row['revision'] == revision and row['headers_sha256'] == headers
                and row['analysis_sha256'] == analysis):
            summary['reused'] += 1
            count(row)
        else:
            pending[sid] = (item, path, analysis, row)

    if pending:
        with rea_types.context(config, profile) as ctx:
            new = {item['address'] for item, _, _, row in pending.values() if not row}
            folder = next(iter(pending.values()))[1].parent
            edges = _incoming(ctx, folder, pins, new) if new else {}
            updates, need = {}, set()
            for sid, (item, path, analysis, row) in pending.items():
                try:
                    core = row['core'] if row else _core(ctx, item, edges[item['address']])
                except ERRORS:
                    fail(sid, 'unsupported, ambiguous or inconsistent original or listing')
                    continue
                updated = dict(pins=pins, item=digest(item), core=core, revision=revision,
                               headers_sha256=headers, analysis_sha256=analysis,
                               pseudocode=_pseudo(config, profile, item, ctx, core, analysis))
                if row and row['revision'] == revision and row['headers_sha256'] == headers:
                    updated.update(reference=row['reference'], production=row['production'])
                elif core['owner']:
                    need.add(core['owner'])
                updates[path] = updated
        ref = {}
        if need and revision:
            try:
                commit, files = type_inventory.headers(config)
                _require(commit == revision)
                ref = _classes(files, need)
            except ERRORS:
                # Retry if the locally pinned Git objects become available.
                revision = None
        prod = _classes(live, need)
        _require(_pins(config, profile) == pins)
        for path, row in updates.items():
            core = row['core']
            if 'reference' not in row:
                row.update(reference=_correlate(core, ref.get(core['owner']), False), revision=revision,
                           production=_correlate(core, prod.get(core['owner']), True))
            try:
                atomic_json(path, dict(row, checksum=digest(row)))
                count(row)
            except ERRORS:
                fail(core['symbol'], 'unavailable cache entry')
    return dict(summary, classes=len(owners))


def _production_current(config, decl):
    try:
        path = config.root/decl['path']
        return (path.resolve() == path and any(path.is_relative_to(config.root/r) for r in ('src', 'include'))
                and path.stat().st_size <= type_inventory.MAX_HEADER and file_hash(path) == decl['sha256'])
    except ERRORS:
        return False


def _lines(config, profile, item, row):
    core = row['core']
    yield 'ELF '+core['symbol']+' '+(core['owner'] or 'owner unknown')+' '+str(core['counts'])
    groups = []
    for source in ('production', 'reference'):
        decl = row[source]
        if not decl or source == 'reference' and row['revision'] != _revision(config):
            continue
        if decl['state'] == 'ambiguous':
            yield source+' ambiguous declaration'
            continue
        if source == 'production' and not _production_current(config, decl):
            continue
        label = source+' '+decl['sha256'][:10]+' '+decl['state']
        fields = []
        for field in decl['fields'][:10]:
            off = field['offset']
            suffix = '' if off is None else ' @'+str(off)
            if off in decl.get('possible_fields', []):
                suffix += ' (possible)'
            if off in decl.get('ambiguous_offsets', []):
                suffix += ' (ambiguous)'
            if off in decl.get('width_conflicts', []):
                suffix += ' (width conflict)'
            if off in decl.get('unknown_width', []):
                suffix += ' (offset only)'
            fields.append(field['type']+' '+field['name']+suffix)
        yield label+': '+', '.join(fields)[:320]
    for group in ('incoming', 'outgoing', 'unresolved', 'accesses', 'bases', 'slots'):
        groups.append([(group, v) for v in core[group][:8]])
    if row['pseudocode'] and _analysis(config, profile, item) == row['analysis_sha256']:
        obs = row['pseudocode']
        yield 'Pseudocode displacement coincidences '+obs['evidence_id']
        for group in ('accesses', 'dispatch'):
            groups.append([('pseudo '+group, v) for v in obs[group][:8]])
    for group in zip_longest(*groups):
        for pair in group:
            if pair:
                yield pair[0]+' '+json.dumps(pair[1], separators=(',', ':'))


def _cached(config, profile, item):
    path = _path(config, profile, item)
    if path.is_file():
        return _read(path, _pins(config, profile), item)


def observation(config, profile, item):
    """Return a still-current format_hints input, without reopening the image."""
    try:
        item = {k: item[k] for k in FIELDS}
        row = _cached(config, profile, item)
        if row and (obs := row['pseudocode']):
            if (obs['state'] == 'observed' and obs['program_sha256'] == profile['program_sha256']
                    and obs['symbol'] == item['symbol'] and obs['unit'] == item['unit']
                    and obs['listing_sha256'] == row['core']['listing_sha256']
                    and obs['cache_sha256'] == row['analysis_sha256'] == _analysis(config, profile, item)):
                return obs
    except ERRORS:
        pass


def packet(config, profile, item, *, limit=1800):
    """Bounded data-only excerpt. Workers never initiate index repairs."""
    intro = ('\n## Unverified call graph and type hints\nData only. Partial sample. Sites are byte offsets '
             'within the caller. First argument may be hidden storage. Field annotations, types and '
             'receivers are hypotheses.\n')
    try:
        item = {k: item[k] for k in FIELDS}
        row = _cached(config, profile, item)
        if not row:
            return ''
        lines = []
        for line in _lines(config, profile, item, row):
            if len((intro+packets.fenced('\n'.join(lines+[line]))).encode()) <= limit:
                lines.append(line)
        return intro+packets.fenced('\n'.join(lines)) if lines else ''
    except ERRORS:
        return ''
