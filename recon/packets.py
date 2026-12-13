"""Deterministic function packets shared by the command and request adapters."""
import json
from contextlib import closing
from pathlib import Path
import sqlite3

from . import disasm
from .config import ReconError
from .util import file_hash

RULES = ('Return one C++98 or C89 function body. Header changes are requests, never edits.\n'
         'No inline assembler, pragmas, attributes or compiler conditionals.\n'
         'Platform or dedicated-server conditionals require an original behavioural or call difference.\n'
         'Write a candidate, run the supplied compare command, read the differences, repeat within the attempt limit.\n'
         'Return the best body and its measured percentage. Only the match tests decide exactness.\n')


class Source:
    def __init__(self, config, program, *, expected_sha=None):
        self.config, self.program = config, program
        self.db = disasm.open_index(config, program, expected_sha=expected_sha)
        self.hints = {}
        path = config.root/'state/recon.db'
        if self.db is not None and path.is_file():
            from .reference import ALIASES
            with closing(sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)) as db:
                if db.execute("SELECT 1 FROM sqlite_master WHERE name='reference_entries'").fetchone():
                    for row in db.execute('SELECT symbol,file,start,end FROM reference_entries WHERE program=? ORDER BY symbol,file,start,end',
                                          (ALIASES.get(program, program),)):
                        self.hints.setdefault(row[0], []).append(row[1:])

    def close(self):
        if self.db is not None:
            self.db.close()

    def hint(self, name):
        parts = []
        for file, start, end in self.hints.get(name, []):
            relative = Path(file)
            if relative.is_absolute() or '..' in relative.parts:
                continue
            path = self.config.reference/relative
            if not path.resolve().is_relative_to(self.config.reference.resolve()):
                continue
            parts.append('hint, unverified: '+file+(f':{start}-{end}' if start is not None else '')+'\n')
            if start is not None and end is not None and path.is_file():
                if path.stat().st_size > 16*1024*1024:
                    parts.append('Source excerpt unavailable: reference file byte bound.\n')
                else:
                    lines = path.read_text(encoding='utf-8', errors='replace').splitlines()
                    parts.append('```cpp\n'+'\n'.join(lines[start-1:end])+'\n```\n')
        return ''.join(parts)

    def packet(self, value):
        if self.db is None:
            return None
        function = disasm.read_function(self.db, value)
        if function is None:
            return None
        return render(self.config, function, self.hint(function['name']))


def render(config, function, hint=''):
    listing = function['listing']
    size = function['size']
    prototype = function['prototype']
    parts = [('Prototype', prototype+'\nMangled name: '+function['name']+'\n')]
    if size <= 16:
        parts += [('Bytes', function['body']+'\n'), ('Listing', '```asm\n'+listing['text']+'```\n')]
    else:
        neighbours = function['neighbours']
        parts += [('Unit and order', 'File record: '+(function['unit'] or 'unassigned')+
                   f' (table {function["unit_table"]}, index {function["unit_index"]}; basis {function["unit_basis"] or "unknown"})\n'+
                   f'Symbol table order: {function["symbol_table"]}:{function["symbol_index"]}\n'+
                   'Previous: '+neighbours['previous']+'\nNext: '+neighbours['next']+'\n'),
                  ('Difficulty', json.dumps(listing['metrics'], sort_keys=True)+'\n'),
                  ('Listing', '```asm\n'+listing['text']+'```\n')]
        constants = []
        for ref in listing['references']:
            if ref['kind'] == 'string':
                constants.append('inferred string: '+ref['label'])
            elif 'hex' in ref:
                constants.append('inferred read-only object '+ref['label']+': '+ref['hex'])
        parts += [('Referenced constants', '\n'.join(constants)+'\n'),
                  ('Callees', '\n'.join(listing.get('callee_prototypes', {}).values())+'\n')]
        if hint: parts.append(('Reference', hint))
        parts.append(('Rules', RULES))
    # The short form also makes any failed decode or canonical clone explicit.
    status = ''
    if not function['coverage']:
        status += 'Disassembly coverage failed: '+function['failure']+'\n'
    if function['id'] != function['clone_representative']:
        status += ('Shared byte-clone listing: '+function['clone_representative']+
                   f'; targets are at representative origin 0x{listing["origin"]:x}.\n')
    if status: parts.insert(1, ('Listing status', status))

    def document():
        return ''.join('## '+title+'\n'+text+'\n' for title, text in parts)
    full = document()
    original_bytes = len(full.encode())
    bound = config.data['chat']['packet_bytes']
    shortened = []
    marker = ''
    # Drop low-priority sections first. Keep a visibly shortened listing/prototype
    # if the remaining essential text alone exceeds the configured byte bound.
    for title in ('Reference', 'Referenced constants', 'Callees', 'Unit and order', 'Difficulty',
                  'Listing', 'Bytes', 'Rules', 'Listing status', 'Prototype'):
        if len((marker+document()).encode()) <= bound:
            break
        for i, (heading, text) in enumerate(parts):
            if heading != title:
                continue
            shortened.append(title)
            marker = 'Packet shortened: '+', '.join(shortened)+'. Next tier required.\n\n'
            remaining = bound-len((marker+document()).encode())
            # Preserve a bounded prefix when useful, with an explicit marker.
            keep = max(0, len(text.encode())+remaining-32)
            if keep:
                prefix = text.encode()[:keep].decode('utf-8', errors='ignore')
                prefix = prefix.rsplit('\n', 1)[0]+'\n' if '\n' in prefix else prefix+'\n'
                if prefix.count('```') % 2:
                    prefix += '```\n'
                parts[i] = (heading, prefix+'[section shortened]\n')
            else:
                parts.pop(i)
            break
    text = marker+document()
    if len(text.encode()) > bound:
        raise ReconError('packet byte bound cannot hold the shortening notice')
    return dict(text=text, bytes=len(text.encode()), full_bytes=original_bytes,
                exceeds_bound=original_bytes > bound, shortened=shortened)


def find(config, function):
    """Identifiers are exported in difficulty.csv and the work-item table."""
    found = []
    for program in config.program_order():
        source = Source(config, program)
        try:
            packet = source.packet(function)
            if packet is not None: found.append(packet)
        finally:
            source.close()
    if len(found) > 1:
        raise ReconError('packet: ambiguous function; use its function id')
    return found[0] if found else None


def inputs(config):
    """Only the existing reference index and its permitted source hints matter."""
    path = config.root/'state/recon.db'
    if not path.is_file():
        return {}
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)) as db:
        if not db.execute("SELECT 1 FROM sqlite_master WHERE name='reference_entries'").fetchone():
            return {}
        rows = db.execute('SELECT * FROM reference_entries ORDER BY program,address,symbol,file,start,end,evidence').fetchall()
    files = {}
    for file in sorted({row[3] for row in rows}):
        relative = Path(file)
        path = config.reference/relative
        if (not relative.is_absolute() and '..' not in relative.parts and
                path.resolve().is_relative_to(config.reference.resolve())):
            files[file] = file_hash(path) if path.is_file() else 'missing'
    return dict(entries=rows, sources=files)
