"""Observe Camera's ia32 entry blocks, scalar accesses and secondary dispatch.

Patterns start at named function entries. Only lifetime methods admit a
prefix. The other patterns consume the entire definition, including its
return or tail jump. The independent judge must still check any candidate.
"""
from collections import Counter, defaultdict
import re

from .type_evidence import TypeEvidence, key


CAMERA = '_ZTVN4dice3hfe5world6CameraE'
_NAME = '_ZN4dice3hfe5world6Camera'
_BASE = '_ZN4dice3hfe5world16RotationalBundleC2EPKNS1_24RotationalBundleTemplateE'

# Save this from 8(%ebp), pass it to the base constructor and recover the
# same spill into ecx. Edi and esi retain the early constants across the call.
_CTOR = re.compile(
    rb'\x55\x89\xe5\x57\xbf(?P<ref>.{4})\x56\xbe(?P<mode>.{4})\x53\x83\xec(?P<frame>[\x10-\x7f])'
    rb'(?:\xbb.{4})?\x8b\x45\x08\x8b\x55\x0c\x89\x45(?P<spill>[\x80-\xf0])'
    rb'\x89\x54\x24\x04\x89\x04\x24\xe8(?P<base>.{4})\x8b\x4d(?P=spill)'
    rb'\xb8(?P<a>.{4})(?:\xba.{4})?\x89\x81(?P<oa>.{4})'
    rb'\xb8(?P<b>.{4})\x89\x81(?P<ob>.{4})'
    rb'\xb8(?P<c>.{4})\x89\xb1(?P<omode>.{4})\x8b\x75(?P=spill)\x89\x81(?P<oc>.{4})'
    rb'\xb8.{4}\x89\xb9(?P<oref>.{4})\x89\x81(?P<other>.{4})\xb8.{4}\xc7\x01(?P<primary>.{4})', re.S)

# The destructor uses ebx for this. Eax and ecx carry secondary address
# points, with the last store from ecx following the primary immediate.
_DTOR = re.compile(
    rb'\x55\xb8(?P<a>.{4})\x89\xe5\x83\xec[\x04-\x7f]\xb9(?P<c>.{4})'
    rb'\x89\x5d\xfc\x8b\x5d\x08\x8b\x93.{4}\x89\x83(?P<oa>.{4})'
    rb'\xb8(?P<b>.{4})\x89\x83(?P<ob>.{4})\x8b\x83.{4}'
    rb'\xc7\x03(?P<primary>.{4})\x89\x8b(?P<oc>.{4})', re.S)


def _int(data):
    return int.from_bytes(data, 'little')


class _Symbols:
    def __init__(self, image):
        self.image = image
        self.names = defaultdict(list)
        self.entries = Counter()
        for s in image.symtab:
            if s.kind == 2 and 0 < s.section < len(image.sections):
                self.names[s.name].append(s)
                self.entries[s.value] += 1

    def function(self, name):
        found = self.names[name]
        if len(found) != 1 or self.entries[found[0].value] != 1:
            raise ValueError('missing or ambiguous function '+name)
        s = found[0]
        section = self.image.section(s.section)
        if section.kind != 1 or section.flags & 6 != 6 or not 0 < s.size <= 65536:
            raise ValueError('unsupported function extent '+name)
        return s, self.image.bytes(s.section, s.value-section.address, s.size)


def _placements(symbols, points, variant):
    constructor = variant.startswith('C')
    name = _NAME+variant+('EPKNS1_14CameraTemplateE' if constructor else 'Ev')
    fn, code = symbols.function(name)
    m = (_CTOR if constructor else _DTOR).match(code)
    if not m:
        raise ValueError('unsupported entry sequence')
    common = dict(symbol=key(fn), name=name, variant=variant, access='write', size=4)
    accesses = []
    if constructor:
        parent, _ = symbols.function(_BASE)
        if ((fn.value+m.end('base')+_int(m['base'])) & 0xffffffff != parent.value
                or 256-_int(m['spill']) > _int(m['frame'])+4):
            raise ValueError('unconfirmed base call or this spill')
        common['base_constructor'] = key(parent)
        for role in ('mode', 'ref'):
            accesses.append(dict(common, offset=_int(m['o'+role]), value=_int(m[role]),
                                 instruction_offset=m.start('o'+role)-2))
        offsets = [_int(m['other'])]+[r['offset'] for r in accesses]
        if (len(set(offsets)) != 3 or any(p % 4 or p <= max(points) or p > 65532 for p in offsets)):
            raise ValueError('overlapping or unsupported member stores')
    stores = [dict(common, offset=_int(m['o'+label]), address_point=_int(m[label]),
                   instruction_offset=m.start('o'+label)-2) for label in 'abc']
    stores.append(dict(common, offset=0, address_point=_int(m['primary']),
                       instruction_offset=m.start('primary')-2))
    if len(points) != len(stores) or {w['offset']: w['address_point'] for w in stores} != points:
        raise ValueError('vptr stores disagree with RTTI address points')
    return sorted(stores, key=lambda r: r['instruction_offset']), accesses


def _thunk(symbols, primary, offset, slot):
    if len(slot['targets']) != 1:
        raise ValueError('missing or ambiguous secondary target')
    target, = slot['targets']
    if 'this_adjustment' not in target:
        raise ValueError('no named adjustment thunk')
    thunk, code = symbols.function(target['name'])
    normal, _ = symbols.function(target['target_name'])
    # Add a sign-extended immediate to this on the incoming stack, then
    # jump directly to the normal entry. A method name alone is insufficient.
    immediate = {10: b'\x83', 13: b'\x81'}.get(len(code))
    if not immediate or not code.startswith(immediate+b'\x44\x24\x04') or code[-5] != 0xe9:
        raise ValueError('unsupported thunk instructions')
    adjustment = int.from_bytes(code[4:-5], 'little', signed=True)
    if adjustment != target['this_adjustment'] or adjustment != -offset:
        raise ValueError('inconsistent this adjustment')
    if ((thunk.value+len(code)+_int(code[-4:])) & 0xffffffff) != normal.value:
        raise ValueError('jump differs from normal target')
    matches = [s for s in primary if s['address'] == normal.value]
    if len(matches) != 1 or matches[0]['targets'] != [dict(symbol=key(normal), name=normal.name)]:
        raise ValueError('missing or ambiguous primary slot')
    return dict(symbol=key(thunk), name=thunk.name, offset=offset, slot=slot['index'],
                primary_slot=matches[0]['index'], target=key(normal), target_name=normal.name,
                this_adjustment=adjustment)


def _accessor(symbols, name):
    match = re.fullmatch(r'_ZNK?4dice3hfe5world6Camera([1-9]\d{0,2})((?:get|is|set)\w+)E([vijb])', name)
    if not match or int(match[1]) != len(match[2]):
        return None
    fn, code = symbols.function(name)
    if match[3] == 'v' and not match[2].startswith('set'):
        access = re.fullmatch(rb'\x55\x89\xe5\x8b\x45\x08\x5d(\x8b|\x0f\xb6)\x80(.{4})\xc3', code, re.S)
        kind = dict(access='read', getter=match[2])
    elif match[3] != 'v' and match[2].startswith('set'):
        access = re.fullmatch(rb'\x55\x89\xe5\x8b\x55\x0c\x8b\x45\x08(\x89|\x88)\x90(.{4})\x5d\xc3', code, re.S)
        kind = dict(access='write', setter=match[2])
    else:
        return None
    if access:
        return dict(kind, symbol=key(fn), name=name, offset=_int(access[2]),
                    size=4 if access[1] in (b'\x8b', b'\x89') else 1, instruction_offset=access.start(1))


def _fields(accesses, start, problems):
    words = defaultdict(list)
    for row in accesses:
        words[row['offset']].append(row)
    fields = []
    for offset, rows in sorted(words.items()):
        width = rows[0]['size']
        getters = [r['getter'] for r in rows if 'getter' in r]
        setters = [r['setter'] for r in rows if 'setter' in r]
        values = {r['value'] for r in rows if 'variant' in r}
        versions = {r['variant'] for r in rows if 'variant' in r}
        word = dict(offset=offset, size=width, evidence=rows)
        stem = getters[0].removeprefix('get') if len(getters) == 1 else ''
        setter = 'set'+stem[:1].upper()+stem[1:]
        overlap = any(p != offset and p < offset+width and offset < p+r['size']
                      for p, entries in words.items() for r in entries)
        if (not start <= offset <= 65532 or offset % width or overlap or
                any(r['size'] != width for r in rows) or len(getters) != 1 or
                (versions and (versions != {'C1', 'C2'} or len(values) != 1)) or
                (not versions and not setters) or (setters and setters != [setter])):
            problems.append(dict(word, reason='ambiguous or uncorroborated scalar access'))
        else:
            fields.append(dict(word, getters=getters, initial_values=sorted(values)))
    return fields


def dispatch(symbols, table):
    """Check secondary adjustment sequences against unique primary slot addresses."""
    thunks, unresolved = [], []
    primary = table['groups'][0]['slots']
    for group in table['groups'][1:]:
        offset = group['subobject_offset']
        for slot in group['slots']:
            try:
                thunks.append(_thunk(symbols, primary, offset, slot))
            except ValueError as error:
                unresolved.append(dict(offset=offset, slot=slot['index'], targets=slot['targets'], reason=str(error)))
    return thunks, unresolved


def observe(config, program_name, image, table):
    """Use only the linked image. No external disassembly or candidate inputs."""
    if table['name'] != CAMERA or TypeEvidence(image).describe(CAMERA) != table:
        raise ValueError('requires the original Camera table')
    symbols = _Symbols(image)
    points = {g['subobject_offset']: g['address_point'] for g in table['groups']}
    writes, accesses, problems = [], [], []
    for variant in ('C1', 'C2', 'D1', 'D0'):
        try:
            stores, words = _placements(symbols, points, variant)
            writes.extend(stores)
            accesses.extend(words)
        except ValueError as error:
            problems.append(dict(variant=variant, reason=str(error)))
    thunks, unresolved = dispatch(symbols, table)
    for name in sorted({t['target_name'] for t in thunks}):
        row = _accessor(symbols, name)
        if row:
            accesses.append(row)
    fields = _fields(accesses, max(points)+4, problems)
    return dict(table=table['table'], vptr_writes=writes, fields=fields, thunks=thunks,
                ambiguities=problems, open_slots=unresolved, limitations=[
                    'Only the initial straight-line lifetime blocks are inspected.',
                    'Only direct scalar accesses with independent reads and writes are proposed.',
                    'Storage widths do not establish C++ types, ownership, class size or completeness.',
                    'Secondary edges require a named adjustment and a unique primary target.'])
