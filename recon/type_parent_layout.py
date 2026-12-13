"""Linked ia32 entry-block observations for the two inherited Camera providers.

Each expression is anchored to a unique function entry. Only address operands
and verified frame displacements vary. No later branches or teardown paths are
interpreted. These observations never score a candidate.
"""
import re

from .type_camera import _Symbols
from .type_evidence import TypeEvidence, key


OBJECT = '_ZTVN4dice3hfe5world6ObjectE'
ROTATIONAL = '_ZTVN4dice3hfe5world16RotationalBundleE'
TABLES = frozenset((OBJECT, ROTATIONAL))

# Object spills this across IObject::IObject. Its secondary address point
# survives the call in esi (C1) or ebx (C2). The other store is at +132.
_OBJECT_HEAD = rb'\x55\x89\xe5\x57\x56'
_FRAME = rb'\x53\x81\xec(?P<frame>.{4})'
_SPILL = (rb'\x8b\x45\x08\x89\x85(?P<spill>.{4})\x89\x04\x24'
          rb'\xe8(?P<base>.{4})\x8b\x95(?P=spill)')
_OBJECT_C1 = re.compile(
    _OBJECT_HEAD+rb'\xbe(?P<a>.{4})'+_FRAME+rb'\xbb\x01\x00\x00\x00'+_SPILL+
    rb'(?P<p0>\xc7\x02(?P<p>.{4}))(?P<a0>\x89\xb2\x80\x00\x00\x00)', re.S)
_OBJECT_C2 = re.compile(
    _OBJECT_HEAD+_FRAME+rb'\xbb(?P<a>.{4})'+_SPILL+
    rb'\xb9\x01\x00\x00\x00\x89\x8a\x84\x00\x00\x00'
    rb'(?P<p0>\xc7\x02(?P<p>.{4}))(?P<a0>\x89\x9a\x80\x00\x00\x00)', re.S)
_OBJECT_D = re.compile(
    rb'\x55\xb8(?P<a>.{4})\x89\xe5\x56\x53\x81\xec\x60\x01\x00\x00'
    rb'\x8b\x5d\x08\xf6\x43\x04\x20(?P<p0>\xc7\x03(?P<p>.{4}))'
    rb'(?P<a0>\x89\x83\x80\x00\x00\x00)', re.S)

# RotationalBundle passes this and the template from esi and edi. The
# unadjusted receiver in esi and the address point in ebx are callee-saved.
_ROT_C = re.compile(
    rb'\x55\x89\xe5\x57\x56\x53\x83\xec\x4c\xbb(?P<a>.{4})'
    rb'\x8b\x75\x08\x8b\x7d\x0c\x89\x34\x24\x89\x7c\x24\x04\xe8(?P<base>.{4})'
    rb'(?P<p0>\xc7\x06(?P<p>.{4}))\xb8\x00\x00\x00\x00\x8d\x96\x40\x01\x00\x00'
    rb'\x89\x86\x40\x01\x00\x00\xb9(?P<b>.{4})(?P<b0>\x89\x8e\x3c\x01\x00\x00)'
    rb'\x8d\x8e\x70\x01\x00\x00(?P<a0>\x89\x9e\x80\x00\x00\x00)', re.S)
_ROT_D = re.compile(
    rb'\x55\xb8(?P<a>.{4})\x89\xe5\x83\xec\x08\x89\x5d\xfc\x8b\x5d\x08'
    rb'\x8b\x93\xa0\x01\x00\x00(?P<a0>\x89\x83\x80\x00\x00\x00)'
    rb'\xb8(?P<b>.{4})\x85\xd2(?P<p0>\xc7\x03(?P<p>.{4}))'
    rb'(?P<b0>\x89\x83\x3c\x01\x00\x00)', re.S)


def _function(symbols, name):
    fn, code = symbols.function(name)
    if fn.binding != 1 or len(code) != fn.size or any(
            s is not fn and s.section == fn.section and s.kind == 2
            and s.value < fn.value+fn.size and fn.value < s.value+max(1, s.size)
            for s in symbols.image.symtab):
        raise ValueError('overlapping or unsupported definition '+name)
    return fn, code


def _read(symbols, table, variant, name):
    obj = table['name'] == OBJECT
    ctor = variant.startswith('C')
    pattern = ({'C1': _OBJECT_C1, 'C2': _OBJECT_C2}.get(variant, _OBJECT_D) if obj
               else _ROT_C if ctor else _ROT_D)
    fn, code = _function(symbols, name)
    match = pattern.match(code)
    if not match:
        raise ValueError('unsupported entry sequence')
    common = dict(name=name, symbol=key(fn), variant=variant, access='write', size=4)
    if ctor:
        if obj:
            # Three saved registers occupy ebp-12..ebp. Reserve the bottom
            # word of the frame for the outgoing argument.
            frame = int.from_bytes(match['frame'], 'little')
            distance = -int.from_bytes(match['spill'], 'little', signed=True)
            if not 16 <= distance <= frame+8 <= 65536 or (distance | frame) % 4:
                raise ValueError('unsupported receiver spill')
        base = '7IObject' if obj else '6Bundle'
        graph = table['hierarchy']
        primary = [graph[b['type']]['name'] for b in graph[table['type']]['bases'] if b['offset'] == 0]
        prefix = 'N4dice3hfe5world'+base
        target, _ = _function(symbols, '_Z'+prefix+'C2E'+('v' if obj else 'PKNS1_14BundleTemplateE'))
        call = fn.value+match.end('base')+int.from_bytes(match['base'], 'little', signed=True)
        if primary != ['_ZTI'+prefix+'E'] or call != target.value:
            raise ValueError('unconfirmed direct primary base constructor')
        common['base_constructor'] = key(target)
    offsets = {'p': 0, 'a': 128} if obj else {'p': 0, 'a': 128, 'b': 316}
    stores = [dict(common, offset=offset, instruction_offset=match.start(label+'0'),
                   address_point=int.from_bytes(match[label], 'little'))
              for label, offset in offsets.items()]
    points = {g['subobject_offset']: g['address_point'] for g in table['groups']}
    if len(points) != len(table['groups']) or {r['offset']: r['address_point'] for r in stores} != points:
        raise ValueError('vptr stores disagree with linked address points')
    return sorted(stores, key=lambda row: row['instruction_offset'])


def enrich(image, table, layout):
    """Add complete per-variant observations without replacing generic findings."""
    if (table['name'] not in TABLES or layout['table'] != table['table']
            or TypeEvidence(image).describe(table['name']) != table):
        raise ValueError('requires matching original parent type evidence')
    symbols = _Symbols(image)
    writes, issues = list(layout['vptr_writes']), list(layout['ambiguities'])
    suffix = 'EPKNS1_15IObjectTemplateE' if table['name'] == OBJECT else 'EPKNS1_24RotationalBundleTemplateE'
    for variant in ('C1', 'C2', 'D0', 'D1', 'D2'):
        name = '_Z'+table['name'][4:-1]+variant+(suffix if variant.startswith('C') else 'Ev')
        try:
            rows = _read(symbols, table, variant, name)
        except ValueError as error:
            issues.append(dict(name=name, variant=variant, reason=str(error)))
            continue
        if not any(w['name'] == name for w in writes):
            writes.extend(rows)
        issues = [r for r in issues if not (r.get('symbol') == rows[0]['symbol']
                  and r.get('reason') == 'unsupported sequence or vptr placements')]
    return dict(layout, vptr_writes=writes, ambiguities=issues)
