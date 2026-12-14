"""Corroborate a Windows vote-manager call chain from the two original images.

The supported IA-32 instruction forms describe the event registration, thiscall
adapter and singleton construction. A root identifies a proposed entry only.
These observations supply neither a function extent nor a match verdict.
"""
from contextlib import closing
from hashlib import sha256
import re
import sqlite3
import struct

from . import disasm
from .config import ReconError
from .retail_calls import linux_calls
from .retail_dispatch import highlow
from .type_evidence import TypeEvidence, key, unique


EVENT = 'N4dice3hfe9VoteEvent'
STRING_CTOR = '??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z'
STRING_DTOR = '??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ'
MANAGER = '_ZN4dice3hfe17ServerVoteManager'
ROLES = dict(executeServer='_Z'+EVENT+'13executeServerEi',
             getInstance=MANAGER+'11getInstanceEv',
             receiveVote=MANAGER+'11receiveVoteEiRKNS0_9VoteEventE',
             manager_ctor=MANAGER+'C1Ev', vote_ctor='_ZN4dice3hfe4VoteC1Ev')


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def linux(config, elf):
    evidence = TypeEvidence(elf)
    table = evidence.describe('_ZTV'+EVENT+'E')
    slots = unique(table['groups'], 'event table group')['slots']
    # The ELF ABI supplies two destructor slots where the PE has one.
    expected = {4: '_Z'+EVENT+'D1Ev', 5: '_Z'+EVENT+'D0Ev',
                6: '_ZNK4dice3hfe9VoteEvent7getTypeEv', 10: ROLES['executeServer']}
    require(len(slots) == 13 and all(unique(slots[i]['targets'], 'event slot')['name'] == name
                                     for i, name in expected.items()), 'unexpected event interface')
    event = unique(evidence.objects['_ZN4dice3hfe6GEVoteE'], 'event number')
    number = unique(evidence.words(event), 'event number word')
    getter = elf.function(expected[6])
    data = elf.bytes(getter.section, getter.value-elf.section(getter.section).address, getter.size)
    # push ebp, load the global, establish and release the frame, return
    require(data == b'\x55\xa1'+struct.pack('<I', event.value)+b'\x89\xe5\x5d\xc3',
            'different ELF event getter')

    symbols = {role: elf.function(name) for role, name in ROLES.items()}
    require(all(len(evidence.methods[s.value]) == 1 for s in symbols.values()), 'aliased Linux method')
    db = disasm.open_index(config, 'bf2-linux-ia32', expected_sha=sha256(elf.data).hexdigest())
    require(db is not None, 'missing original Linux disassembly')
    with closing(db):
        def targets(role):
            symbol = symbols[role]
            start = elf.section(symbol.section).address
            return [address for site, address in linux_calls(elf, db, symbol)
                    if elf.bytes(symbol.section, site-start, 1) == b'\xe8']

        require(targets('executeServer') == [symbols[r].value for r in ('getInstance', 'receiveVote')],
                'unexpected Linux event calls')
        require(targets('getInstance').count(symbols['manager_ctor'].value) == 1 and
                targets('manager_ctor')[:3] == [symbols['vote_ctor'].value]*3,
                'unexpected Linux construction calls')
    return number, table['table'], symbols


def locate(sections, value, description):
    result = None
    for start, data in sections:
        offset = data.find(value)
        if offset >= 0:
            require(result is None and data.find(value, offset+1) < 0, 'ambiguous '+description)
            result = start+offset
    require(result is not None, 'missing '+description)
    return result


class Cursor:
    """Consume only known instructions and check every absolute address field."""
    def __init__(self, pe, fixups):
        self.pe, self.fixups = pe, fixups
        self.pc = 0

    def op(self, code, width=0, *, signed=False):
        opcode = bytes.fromhex(code)
        raw = self.pe.read_range(self.pc, len(opcode)+width, executable=True)
        require(raw.startswith(opcode), 'unsupported instruction in event chain')
        self.pc += len(raw)
        return int.from_bytes(raw[len(opcode):], 'little', signed=signed)

    def pointer(self, field):
        require(field in self.fixups, 'missing HIGHLOW pointer in event chain')
        rva = int.from_bytes(self.pe.read_range(field, 4), 'little')-self.pe.base
        require(rva > 0, 'invalid absolute pointer')
        return rva

    def absolute(self, code):
        self.op(code, 4)
        return self.pointer(self.pc-4)

    def call(self):
        delta = self.op('e8', 4, signed=True)
        target = self.pc+delta
        self.pe.read_range(target, 1, executable=True)
        return target

    def branch(self, code):
        delta = self.op(code, 1, signed=True)
        return self.pc+delta


def _local(c, opcode, expected=None):
    """Decode register and signed displacement for [ebp + disp8/disp32]."""
    modrm = c.op(opcode, 1)
    reg = modrm >> 3 & 7
    require(modrm & 0xc7 in (0x45, 0x85) and (expected is None or reg == expected),
            'unsupported event local')
    offset = c.op('', 1 if modrm < 0x80 else 4, signed=True)
    require(offset < 0, 'expected stack local')
    return reg, offset


def _registration_args(c, string, event, *, saved_name=False):
    # Only the helper preserves the caller's name in ESI across the event
    # constructor. Consume each known value on its argument push.
    registers = {6: ('name', string)} if saved_name else {}
    args = []
    table = None
    for _ in range(7):
        op = c.pe.read_range(c.pc, 1, executable=True)[0]
        if op == 0xe8:
            break
        if op in (0x8d, 0x8b, 0xa1):
            if op == 0x8d:
                require(not saved_name, 'expected saved event name')
                reg, offset = _local(c, '8d')
                require(offset == string, 'event name variable changed')
                value = ('name', offset)
            elif op == 0xa1:
                reg, value = 0, ('global', c.absolute('a1'))
            else:
                modrm = c.op('8b', 1)
                require(modrm & 0xc7 == 5, 'expected absolute load')
                reg, value = modrm >> 3 & 7, ('global', c.absolute(''))
            require(reg not in (4, 5) and reg not in registers, 'invalid event register assignment')
            registers[reg] = value
        elif op == 0x68:
            args.append(('metadata', c.absolute('68')))
        elif op == 0xff:
            args.append(('global', c.absolute('ff 35')))
        elif 0x50 <= op <= 0x57:
            c.op(f'{op:02x}')
            require(op-0x50 in registers, 'unknown event argument')
            args.append(registers.pop(op-0x50))
        elif op == 0xc7:
            require(table is None and _local(c, 'c7', 0)[1] == event, 'unexpected event vptr store')
            table = c.absolute('')
        else:
            raise ValueError('unsupported event registration instruction')
    c.call()
    require(table is not None and [kind for kind, _ in args] == ['metadata', 'name', 'global']
            and set(registers) == {1} and registers[1][0] == 'global'
            and registers[1][1] != args[2][1], 'unexpected event registration arguments')
    return table, args[2][1]


def _data_sections(pe):
    code = {rva for rva, _ in pe.code}
    return [(rva, size) for rva, size in zip(pe.section_rvas, pe.section_sizes)
            if size and rva not in code]


def registration_start(c, class_name):
    """Consume the unique name push and string constructor, returning push RVA and EBP offset."""
    require(isinstance(class_name, str) and re.fullmatch(r'[A-Za-z_][A-Za-z_0-9]{0,127}', class_name),
            'expected unqualified event class name')
    pe = c.pe
    data = ((rva, pe.read_range(rva, size)) for rva, size in _data_sections(pe))
    literal = locate(data, b'\0'+class_name.encode('ascii')+b'\0', 'event name')+1
    push = locate(pe.code, b'\x68'+struct.pack('<I', pe.base+literal), 'event name push')
    c.pc = push
    c.absolute('68')
    _, string = _local(c, '8d', 1)  # thiscall receivers in ECX
    dll, name = pe.imports.get(c.absolute('ff 15'), ('', ''))
    require(dll.lower() == 'msvcp71.dll' and name == STRING_CTOR, 'expected imported string constructor')
    return push, string


def _candidate(c, push, slots, table, event_id):
    """Check a table prefix only. Adjacent pointers cannot establish its end."""
    sections = _data_sections(c.pe)
    for rva, length in ((event_id, 4), (table, slots*4)):
        require(rva % 4 == 0 and any(start <= rva and rva+length <= start+size
                                    for start, size in sections), 'invalid event data')
    require(not table <= event_id < table+4*slots, 'event number overlaps table')
    for i in range(slots):
        target = c.pointer(table+4*i)
        require(any(start <= target < start+len(raw) for start, raw in c.pe.code),
                'non-executable event slot')
    return dict(table_rva=table, push_rva=push, number_rva=event_id)


def registration_candidate(c, class_name, slots):
    """Locate an inline registration independently of the number and getter."""
    require(type(slots) is int and 1 <= slots <= 256, 'unsupported event slot count')
    push, string = registration_start(c, class_name)
    _, event = _local(c, '8d', 1)
    require(event != string, 'overlapping event locals')
    c.call()
    return _candidate(c, push, slots, *_registration_args(c, string, event))


def helper_registration(c, class_name, slots):
    """Follow one out-of-line registration taking the constructed string in ECX."""
    require(type(slots) is int and 1 <= slots <= 256, 'unsupported event slot count')
    push, string = registration_start(c, class_name)
    require(_local(c, '8d', 1)[1] == string, 'different helper argument')
    helper = c.call()
    require(_local(c, '8d', 1)[1] == string, 'different string destructor receiver')
    dll, name = c.pe.imports.get(c.absolute('ff 15'), ('', ''))
    require(dll.lower() == 'msvcp71.dll' and name == STRING_DTOR, 'expected imported string destructor')

    c.pc = helper
    frame = c.op('55 8b ec 83 ec', 1, signed=True)
    # One word each for the vptr and cookie is the minimum visible here.
    require(frame >= 8 and frame % 4 == 0, 'invalid event helper frame')
    c.absolute('a1')
    c.op('56 8b f1 89 45 fc')  # save ESI, preserve the argument in ESI, store the frame cookie
    _, event = _local(c, '8d', 1)
    require(event == -frame, 'unexpected event helper local')
    ctor = c.call()
    require(ctor != helper, 'recursive event helper')
    table, event_id = _registration_args(c, string, event, saved_name=True)
    return dict(_candidate(c, push, slots, table, event_id), constructor_rva=ctor, helper_rva=helper)


def registration(c, number):
    candidate = registration_candidate(c, 'VoteEvent', 12)
    table, event_id = candidate['table_rva'], candidate['number_rva']
    pe = c.pe
    require(int.from_bytes(pe.read_range(event_id, 4), 'little') == number, 'different event number')
    c.pc = c.pointer(table+5*4)
    require(c.absolute('a1') == event_id, 'different event getter')
    c.op('c3')
    return table, candidate['push_rva']


def dispatch(c, table):
    c.pc = server = c.pointer(table+9*4)
    c.op('55 8b ec')  # frame
    c.op('8b 45 08')  # player id
    c.op('51 50')  # push receiver and id
    get = c.call()
    c.op('8b c8')  # result becomes the manager receiver
    receive = c.call()
    c.op('b0 01')  # true
    c.op('5d c2 04 00')
    c.pc = receive
    c.op('55 8b ec 51')  # frame, one local word
    c.absolute('a1')
    c.op('85 c0')
    c.op('89 4d fc')  # save receiver in that local
    return dict(executeServer=server, getInstance=get, receiveVote=receive)


def construction(c, roots):
    c.pc = roots['getInstance']
    instance = c.absolute('a1')
    c.op('85 c0')
    present = c.branch('75')
    allocation = c.op('68', 4)
    c.call()
    c.op('83 c4 04')
    c.op('85 c0')
    failed = c.branch('74')
    c.op('8b c8')
    roots['manager_ctor'] = c.call()
    require(c.absolute('a3') == instance, 'different singleton store')
    c.op('c3')
    require(c.pc == failed, 'unexpected allocation failure branch')
    c.op('33 c0')
    require(c.absolute('a3') == instance and c.pc == present, 'different singleton return')
    c.op('c3')

    # The first member is followed by two arrays of three more votes.
    c.pc = roots['manager_ctor']
    c.op('53 56 57')
    c.op('8b f1')
    sites = [c.pc]
    roots['vote_ctor'] = c.call()
    offsets, strides = [], []
    for i in range(2):
        offsets.append(c.op('8d be', 4) if i else c.op('8d 7e', 1, signed=True))
        require(c.op('bb', 4) == 3, 'unexpected vote array count')
        if i:
            c.op('8d 64 24 00')  # alignment
        loop = c.pc
        c.op('8b cf')
        sites.append(c.pc)
        require(c.call() == roots['vote_ctor'], 'different vote constructor target')
        strides.append(c.op('83 c7', 1, signed=True))
        c.op('83 eb 01')
        require(c.branch('75') == loop, 'unexpected vote construction loop')
    stride = strides[0]
    require(stride == strides[1] and 0 < stride <= offsets[0] and offsets[1] == offsets[0]+3*stride
            and offsets[1]+3*stride <= allocation, 'inconsistent vote arrays')
    return dict(allocation=allocation, array_offsets=offsets, stride=stride, vote_call_rvas=sites)


def discover(config, elf, pe):
    """Return only a complete, independently corroborated chain or no roots."""
    try:
        number, linux_table, symbols = linux(config, elf)
        cursor = Cursor(pe, highlow(pe))
        table, push = registration(cursor, number)
        roots = dispatch(cursor, table)
        layout = construction(cursor, roots)
        require(len(set(roots.values())) == len(roots), 'ambiguous event call targets')
        return dict(state='corroborated', reason='VoteEvent registration, dispatch and constructor calls',
                    linux_table=linux_table, windows_table_rva=table, registration_rva=push, event_id=number,
                    manager=layout, roots=[dict(role=r, linux_symbol=key(symbols[r]), windows_rva=a)
                                           for r, a in roots.items()])
    except (ValueError, ReconError, sqlite3.Error, struct.error) as error:
        return dict(state='unresolved', reason=str(error), roots=[])
