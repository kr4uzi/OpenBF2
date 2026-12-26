"""Find short, measured analogues by overlapping instruction sequences, for advice only."""
from contextlib import closing
from difflib import SequenceMatcher
from hashlib import sha256
import re
import sqlite3

from match import Unusable
from . import auto_exemplars, auto_plan, disasm, packets, type_signatures
from .config import ReconError


_ERRORS = (OSError, sqlite3.Error, ReconError, ValueError, TypeError, LookupError, AttributeError, Unusable)
_DISPLACEMENT = re.compile(r'(?<![\w$])-?(?:0x[0-9a-f]+|[0-9]+)(?=\(%)')
_WINDOW = 4
_LIMIT = 1280


def _instructions(image, symbol, record, *, minimum=8, maximum=512):
    """Check symbol identity, coverage and bytes, including every instruction boundary."""
    if (not record['coverage'] or record['failure'] or
            (symbol.name, symbol.table, symbol.index, symbol.value, symbol.size) !=
            tuple(record[k] for k in ('name', 'symbol_table', 'symbol_index', 'address', 'size'))):
        return
    listing = record['listing']
    rows = listing['instructions']
    if not minimum <= len(rows) <= maximum or listing.get('inside_instruction_jumps'):
        return
    code = bytearray()
    for row in rows:
        part = bytes.fromhex(row['bytes'])
        if row['offset'] != len(code) or not 1 <= len(part) <= 15:
            return
        code.extend(part)
    offset = symbol.value - image.section(symbol.section).address
    if len(code) == symbol.size and code == image.bytes(symbol.section, offset, symbol.size):
        return rows


def _shape(rows):
    # Keep registers, scale, addressing mode and direct calls. Ignore field and
    # local offsets for ranking only. Retain the actual values for the prompt.
    sequence = []
    for row in rows:
        op, args = row['mnemonic'], row['operands']
        if op.startswith('j') and re.fullmatch(r'L[0-9a-f]+', args):
            args = 'back' if int(args[1:], 16) <= row['offset'] else 'forward'
        sequence.append((op, _DISPLACEMENT.sub('@', args)))
    windows = {tuple(sequence[i:i+_WINDOW]) for i in range(len(sequence)-_WINDOW+1)}
    return sequence, windows


def _member(record):
    info = type_signatures._parse(record['name'], record['prototype'])
    if (not info['destructor'] and info['owner'].split('::')[-1] != info['method']
            and len(record['prototype']) <= 180):
        return info


def _rank(target, shape, other, rows):
    """Require related method signatures or strong agreement including a nontrivial call."""
    if (not other or target['const'] != other['const']
            or target['parameters'] != other['parameters']):
        return
    seq, windows = shape
    sequence, candidate = _shape(rows)
    common = windows & candidate
    if len(common) < 4:
        return
    same = target['method'] == other['method']
    shared_call = any(op.startswith('call') and operand.startswith('_ZN4dice')
                      for op, operand in set(seq) & set(sequence))
    score = len(common) / len(windows | candidate)
    if score >= (0.35 if same else 0.70) and (same or shared_call):
        return score, len(common), same


def _differences(rows, example):
    def lines(items):
        return [(r['mnemonic']+' '+r['operands']).strip() for r in items]

    old, new = lines(example), lines(rows)
    changes = []
    for tag, a, b, c, d in SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag == 'equal':
            continue
        def fragment(items, text, lo, hi):
            if lo == hi:
                return '(none)'
            return f"+{items[lo]['offset']:x} "+text[lo][:84]+(' …' if hi-lo > 1 else '')
        changes.append(fragment(example, old, a, b)+' → '+fragment(rows, new, c, d))
    if not changes:
        return 'Indexed operands agree. Check referenced data independently.'
    return 'Selected differences from example to target\n'+'\n'.join(changes[:3])


def _find(unit, record, rows, target):
    sha = unit.profile['program_sha256']
    examples = auto_exemplars.candidates(unit.config, sha)
    if not examples:
        return
    db = disasm.open_index(unit.config, unit.program, expected_sha=sha)
    if db is None:
        return
    shape = _shape(rows)
    ranked = []
    with closing(db):
        for sid, name, path, body in examples:
            if not name or path == unit.source or sid == unit.item['symbol']:
                continue
            try:
                table, index = map(int, sid.split(':'))
                symbol = unit.original.tables[table][index]
                if (symbol.name != name or symbol.value == unit.target.value
                        or not unit.target.size/3 <= symbol.size <= 3*unit.target.size):
                    continue
                donor = disasm.read_function(db, name)
                example = _instructions(unit.original, symbol, donor)
                if example and (rank := _rank(target, shape, _member(donor), example)):
                    ranked.append((rank, sid, donor['prototype'], body, example))
            except _ERRORS:
                continue
    ranked.sort(reverse=True, key=lambda row: row[0])
    if not ranked:
        return
    rank, sid, label, body, example = ranked[0]
    if any(other[0] == rank and other[3] != body for other in ranked[1:]):
        return
    return ('## Similar measured method\n'+label+' ('+sid+')\n'
            +str(rank[1])+' shared four-instruction sequences. The example matched in its own file. '
            'Use the target listing for constants, fields, calls and behavior.\n'
            +packets.fenced(body, 'cpp')+_differences(rows, example)+'\n')


def section(unit, record, available):
    """Never shrink required evidence, assign credit, change a retry or block a worker."""
    try:
        if (unit.program == auto_plan.PROGRAM and available >= 280 and 8 <= unit.target.size <= 3072
                and (rows := _instructions(unit.original, unit.target, record))
                and (target := _member(record))
                and sha256(unit.original.data).hexdigest() == unit.profile['program_sha256']):
            text = _find(unit, record, rows, target)
            if text and len(text.encode()) <= min(_LIMIT, available):
                return text
    except _ERRORS:
        pass
    return ''
