"""Observe scalar operator new calls followed by a known complete constructor.

The amount requested by a factory is a separate observation from the ranges
accessed by methods. It can include additional storage after the object.
"""
from collections import Counter
import re

from .type_evidence import key
from .type_layout import infer


# Only consume complete instructions from the STT_FUNC entry. Support a
# frame with space for the first argument and optional register spills.
_FRAME = re.compile(rb'\x55\x89\xe5\x83\xec[\x04-\x7f](?:\x89[\x5d\x75\x7d][\x80-\xfc])*')
# Some factories reject a non-null outer object. The forward je must target
# the boundary following this complete straight-line return and alignment.
_GUARD = re.compile(rb'\x8b\x5d[\x08-\x7f](?:\x89[\x75\x7d][\x80-\xfc])*\x85\xdb\x74(.)'
                    rb'\x31\xc0(?:\x8b[\x5d\x75\x7d][\x80-\xfc])*\x89\xec\x5d\xc3\x90*', re.S)
# mov imm32,(esp) ; call rel32 ; mov eax,(esp) ; optional save ; call rel32
_NEW = re.compile(rb'\xc7\x04\x24(.{4})\xe8(.{4})\x89\x04\x24(?:\x89[\xc3\xc6\xc7])?\xe8(.{4})', re.S)


def _site(code):
    frame = _FRAME.match(code)
    if not frame:
        return None
    offset = frame.end()
    guard = _GUARD.match(code, offset)
    if guard:
        if guard.end(1)+int.from_bytes(guard[1], 'little', signed=True) != guard.end():
            return None
        offset = guard.end()
    return _NEW.match(code, offset)


def observe(program, table, layout):
    """Return direct factory observations, including sizes that disagree."""
    if program.kind != 2 or layout['table'] != table['table']:
        raise ValueError('expected a linked executable and its class layout')
    # Recheck the original rather than trusting a caller-supplied symbol id.
    if infer(program, table)['vptr_writes'] != layout['vptr_writes']:
        raise ValueError('constructor observations differ from original')
    constructors = {row['symbol'] for row in layout['vptr_writes'] if row['variant'] == 'C1'}
    if not constructors:
        return []
    owner = table['name'][4:]
    if owner.startswith('N') and owner.endswith('E'):
        owner = owner[1:-1]
    factory = '_ZN'+owner+'6createE'
    functions = [s for s in program.symtab if s.kind == 2 and 0 < s.section < len(program.sections)]
    targets = {s.value: key(s) for s in functions if key(s) in constructors}
    names = Counter(s.name for s in functions)
    entries = Counter(s.value for s in functions)
    result = []
    for fn in functions:
        if not fn.name.startswith(factory) or len(fn.name) == len(factory):
            continue
        section = program.section(fn.section)
        if (names[fn.name] != 1 or entries[fn.value] != 1 or not 0 < fn.size <= 4096
                or section.kind != 1 or section.flags & 6 != 6):
            continue
        site = _site(program.bytes(fn.section, fn.value-section.address, fn.size))
        if not site:
            continue

        def target(group):
            displacement = int.from_bytes(site[group], 'little', signed=True)
            return (fn.value+site.end(group)+displacement) & 0xffffffff

        constructor = targets.get(target(3))
        if constructor and program.plt.get(target(2)) == '_Znwj':
            result.append(dict(symbol=key(fn), name=fn.name, offset=site.start(),
                               size=int.from_bytes(site[1], 'little'), constructor=constructor))
    return result
