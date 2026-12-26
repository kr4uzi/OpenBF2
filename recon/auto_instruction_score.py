"""Bounded instruction alignment for local feedback. The byte judge never reads it."""
from collections import Counter
from dataclasses import dataclass
import re


LIMIT = 2048
_GAP = 10
_REG = re.compile(r'%[a-z][a-z0-9]*(?:\(\d\))?')
_NUM = re.compile(r'(?<![\w%])-?(?:0x[\da-f]+|\d+)(?!\w)')
_DISP = re.compile(r'(?<![\w$])(?:-?(?:0x[\da-f]+|\d+))?\((?=%)')
_SUFFIX = re.compile(r'(add|adc|and|call|cmp|dec|div|idiv|imul|inc|jmp|lea|mov|mul|neg|not|or|pop|'
                     r'push|ret|sar|sal|sbb|shl|shr|sub|test|xchg|xor)([bwl])')
_ALIASES = {'jz': 'je', 'jnz': 'jne', 'sal': 'shl', 'setz': 'sete', 'setnz': 'setne'}
_COST = {'same': 0, 'encoding': 1, 'register': 2, 'stack': 3, 'order': 4, 'displacement': 5,
         'constant': 6, 'operands': 7, 'reference': 8, 'branch': 9, 'call': 9, 'opcode': 10,
         'missing': _GAP, 'extra': _GAP}


@dataclass(frozen=True)
class Advice:
    score: int
    counts: dict
    text: str


class _Instruction:
    def __init__(self, row):
        self.offset = row['offset']
        self.code = bytes.fromhex(row['bytes'])
        op = row['mnemonic'].split(',', 1)[0]
        args = ''.join(row['operands'].split())
        if suffix := _SUFFIX.fullmatch(op):
            # Preserve memory-only operand widths. With a register, the
            # operand itself supplies the width omitted by some disassemblers.
            if suffix[1] in ('ret', 'call', 'jmp', 'push', 'pop') or re.search(r'(?:^|,)%\w+(?:,|$)', args):
                op = suffix[1]
        self.op = _ALIASES.get(op, op)
        self.jump = self.op.startswith(('j', 'loop'))
        self.dest = int(args[1:], 16) if self.jump and re.fullmatch('L[0-9a-f]{1,8}', args) else None
        self.call = self.op == 'call'
        if self.call or self.jump:
            args = args.removesuffix('@plt')
        self.args = args
        self.registers = _REG.sub('%reg', args)
        self.displacements = _DISP.sub('(', args)
        self.constants = _NUM.sub('N', args)
        self.stack = '%esp' in args or '%ebp' in args
        self.reference = tuple(row.get('inferred', ()))
        self.key = self.op, self.args
        self.label = f'+{self.offset:x} {op} {args}'.rstrip()
        # Never pass comments, strings or source text inferred by the index.
        for note in row.get('inferred', ()):
            if re.fullmatch(r'R_386_32: [\w.$+-]+', note, re.ASCII):
                self.label += ' '+note[10:]
        if not self.label.isprintable():
            raise ValueError('invalid instruction text')


def _kind(a, b):
    if a.jump or b.jump:
        if a.op != b.op:
            return 'branch'
        if a.dest is not None and b.dest is not None:
            # Resolve this edge against aligned instruction positions later.
            return 'same' if (a.dest <= a.offset) == (b.dest <= b.offset) else 'branch'
        return 'same' if a.args == b.args and a.args != '?' else 'branch'
    if a.call or b.call:
        if a.key == b.key and a.args != '?':
            return 'same'
        if a.op == b.op and a.args.startswith('*') and a.registers == b.registers:
            return 'register'
        return 'call'
    if a.code == b.code and a.reference == b.reference:
        return 'same'
    if a.op != b.op:
        return 'opcode'
    if a.key == b.key and not (a.reference or b.reference):
        return 'encoding'
    if a.reference or b.reference:
        return 'reference'
    if a.registers == b.registers:
        return 'register'
    if a.displacements == b.displacements:
        return 'stack' if a.stack and b.stack else 'displacement'
    if a.constants == b.constants:
        return 'stack' if a.stack and a.op in ('sub', 'add') else 'constant'
    return 'operands'


def _align(target, candidate):
    """Minimum weighted edits with adjacent swaps, two cost rows and a compact traceback."""
    n, m = len(target), len(candidate)
    trace = [bytearray(m+1) for _ in range(n+1)]
    older, previous = None, [j*_GAP for j in range(m+1)]
    for i, a in enumerate(target, 1):
        current = [i*_GAP]
        for j, b in enumerate(candidate, 1):
            best, step = previous[j-1]+_COST[_kind(a, b)], 0
            if (i > 1 and j > 1 and a.key == candidate[j-2].key and b.key == target[i-2].key
                    and a.key != b.key and not (a.jump or b.jump or a.reference or b.reference)
                    and older[j-2]+_COST['order'] <= best):
                best, step = older[j-2]+_COST['order'], 3
            if previous[j]+_GAP < best:
                best, step = previous[j]+_GAP, 1
            if current[-1]+_GAP < best:
                best, step = current[-1]+_GAP, 2
            current.append(best)
            trace[i][j] = step
        older, previous = previous, current
    i, j = n, m
    aligned = []
    destinations = {}
    while i or j:
        step = trace[i][j]
        if not j or step == 1:
            i -= 1
            aligned.append(('missing', target[i], None))
        elif not i or step == 2:
            j -= 1
            aligned.append(('extra', None, candidate[j]))
        elif step == 3:
            i -= 2
            j -= 2
            destinations[target[i].offset] = candidate[j+1].offset
            destinations[target[i+1].offset] = candidate[j].offset
            aligned.append(('order', target[i], candidate[j]))
        else:
            i -= 1
            j -= 1
            a, b = target[i], candidate[j]
            destinations[a.offset] = b.offset
            aligned.append((_kind(a, b), a, b))
    for kind, a, b in reversed(aligned):
        if kind == 'same' and a.dest is not None and destinations.get(a.dest) != b.dest:
            kind = 'branch'
        if kind != 'same':
            yield kind, a, b


def _label(ins):
    if not ins:
        return '(none)'
    text = ins.label
    return text if len(text) <= 94 else text[:66]+'...'+text[-25:]


def align(original, compiled):
    """Score only fully decoded functions, never a prefix of either one."""
    if (not 0 < len(original) <= LIMIT or not 0 < len(compiled) <= LIMIT
            or len(original)*len(compiled) > 2_000_000):
        return
    target, candidate = [list(map(_Instruction, rows)) for rows in (original, compiled)]
    counts = Counter()
    samples = {}
    for kind, a, b in _align(target, candidate):
        counts[kind] += 1
        samples.setdefault(kind, (a, b))
    cost = sum(_COST[k]*v for k, v in counts.items())
    penalty = round(1000*cost/(_GAP*max(len(target), len(candidate))))
    score = 1000 if not cost else max(0, 1000-max(1, penalty))
    lines = [f'Instruction alignment {score}/1000 (advisory). Target -> candidate.']
    if counts:
        order = sorted(counts, key=lambda k: -counts[k]*_COST[k])
        lines.append('Differences by kind: '+', '.join(k+' '+str(counts[k]) for k in order))
        for kind in order[:4]:
            a, b = samples[kind]
            lines.append(f'{kind}: {_label(a)} -> {_label(b)}')
    else:
        lines.append('No aligned operand changes found. Check byte and relocation diagnostics.')
    return Advice(score, dict(counts), '\n'.join(lines))
