"""Indexed ia-32 disassembly from the offline kit; no original is executed."""
from bisect import bisect_right
from collections import Counter, defaultdict
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import sqlite3
import tempfile

from match import ELF
from . import build, symbols, toolchains
from .config import ReconError
from .inventory import read_binary, csv_bytes
from .util import atomic_json, atomic_bytes, digest, file_hash

LOGIC_VERSION = 1
KIT = 'gcc336-i386'
COMMAND = ['objdump', '-d', '-z', '-w', '/original/program']
MAX_RAW_BYTES = 1024 * 1024 * 1024
MAX_NAMES_BYTES = 64 * 1024 * 1024
METRICS = ('size', 'instructions', 'conditional_branches', 'backward_jumps', 'calls',
           'indirect_jumps', 'floating_point', 'stack_frame', 'string_references', 'data_references')
LINE = re.compile(r'^\s*([0-9a-fA-F]+):\s*((?:[0-9a-fA-F]{2}(?:\s+|$))+)(.*)$')
HEADER = re.compile(r'^([0-9a-fA-F]+) <(.*)>:$')
VALUE = re.compile(r'(?<![\w-])(?:0x[0-9a-fA-F]+)(?![\w])')
BRANCH = re.compile(r'^(?:j\w+|loop\w*)$')
SSE_FLOAT = re.compile(r'^(?:(?:add|sub|mul|div|sqrt|rsqrt|rcp|min|max|cmp|comi|ucomi|'
                       r'mov[a-z]*|shuf|unpck[lh]|hadd|hsub|addsub|xor|andn?|or|round|dp|blend)'
                       r'(?:ss|sd|ps|pd)|cvt\w+|movddup|movshdup|movsldup)$')


def container_call(config, kit, work, command, original):
    """The single replaceable boundary for disassembly and batched demangling."""
    result = toolchains.run(config, kit, command, work=str(work), capture=True,
                            checkout=False, readonly=True,
                            readonly_sources=((original, '/original/program'),))
    if result.returncode:
        raise ReconError('disasm: kit command failed: '+str(result.stderr or result.stdout))


def function_id(program, row):
    return 'function-'+digest([program, row['address'], row['name'], row.get('unit_table', ''),
                               row.get('unit_index', ''), row.get('binding', ''), row.get('section', '')])[:24]


def parse(stream):
    """Continuation byte lines extend an instruction; headers never invent extents."""
    previous = None
    section = ''
    for line in stream:
        if line.startswith('Disassembly of section '):
            section = line.strip().removeprefix('Disassembly of section ').removesuffix(':')
        match = LINE.match(line)
        if not match:
            if previous is not None:
                yield previous
                previous = None
            continue
        address, raw, text = match.groups()
        address, raw, text = int(address, 16), bytes.fromhex(raw), text.strip()
        if not text and previous is not None and address == previous['address']+len(previous['bytes']):
            previous['bytes'] += raw
            continue
        if previous is not None:
            yield previous
        previous = dict(address=address, bytes=raw, text=text, section=section)
    if previous is not None:
        yield previous


class References:
    def __init__(self, image):
        self.image = image
        self.named = defaultdict(list)
        for s in image.symtab:
            if s.name and s.kind in (1, 2) and 0 < s.section < len(image.sections):
                self.named[s.value].append(s)
        self.starts = sorted(self.named)
        self.prefix_ends = []
        end = 0
        for start in self.starts:
            end = max(end, *(s.value+max(1, s.size) for s in self.named[start]))
            self.prefix_ends.append(end)
        self.ro = [s for s in image.sections if s.flags & 2 and not s.flags & (1 | 4) and s.kind == 1]

    def named_at(self, value, kind=None):
        i = bisect_right(self.starts, value)-1
        candidates = []
        while i >= 0 and self.prefix_ends[i] > value:
            candidates.extend(s for s in self.named[self.starts[i]]
                              if (kind is None or s.kind == kind) and
                              (s.value == value or s.value <= value < s.value+s.size))
            i -= 1
        return min(candidates, key=lambda s: (s.value != value, s.size, s.name), default=None)

    def data(self, value):
        s = self.named_at(value)
        if s is not None:
            label = s.name+(f'+0x{value-s.value:x}' if value != s.value else '')
            result = dict(kind='function' if s.kind == 2 else 'data', value=value, label=label, name=s.name)
            sec = self.image.section(s.section)
            if s.kind == 1 and sec.flags & 2 and not sec.flags & (1 | 4) and sec.kind == 1:
                count = min(64, s.size, sec.address+sec.size-s.value)
                result['hex'] = self.image.bytes(s.section, s.value-sec.address, count).hex(' ')
            return result
        for sec in self.ro:
            if sec.address <= value < sec.address+sec.size:
                start = sec.offset+value-sec.address
                raw = self.image.data[start:min(start+4097, sec.offset+sec.size)]
                zero = raw.find(b'\0')
                content = raw[:zero] if zero >= 0 else b''
                # String evidence requires a terminating NUL and printable UTF-8,
                # with ordinary text whitespace accepted. Arbitrary binary is not text.
                try:
                    text = content.decode('utf-8')
                except UnicodeDecodeError:
                    return None
                if 0 < zero <= 4096 and text and all(c.isprintable() or c in '\n\r\t' for c in text):
                    return dict(kind='string', value=value,
                                label=json.dumps(text[:256], ensure_ascii=True)+(' [literal shortened to 256 characters]' if len(text) > 256 else ''))
        return None


def normalise(instructions, row, refs, plt):
    start, size = row['address'], row['size']
    labels = set()
    parsed = []
    metrics = dict.fromkeys(METRICS, 0)
    metrics.update(size=size, stack_frame=None)
    referenced, callees = {}, set()
    plt_starts = sorted(plt)
    for ins in instructions:
        text = ins['text']
        fields = text.split(None, 1)
        mnemonic = fields[0] if fields else ''
        operands = fields[1] if len(fields) > 1 else ''
        branch = bool(BRANCH.fullmatch(mnemonic))
        call = mnemonic in ('call', 'calll')
        direct = re.match(r'^([0-9a-fA-F]+)(?:\s|$)', operands) if branch or call else None
        target = int(direct[1], 16) if direct else None
        notes = []
        if target is not None:
            if branch and start <= target < start+size:
                label = f'L{target-start:04x}'
                labels.add(target-start)
            else:
                symbol = refs.named_at(target, 2)
                slot = bisect_right(plt_starts, target)-1
                plt_start = plt_starts[slot] if slot >= 0 and target < plt_starts[slot]+16 else None
                label = (plt[plt_start]+(f'+0x{target-plt_start:x}' if target != plt_start else '')) if plt_start is not None else None
                if label is None and symbol is not None:
                    label = symbol.name+(f'+0x{target-symbol.value:x}' if target != symbol.value else '')
                label = label or f'0x{target:x}'
                if call or mnemonic in ('jmp', 'jmpl'):
                    if plt_start is not None:
                        callees.add(plt[plt_start].removesuffix('@plt'))
                    elif symbol is not None:
                        callees.add(symbol.name)
            operands = label
        else:
            # Drop objdump's advisory target comment; numerical values below
            # are independently classified against the original's sections.
            operands = re.sub(r'\s*<.*>\s*$', '', operands)
            for match in VALUE.finditer(operands):
                ref = refs.data(int(match[0], 16))
                if ref is not None:
                    referenced[(ref['kind'], ref['value'])] = ref
                    notes.append('inferred '+ref['kind']+': '+ref['label'])
                    if ref['kind'] == 'string': metrics['string_references'] += 1
                    elif ref['kind'] == 'data': metrics['data_references'] += 1
        metrics['instructions'] += 1
        metrics['conditional_branches'] += int(branch and mnemonic not in ('jmp', 'jmpl'))
        metrics['backward_jumps'] += int(branch and target is not None and start <= target < ins['address'])
        metrics['calls'] += int(call)
        metrics['indirect_jumps'] += int(mnemonic in ('jmp', 'jmpl') and operands.startswith('*'))
        metrics['floating_point'] += int(mnemonic.startswith('f') or bool(SSE_FLOAT.fullmatch(mnemonic)))
        frame = re.fullmatch(r'\$0x([0-9a-fA-F]+),%esp', operands.replace(' ', ''))
        if mnemonic in ('sub', 'subl') and frame and ins['address']-start <= 32:
            metrics['stack_frame'] = int(frame[1], 16)
        enter = re.match(r'\$0x([0-9a-fA-F]+),\$0x0$', operands)
        if mnemonic == 'enter' and enter:
            metrics['stack_frame'] = int(enter[1], 16)
        parsed.append(dict(offset=ins['address']-start, bytes=ins['bytes'].hex(' '),
                           mnemonic=mnemonic, operands=operands, inferred=notes))
    lines = []
    for ins in parsed:
        if ins['offset'] in labels:
            lines.append(f'L{ins["offset"]:04x}:')
        line = f'+{ins["offset"]:04x}  {ins["bytes"]:<44} {ins["mnemonic"]} {ins["operands"]}'.rstrip()
        if ins['inferred']: line += ' ; '+'; '.join(ins['inferred'])
        lines.append(line)
    return dict(text='\n'.join(lines)+'\n' if lines else '', instructions=parsed, metrics=metrics,
                references=list(referenced.values()), callees=sorted(callees), origin=start)


def index_path(config, program):
    return config.root/'targets'/program/'disasm.json'


def open_index(config, program, *, expected_sha=None):
    path = index_path(config, program)
    if not path.exists():
        return None
    manifest = json.loads(path.read_text())
    if manifest.get('sha256') != (expected_sha or file_hash(config.original(program))):
        raise ReconError('disasm: original changed; rerun disasm '+program)
    if manifest.get('logic_version') != LOGIC_VERSION:
        raise ReconError('disasm: stale listing; rerun disasm '+program)
    if manifest.get('symbols_logic_version') != symbols.LOGIC_VERSION:
        raise ReconError('disasm: stale symbol logic; rerun disasm '+program)
    relative = Path(manifest['database'])
    if relative.is_absolute() or '..' in relative.parts or relative.parts[:2] != ('cache', 'disasm'):
        raise ReconError('disasm: invalid database path')
    database = config.root/relative
    if not database.is_file():
        return None
    connection = sqlite3.connect(database.as_uri()+'?mode=ro', uri=True)
    connection.row_factory = sqlite3.Row
    return connection


def read_function(connection, value):
    rows = connection.execute('SELECT * FROM functions WHERE id=? OR name=? ORDER BY id', (value, value)).fetchall()
    if not rows:
        return None
    if len(rows) != 1:
        raise ReconError('disasm: ambiguous function name; use its function id')
    row = rows[0]
    listing = json.loads(connection.execute('SELECT content FROM listings WHERE id=?', (row['listing'],)).fetchone()[0])
    return dict(json.loads(row['metadata']), id=row['id'], listing=listing,
                coverage=bool(row['coverage']), failure=row['failure'])


def export(config, program, *, identity_fn=None):
    original = config.original(program)
    data = read_binary(original)
    if data is None:
        raise ReconError('disasm: input is not a program file')
    image = ELF(data)
    # The match reader deliberately accepts only little-endian ia-32.
    sha = hashlib.sha256(data).hexdigest()
    identity = (identity_fn or build.kit_identity)(config, KIT)
    key = digest(dict(sha256=sha, kit=identity, command=COMMAND))
    manifest_path = index_path(config, program)
    if manifest_path.exists():
        manifest = json.loads(manifest_path.read_text())
        if (manifest.get('sha256') == sha and manifest.get('raw_key') == key and
                manifest.get('logic_version') == LOGIC_VERSION and
                manifest.get('symbols_logic_version') == symbols.LOGIC_VERSION):
            try:
                cached = open_index(config, program, expected_sha=sha)
            except (ReconError, sqlite3.Error):
                cached = None
            if cached is not None:
                cached.close()
                if (config.root/'targets'/program/'difficulty.csv').is_file():
                    return manifest['report']
    table, _, _ = symbols.lists(data, program=program)
    rows = list(csv.DictReader(io.StringIO(table.decode())))
    for row in rows:
        row['address'], row['size'] = int(row['address'], 0), int(row['size'])
    raw_dir = config.root/'cache/disasm'/key
    raw_dir.mkdir(parents=True, exist_ok=True)
    raw = raw_dir/'objdump.txt'
    work_cache = config.root/'cache/work'
    work_cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='export-', dir=work_cache) as temp:
        work = Path(temp)
        if not raw.exists():
            container_call(config, KIT, work, ['sh', '-c', 'exec "$@" > objdump.txt', 'disasm', *COMMAND], original)
            produced = work/'objdump.txt'
            if not produced.is_file() or produced.stat().st_size > MAX_RAW_BYTES:
                raise ReconError('disasm: missing or excessive raw output')
            produced.replace(raw)
        if raw.stat().st_size > MAX_RAW_BYTES:
            raise ReconError('disasm: raw output byte limit exceeded')
        plt = {address: name+'@plt' for address, name in image.plt.items()}
        all_names = {s.name for s in image.symtab if s.name and s.kind in (1, 2)}
        all_names.update(image.plt.values())
        with raw.open(encoding='utf-8', errors='replace') as stream:
            for line in stream:
                header = HEADER.match(line.strip())
                if header and header[2].endswith('@plt'):
                    plt[int(header[1], 16)] = header[2]
                    all_names.add(header[2].removesuffix('@plt'))
        names = sorted(all_names)
        if any('\n' in name or '\r' in name for name in names):
            raise ReconError('disasm: newline in symbol name')
        names_blob = ('\n'.join(names)+'\n').encode()
        if len(names_blob) > MAX_NAMES_BYTES:
            raise ReconError('disasm: demangler input byte limit exceeded')
        demangle_key = digest(dict(names=hashlib.sha256(names_blob).hexdigest(), kit=identity, command=['c++filt']))
        demangled_path = raw_dir/('names-'+demangle_key+'.json')
        if not demangled_path.exists():
            (work/'names').write_bytes(names_blob)
            container_call(config, KIT, work, ['sh', '-c', 'exec c++filt < names > demangled'], original)
            if (work/'demangled').stat().st_size > MAX_NAMES_BYTES:
                raise ReconError('disasm: demangler output byte limit exceeded')
            decoded = (work/'demangled').read_text().splitlines()
            if len(decoded) != len(names):
                raise ReconError('disasm: demangler changed name count')
            atomic_json(demangled_path, dict(zip(names, decoded)))
        demangled = json.loads(demangled_path.read_text())
        database = work/'listings.sqlite'
        db = sqlite3.connect(database)
        try:
            db.executescript('''
                CREATE TABLE raw(address INTEGER PRIMARY KEY, bytes BLOB, text TEXT);
                CREATE TABLE listings(id TEXT PRIMARY KEY, content TEXT);
                CREATE TABLE functions(id TEXT PRIMARY KEY, name TEXT, address INTEGER, listing TEXT,
                                       metadata TEXT, coverage INTEGER, failure TEXT);
                CREATE INDEX function_name ON functions(name);
            ''')
            with raw.open(encoding='utf-8', errors='replace') as stream:
                for ins in parse(stream):
                    db.execute('INSERT INTO raw VALUES(?,?,?)', (ins['address'], ins['bytes'], ins['text']))
            refs = References(image)
            source_symbols = defaultdict(list)
            ordered = [s for s in image.symtab if s.kind == 2 and s.section]
            neighbours = {}
            for n, s in enumerate(ordered):
                source_symbols[(s.value, s.size, s.name)].append(s)
                neighbours[(s.table, s.index)] = dict(previous=ordered[n-1].name if n else '',
                                                     next=ordered[n+1].name if n+1 < len(ordered) else '')
            clones = {}
            failures, inferred = [], Counter()
            total_instructions = coverage = 0
            difficulty = []
            for row in rows:
                start, size = row['address'], row['size']
                section = next((i for i, s in enumerate(image.sections) if s.name == row['section']), None)
                body = image.bytes(section, start-image.section(section).address, size)
                instructions = [dict(address=a, bytes=bytes(b), text=t) for a, b, t in db.execute(
                    'SELECT * FROM raw WHERE address>=? AND address<? ORDER BY address', (start, start+size))]
                cursor = start
                exact = True
                bad = False
                for ins in instructions:
                    exact &= ins['address'] == cursor
                    cursor = ins['address']+len(ins['bytes'])
                    bad |= '(bad)' in ins['text']
                exact &= cursor == start+size and b''.join(i['bytes'] for i in instructions) == body
                failure = '; '.join(x for x in ('instruction bytes do not cover symbol extent' if not exact else '',
                                               '(bad) instruction' if bad else '') if x)
                covered = bool(exact and not bad)
                coverage += covered
                if failure: failures.append(dict(name=row['name'], address=f'0x{start:x}', reason=failure))
                listing = normalise(instructions, row, refs, plt)
                total_instructions += listing['metrics']['instructions']
                for ins in listing['instructions']:
                    for note in ins['inferred']:
                        inferred[note.split()[1].rstrip(':')] += 1
                clone_key = hashlib.sha256(body).hexdigest() if size else 'empty-'+function_id(program, row)
                if clone_key not in clones:
                    clones[clone_key] = function_id(program, row)
                    listing['callee_prototypes'] = {name: demangled.get(name, name) for name in listing['callees']}
                    db.execute('INSERT INTO listings VALUES(?,?)', (clone_key, json.dumps(listing, sort_keys=True)))
                syms = source_symbols[(start, size, row['name'])]
                symbol = syms.pop(0)
                metadata = dict(row, prototype=demangled.get(row['name'], row['name']),
                                symbol_table=symbol.table, symbol_index=symbol.index,
                                neighbours=neighbours[(symbol.table, symbol.index)],
                                clone_representative=clones[clone_key], body=body.hex(' ') if size <= 16 else '')
                identifier = function_id(program, row)
                db.execute('INSERT INTO functions VALUES(?,?,?,?,?,?,?)',
                           (identifier, row['name'], start, clone_key, json.dumps(metadata, sort_keys=True), int(covered), failure))
                difficulty.append(dict(function=identifier, name=row['name'], address=f'0x{start:x}',
                                       coverage=covered, **listing['metrics']))
            db.execute('DROP TABLE raw')
            db.commit()
            db.execute('VACUUM')
        finally:
            db.close()
        if file_hash(original) != sha:
            raise ReconError('disasm: original changed during export')
        database_path = raw_dir/('listings-'+digest([program, LOGIC_VERSION, symbols.LOGIC_VERSION])+'.sqlite')
        database.replace(database_path)
    report = dict(program=program, functions=len(rows), exact_coverage=coverage, failures=failures,
                  instructions=total_instructions, inferred_references=dict(sorted(inferred.items())),
                  shared_listings=len(clones))
    destination = config.root/'targets'/program
    atomic_bytes(destination/'difficulty.csv', csv_bytes(('function', 'name', 'address', 'coverage', *METRICS), difficulty))
    atomic_json(index_path(config, program), dict(logic_version=LOGIC_VERSION,
                symbols_logic_version=symbols.LOGIC_VERSION, raw_key=key, sha256=sha,
                database=database_path.relative_to(config.root).as_posix(), report=report))
    return report


def report_text(report):
    lines = [f'{report["program"]}: functions {report["functions"]}; exact coverage {report["exact_coverage"]}; '
             f'failures {len(report["failures"])}; instructions {report["instructions"]}; shared listings {report["shared_listings"]}',
             'Inferred references: '+json.dumps(report['inferred_references'], sort_keys=True)]
    lines.extend('failure '+f['name']+': '+f['reason'] for f in report['failures'][:20])
    return '\n'.join(lines)+'\n'
