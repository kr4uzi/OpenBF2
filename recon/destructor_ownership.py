"""Propose the class introducing a virtual destructor pair in a frozen ia32 study.

RTTI and a derived vtable alone cannot decide whether the base destructor was
virtual. Corroborate with typed constructor arguments and the independent
owner's destruction paths. Only the subsequent compiler comparison can judge
the proposal. No teardown code or call site is changed here.
"""
from contextlib import closing
from hashlib import sha256
import re
import struct

from match import ELF

from . import comparison, disasm, type_declarations
from .config import ReconError
from .type_evidence import TypeEvidence, key, unique
from .type_signatures import qualified


PROGRAM = 'bf2-linux-ia32'
BASE = '4dice3hfe7console7Console'
DERIVED = '4dice3hfe7console12LocalConsole'
OWNER = '4dice3hfe7console18InteractiveConsole'
OUTER_BASE = '4dice3hfe2io7Console'
BACKEND = 'IO/Console/BackendConsole.h'
LOCAL = 'IO/Console/LocalConsole.h'
PINS = {
    BACKEND: '11970fb893a7d0c790ac406f8ac71a60dcf6a50359927585fa3fda55a993b56a',
    LOCAL: 'b908db80d9b222c4517485ce2886e576c04cc604d9e594f53953c16d2d1ff3c7',
}
VARIANTS = ('D0', 'D1', 'D2')


def _require(ok, message):
    if not ok:
        raise ReconError('destructor ownership: '+message)


def _name(encoded):
    return qualified('_ZTIN'+encoded+'E')


def _symbol(reader, name, *, ordinary=False):
    symbol = unique(reader.program.functions.get(name, ()), name)
    p = reader.program
    _require(symbol.binding in ((1, 2) if ordinary else (1,)) and not symbol.visibility and 0 < symbol.size <= 4096
             and reader.methods[symbol.value] == [symbol]
             and p.at(symbol.value, symbol.size)[0] == symbol.section
             and p.section(symbol.section).flags & 6 == 6 and not p.relocated(symbol.value, symbol.size),
             'ambiguous or unsupported method '+name)
    return symbol


def primary(read, derived, base, slot, *, base_must_be_root=True):
    """Check one public, zero-offset base and its derived primary destructor pair.

    Pass a TypeEvidence reader and nested Itanium class components without
    the _ZTVN prefix or E suffix (e.g. '4demo5Child'). The slot is the
    zero-based D1 index, followed by D0. Return (proof, primary_slots), with
    D0/D1/D2 symbol IDs, addresses and slot lists under proof['methods'].
    Setting base_must_be_root=False permits a longer single public chain.
    This looks at symbol metadata and RTTI, never at method instructions.
    """
    _require(type(slot) is int and slot >= 0, 'invalid destructor index')
    reader = read
    table = reader.describe('_ZTVN'+derived+'E')
    group = unique(table['groups'], 'primary table')
    info = unique(reader.objects['_ZTIN'+base+'E'], 'direct base')
    hierarchy = table['hierarchy']
    _require((not base_must_be_root or len(hierarchy) == 2) and key(info) in hierarchy
             and hierarchy[table['type']]['bases'] == [dict(type=key(info), offset=0, public=True)]
             and all(len(c['bases']) <= 1 and all(b['public'] and b['offset'] == 0 for b in c['bases'])
                     for c in hierarchy.values()),
             'unexpected or ambiguous base hierarchy')
    for name in (table['name'], *(c['name'] for c in hierarchy.values())):
        obj = unique(reader.objects[name], name)
        _require(not reader.program.relocated(obj.value, obj.size), 'dynamic type data '+name)
    slots = group['slots']
    _require(len(slots) >= slot+2, 'missing destructor slots')
    methods = {}
    for variant in VARIANTS:
        symbol = _symbol(reader, '_ZN'+derived+variant+'Ev')
        indices = [s['index'] for s in slots if s['address'] == symbol.value]
        expected = {'D1': [slot], 'D0': [slot+1], 'D2': []}[variant]
        _require(indices == expected, 'unexpected destructor slot '+variant)
        methods[variant] = dict(symbol=key(symbol), address=symbol.value, slots=indices)
    return dict(name=_name(derived), table=table['table'], rtti=table['type'], base=key(info),
                base_name=_name(base), point=group['address_point'], methods=methods), slots


def _instructions(reader, db, name):
    """Require a complete, contiguous, byte-identical indexed instruction stream."""
    symbol = _symbol(reader, name)
    result = disasm.read_function(db, name)
    _require(result and result['coverage'] and result['alias'] == 'false'
             and (result['name'], result['symbol_table'], result['symbol_index'], result['address'],
                  result['size']) == (name, symbol.table, symbol.index, symbol.value, symbol.size)
             and result['listing']['origin'] == symbol.value
             and not result['listing']['inside_instruction_jumps'], 'changed listing '+name)
    p = reader.program
    data = p.bytes(symbol.section, symbol.value-p.section(symbol.section).address, symbol.size)
    code, offset = {}, 0
    for ins in result['listing']['instructions']:
        raw = bytes.fromhex(ins['bytes'])
        _require(ins['offset'] == offset and 0 < len(raw) <= 15 and data.startswith(raw, offset),
                 'inconsistent indexed bytes '+name)
        code[offset] = raw
        offset += len(raw)
    _require(offset == len(data), 'incomplete listing '+name)
    return symbol, code


def _construct(code, point, slot):
    """Follow the two callee-saved argument registers in the supported GCC form."""
    prologue = ('55', '89e5', '56', '53', '83ec20', '8b5d08', '8b750c', '8d5308')
    expected = [bytes.fromhex(v) for v in prologue]+[b'\xc7\x03'+struct.pack('<I', point)]
    _require(list(code.values())[:len(expected)] == expected, 'unexpected constructor arguments')
    # ebx = this, esi = backend. Establish the member from the typed argument,
    # then confirm its vptr is used for the backend's final ordinary method.
    stores = [(i, int.from_bytes(raw[2:], 'little')) for i, raw in code.items()
              if len(raw) == 6 and raw[:2] == b'\x89\xb3']
    store, member = unique(stores, 'backend pointer store')
    call = unique([i for i, raw in code.items() if raw == bytes((0xff, 0x50, 4*slot))],
                  'constructor backend dispatch')
    _require(23 <= store < call-5 and code.get(call-5) == b'\x8b\x06'
             and code.get(call-3) == b'\x89\x34\x24', 'wrong dispatch receiver')
    for pos, raw in code.items():
        if (pos != store and len(raw) >= 6 and raw[0] in (0xc6, 0xc7, 0x89, 0x88)
                and raw[1] & 0xc7 == 0x83):
            offset = int.from_bytes(raw[2:6], 'little')
            width = 1 if raw[0] in (0xc6, 0x88) else 4
            _require(offset+width <= member or offset >= member+4, 'conflicting backend store')
        if not 23 <= pos < call-5:
            continue
        # Supported stores, direct calls, scratch registers and the counted
        # initialization loop. No replacement of esi/ebx or branch around the store.
        if raw[0] in (0xc6, 0xc7, 0x89) and len(raw) > 1 and raw[1] < 0xc0:
            continue
        if raw[0] == 0x8d and len(raw) > 1 and raw[1] & 0x38 in (0, 8, 16):
            continue
        if raw[0] in (0xe8, 0xb8, 0xb9, 0xba) and len(raw) == 5:
            continue
        if raw in (b'\x31\xc0', b'\x4a', b'\x83\xc0\x04', b'\x83\xfa\xff', b'\x8d\xb6'+bytes(4)):
            continue
        if raw.startswith(b'\xf0\x83\x05') and len(raw) == 8:
            continue
        if (raw[0] == 0x75 and len(raw) == 2 and raw[1] >= 128
                and pos+2+raw[1]-256 in code and 23 <= pos+2+raw[1]-256 < pos < store):
            continue
        raise ReconError('destructor ownership: unsupported constructor data flow')
    return dict(member=member, store=store, dispatch=call, slot=slot)


def _destroy(code, address, point, member, delete, variant, outer_point):
    """The member, not the owner, must flow straight to unsized operator delete."""
    prefix = ('55', '89e5', '57', '56', '53', '83ec7c', '8b4508', '894594')
    expected = [bytes.fromhex(v) for v in prefix]+[
        b'\xc7\x00'+struct.pack('<I', point), b'\x8b\x80'+struct.pack('<I', member), b'\x89\x04\x24']
    _require(list(code.values())[:len(expected)] == expected, 'unexpected destructor backend load')
    calls = [pos for pos, raw in code.items() if len(raw) == 5 and raw[0] == 0xe8
             and (address+pos+5+int.from_bytes(raw[1:], 'little')) & 0xffffffff == delete]
    _require(len(calls) == (2 if variant == 'D0' else 1) and calls[0] == sum(map(len, expected))
             and not any(raw[0] == 0xff and raw[1] & 0x38 in (16, 32) for raw in code.values() if len(raw) > 1),
             'contrary or ambiguous backend deallocation')
    if variant == 'D0':
        own = calls[1]
        _require(code.get(own-12) == b'\x8b\x4d\x94' and code.get(own-9) == b'\xc7\x01'+struct.pack('<I', outer_point)
                 and code.get(own-3) == b'\x89\x0c\x24', 'ambiguous owner deallocation')
    return dict(load=sum(map(len, expected[:-2])), member_delete=calls[0], owner_delete=calls[1:])


def evidence(program, db, methods):
    reader = TypeEvidence(program)
    _require(not reader.objects.get('_ZTVN'+BASE+'E') and
             not any(s.name.startswith('_ZN'+BASE+'D') for s in program.symtab),
             'base destructor or competing base table present')
    local, slots = primary(reader, DERIVED, BASE, len(methods))
    _require(len(slots) == len(methods)+2, 'unexpected backend slot count')
    seen = set()
    for slot, method in zip(slots, methods):
        target = unique(slot['targets'], 'backend method')
        prefix = '_ZN'+DERIVED+str(len(method))+method+'E'
        _require(target['name'].startswith(prefix) and target['name'] not in seen
                 and key(_symbol(reader, target['name'], ordinary=True)) == target['symbol'], 'backend slot '+method)
        seen.add(target['name'])
    local['ordinary_slots'] = [dict(index=s['index'], **s['targets'][0]) for s in slots[:-2]]
    owner, _ = primary(reader, OWNER, OUTER_BASE, 0)
    owner['constructors'] = {}
    for variant in ('C1', 'C2'):
        # Itanium S1_ refers to the enclosing dice::hfe::console namespace.
        symbol, code = _instructions(reader, db, '_ZN'+OWNER+variant+'EPNS1_7ConsoleE')
        site = _construct(code, owner['point'], len(methods)-1)
        _require(site['member'] == 0x1bc, 'unexpected backend offset')
        owner['constructors'][variant] = dict(symbol=key(symbol), address=symbol.value, **site)
    delete = unique([p for p, n in program.plt.items() if n == '_ZdlPv'], 'unsized operator delete')
    outer = unique(reader.objects['_ZTVN'+OUTER_BASE+'E'], 'owner base table')
    for variant in VARIANTS:
        symbol, code = _instructions(reader, db, '_ZN'+OWNER+variant+'Ev')
        owner['methods'][variant].update(_destroy(code, symbol.value, owner['point'], site['member'],
                                                   delete, variant, outer.value+8))
    return dict(program_sha256=sha256(program.data).hexdigest(), derived=local, owner=owner,
                member=site['member'], deallocator=dict(name='_ZdlPv', plt=delete))


def _edit(base, local):
    left, right = (unique(type_declarations.analyze(text)['declarations'], 'class declaration')
                   for text in (base, local))
    _require(left['name'] == _name(BASE) and right['name'] == _name(DERIVED)
             and not left['bases'] and not right['virtuals'] and not left['issues'] and not right['issues']
             and right['bases'] == [dict(name='Console', public=True, virtual=False)], 'backend declarations')
    methods = left['virtuals']
    _require(len(methods) >= 2 and methods[-1]['name'] == '~Console' and methods[-1]['access'] == 'public'
             and all(m['pure'] and m['access'] == 'public' for m in methods[:-1])
             and methods[-2]['name'] == 'getParser', 'backend virtual declarations')
    old, new = '    virtual ~Console() {}\n', '    ~LocalConsole();\n'
    _require(base.count(old) == local.count(new) == 1, 'unexpected destructor declaration')
    changed = (base.replace(old, ''), local.replace(new, '    virtual ~LocalConsole();\n'))
    for text in changed:
        comparison.style(text, header=True)
    return changed, [m['name'] for m in methods[:-1]]


def propose(config, files, root):
    """Return a complete isolated source map and replayable linked observations."""
    affected = {path: files.get(root+path) for path in PINS}
    for path, digest in PINS.items():
        _require(isinstance(affected[path], bytes) and sha256(affected[path]).hexdigest() == digest,
                 'changed or missing input '+path)
    (base, local), methods = _edit(affected[BACKEND].decode(), affected[LOCAL].decode())
    program = ELF.read(config.original(PROGRAM))
    db = disasm.open_index(config, PROGRAM, expected_sha=sha256(program.data).hexdigest())
    _require(db is not None, 'missing disassembly index')
    with closing(db):
        proof = evidence(program, db, methods)
    result = files | {root+BACKEND: base.encode(), root+LOCAL: local.encode()}
    proof['headers'] = {path: dict(before=d, after=sha256(result[root+path]).hexdigest()) for path, d in PINS.items()}
    return result, proof
