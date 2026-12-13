"""Read the editor's MemStream diagnostics in memory. No reconstruction or scoring."""
import argparse
from contextlib import closing
from hashlib import sha256
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from match import ELF
from match.pe import PE
from recon import disasm, editor_units, extract, retail, retail_streams as streams
from recon.config import Config, ReconError
from recon.media import open_regular
from recon.retail_calls import linux_calls
from recon.retail_dispatch import _operands, _storage, highlow
from recon.retail_event import Cursor, STRING_CTOR, STRING_DTOR, locate, require
from recon.retail_tables import _targets
from recon.type_evidence import TypeEvidence, key, unique
from recon.type_signatures import _names
from recon.util import dumps


def _editor(config, path):
    settings, _ = editor_units._mapping(config)
    spec = settings['sources']['editor']
    pin = editor_units.read(config)['bf2-client']['editor']
    with open_regular(path.parent, path.name) as stream:
        image = extract.View(stream)
        require(image.size == spec['size'] and sha256(b''.join(image.chunks())).hexdigest() == spec['sha256'],
                'unexpected editor installer')
        cab = extract.READERS[spec['kind']](image)
        i = unique([i for i, f in enumerate(cab.files)
                    if f.groups == ['Editor Root'] and f.path == pin['name']], 'editor executable')
        require(0 < cab.files[i].size <= 32 << 20, 'unexpected editor image size')
        data = b''.join(cab.extract(i))  # Exhaust the member for its cabinet integrity checks.
        require(sha256(data).hexdigest() == pin['sha256'], 'editor image digest mismatch')
        return PE(data), spec['sha256']


def _filename(pe):
    suffix = b'IO\\File\\MemStream.cpp\0'
    data = [(rva, pe.read_range(rva, size)) for rva, size, _, code in pe._sections if not code]
    pos = locate(data, suffix, 'editor source suffix')
    start, raw = unique([(r, d) for r, d in data if r <= pos < r+len(d)], 'source section')
    offset = raw.rfind(b'\0', max(0, pos-start-512), pos-start)
    require(offset >= 0 and (start+offset+1 == pos or raw[pos-start-1] == 92), 'unbounded source path')
    _storage(pe, start+offset+1, pos+len(suffix)-start-offset-1, writable=False)
    return start+offset+1


def _import(c, expected):
    dll, name = c.pe.imports.get(c.absolute('ff 15'), ('', ''))
    require(dll.lower() == 'msvcp71.dll' and name == expected, 'unexpected string operation')


def _site(c, field, path):
    """The conditional branch must skip the complete diagnostic and two string destructions."""
    before = c.pe.read_range(field-64, 64, executable=True)
    c.pc = start = locate([(field-64, before)], bytes.fromhex('55 8b ec 81 ec'), 'diagnostic frame')
    frame = c.op('55 8b ec 81 ec', 4)
    require(56 < frame <= 4096 and not frame % 4, 'invalid diagnostic frame')
    c.pc = field-17
    condition = c.op('', 1)
    require(condition in (0x74, 0x75), 'missing diagnostic guard')
    resume = c.pc+1+c.op('', 1, signed=True)
    expression = c.absolute('68')
    raw = c.pe.read_range(expression, 96).partition(b'\0')
    require(raw[1] and raw[0] and raw[0].isascii() and raw[0].decode().isprintable(), 'bad expression')
    _storage(c.pe, expression, len(raw[0])+1, writable=False)
    c.op('8d 4d e4')
    _import(c, STRING_CTOR)
    require(c.pc+1 == field and c.absolute('68') == path, 'unexpected filename reference')
    c.op('8d 4d c8')
    _import(c, STRING_CTOR)
    c.op('8d 45 e4 50')  # expression argument
    short = c.pe.read_range(c.pc, 1) == b'\x6a'
    line = c.op('6a', 1, signed=True) if short else c.op('68', 4)
    require(0 < line <= 65535, 'invalid source line')
    kind = c.op('8d 4d c8 51 6a', 1)  # filename argument followed by the diagnostic kind
    calls = []
    for _ in range(2):
        require(c.op('8d 8d', 4, signed=True) == -frame, 'different diagnostic receiver')
        calls.append(c.call())
    c.op('8d 4d c8')
    _import(c, STRING_DTOR)
    c.op('8d 4d e4')
    _import(c, STRING_DTOR)
    require(c.pc == resume and calls[0] != calls[1], 'incomplete diagnostic guard or call pair')
    _operands(c.fixups, start, resume-start,
              *(f-start for f in (field-14, field-5, field, field+9, resume-13, resume-4)))
    return dict(rva=start, expression=raw[0].decode(), line=line, kind=kind, frame=frame,
                call_rvas=calls, resume_rva=resume)


def _sites(c):
    path = _filename(c.pe)
    ptr = (c.pe.base+path).to_bytes(4, 'little')
    fields = [f for f in c.fixups if c.pe.read_range(f, 4) == ptr]
    require(len(fields) == 7, 'unexpected number of filename references')
    rows = [_site(c, f, path) for f in fields]
    require(len({r['line'] for r in rows}) == len({r['rva'] for r in rows}) == 7
            and len({(tuple(r['call_rvas']), r['kind'], r['frame']) for r in rows}) == 1,
            'inconsistent editor diagnostics')
    return {r['rva']: r for r in rows}


def _sync(c, read):
    """Follow the zero return and nonzero transfer paths up to the data test."""
    # Save EBX and the count register, load n (second argument) and test it.
    c.op('53 56 8b 75 0c 85 f6' if read else '53 57 8b 7d 0c 85 ff')
    c.op('8b d9')  # preserve this in EBX without disturbing the test flags
    nonzero = c.branch('75')
    c.op('5e' if read else '5f')
    c.op('33 c0 5b 8b e5 5d c2 08 00')  # return zero, pop both arguments
    require(c.pc == nonzero, 'nonzero count bypasses the data check')
    c.op('83 7b 0c 00')  # compare this->data with zero, then load buffer
    c.op('57 8b 7d 08' if read else '56 8b 75 08')


def _guard(c, row, method):
    """Connect the projected entry to the expression push and the diagnostic skip."""
    c.pc = row['rva']
    require(c.op('55 8b ec 81 ec', 4) == row['frame'], 'different diagnostic frame')
    read = method in ('read', 'beginRead')
    if method == 'setMaxSize':
        c.op('56 8b f1 83 7e 0c 00 57')  # this->data must still be null
        resume = c.branch('74')
    elif method in ('endRead', 'endWrite'):
        c.op('56 8b 75 08 85 f6')  # first argument is the result pointer
        resume = c.branch('75')
    else:
        if method in ('read', 'write'):
            _sync(c, read)
        elif method == 'beginRead':
            # Secondary this in ESI, buffer in EDI. Data is at +8 from this.
            c.op('53 56 8b f1 83 7e 08 00')
            c.op('57 8b 7d 08')
        elif method == 'beginWrite':
            # Buffer in ESI, secondary this in EDI.
            c.op('53 56 8b 75 08 57 8b f9')
            c.op('83 7f 08 00')
        else:
            raise ValueError('unknown stream diagnostic')
        missing_data = c.branch('74')
        c.op('85 ff' if read else '85 f6')
        resume = c.branch('75')
        require(c.pc == missing_data, 'missing data bypasses diagnostic')
    require(resume == row['resume_rva'], 'different diagnostic continuation')
    # The first relocated operand is the expression push already checked by _site.
    _operands(c.fixups, row['rva'], c.pc-row['rva'])
    c.absolute('68')
    c.pc = resume
    if method in ('beginRead', 'beginWrite'):
        c.op('8b 5d 10')  # transfer length
        # MOVS copies from ESI to EDI. The stream side adds the second argument
        # to its data pointer while the opposite register retains the buffer.
        c.op('8b 76 08 03 75 0c' if read else '8b 7f 08 03 7d 0c')
        c.op('8b cb 8b d1 c1 e9 02 f3 a5')  # length / 4 words
        c.op('8b ca 83 e1 03 6a 0c f3 a4')  # remaining bytes
    elif method in ('endRead', 'endWrite'):
        c.op('8b 46 08 5e 8b e5 5d c2 04 00')
        row['name_basis'] = 'Linux slot projection. The editor result checks and returns are indistinguishable.'
    if c.pc != resume:
        _operands(c.fixups, resume, c.pc-resume)


def _helper(c, setter, write, helper):
    # setSize compares its argument to capacity and calls the helper on growth.
    c.pc = setter
    c.op('55 8b ec 56 57 8b 7d 08 8b f1 3b 7e 14 76 06 57')
    require(c.call() == helper['rva'], 'different setSize target')
    _operands(c.fixups, setter, c.pc-setter)
    # Follow write's zero-limit path to the capacity check. Follow the
    # doubling arm and require that the other size choice uses the same call.
    c.pc = write['resume_rva']
    c.op('8b 43 1c 85 c0')
    c.pc = c.branch('74')
    require(c.pc > write['resume_rva'], 'backwards write branch')
    c.op('8b 4b 18 8b 43 14 03 cf 3b c8')
    after = c.branch('76')
    c.op('3b c7 8b cb')
    double = c.branch('73')
    c.op('8d 14 78 52')
    shared = c.branch('eb')
    require(c.pc == double, 'inconsistent write growth branch')
    c.op('03 c0 50')
    require(c.pc == shared and c.call() == helper['rva'] and c.pc == after, 'different write growth target')
    _operands(c.fixups, write['resume_rva'], c.pc-write['resume_rva'])
    c.pc = helper['resume_rva']
    c.op('8b 7d 08 57')
    c.call()
    c.op('83 c4 04 89 7e 14 5f 89 46 0c')  # capacity and data stores
    _operands(c.fixups, helper['resume_rva'], c.pc-helper['resume_rva'])


def _linux_frame(elf, symbol):
    code = elf.bytes(*elf.at(symbol.value, symbol.size), symbol.size)
    for prefix in ('55 89 e5 81 ec', '55 31 c0 89 e5 81 ec'):
        op = bytes.fromhex(prefix)
        if len(code) >= len(op)+4 and code.startswith(op):
            return int.from_bytes(code[len(op):len(op)+4], 'little')
    raise ValueError('unsupported Linux reservation')


def _link(c, sites, evidence, db):
    shape = streams.interface.interface(evidence, 'MemStream')
    ids = streams.interface.identifiers(evidence, db, shape, review=True)
    stream = unique(evidence.objects['_ZN4dice3hfe2io11IID_IStreamE'], 'IStream identifier')
    tables = list(streams.prefixes(c.pe, c.fixups))
    possible = [(r, t) for r, t in tables if t[4] in sites and t[5] in sites]
    candidates, _ = streams.identify(c.pe, c.fixups, possible,
                                     streams.interface._word(evidence, stream.value), review=True)
    primary = unique([row for row in candidates if row['ids'] == ids], 'editor stream table')
    methods = [dict(s, windows_rva=primary['targets'][s['windows_slot']]) for s in shape['slots']]
    secondary = unique(streams.retail_stream_secondary.check(evidence, 'MemStream', c.pe, c.fixups,
                                                            methods, tables), 'secondary observation')
    require(secondary['state'] == 'agree' and secondary['subobject_offset'] == 4, 'secondary table unproved')
    addresses = [primary['table_rva'], secondary['windows_table_rva']]
    targets = [_targets(c, addresses[0], 17), _targets(c, addresses[1], 16)]
    groups = evidence.describe('_ZTVN4dice3hfe2io9MemStreamE')['groups']
    elf = evidence.program
    linked = {}
    for group, start, roles in ((0, 4, ('read', 'write')), (0, 16, ('setSize',)),
                                (1, 12, ('beginRead', 'endRead', 'beginWrite', 'endWrite'))):
        for i, role in enumerate(roles, start):
            item = unique(groups[group]['slots'][i]['targets'], 'MemStream role')
            name = item.get('target_name', item['name'])
            require(_names(name[3:])[0] == ['dice', 'hfe', 'io', 'MemStream', role]
                    and item.get('this_adjustment', 0) == -4*group, 'unexpected stream method')
            linked[role] = (elf.function(name), group, i, targets[group][i])
    used = {v[3] for role, v in linked.items() if role != 'setSize'}
    require(len(used) == 6 and used <= sites.keys(), 'unlinked or repeated virtual site')
    helper = unique(list(sites.keys()-used), 'allocation helper')
    for role, (_, _, _, rva) in linked.items():
        if role != 'setSize':
            _guard(c, sites[rva], role)
    _guard(c, sites[helper], 'setMaxSize')
    _helper(c, linked['setSize'][3], sites[linked['write'][3]], sites[helper])
    symbol = elf.function('_ZN4dice3hfe2io9MemStream10setMaxSizeEj')
    for role in ('setSize', 'write'):
        calls = linux_calls(elf, db, linked[role][0])
        site = unique([site for site, target in calls if target == symbol.value], 'Linux growth helper call')
        require(elf.bytes(*elf.at(site), 1) == b'\xe8', 'expected a direct growth helper call')
    linked['setMaxSize'] = (symbol, None, None, helper)
    for role, (symbol, group, slot, rva) in linked.items():
        if role != 'setSize':
            sites[rva].update(method=role, group=group, slot=slot, linux_symbol=key(symbol),
                              linux_frame=_linux_frame(elf, symbol))
    return addresses


def collect(config, installer):
    pe, pin = _editor(config, Path(installer))
    elf, linux_sha = retail._original(config, retail.LINUX, ELF)
    c = Cursor(pe, highlow(pe))
    sites = _sites(c)
    db = disasm.open_index(config, retail.LINUX, expected_sha=linux_sha)
    require(db is not None, 'missing Linux disassembly index')
    with closing(db):
        tables = _link(c, sites, TypeEvidence(elf), db)
    return dict(scope='Cross-version diagnostic hints only. Linux source expansion remains unknown.',
                installer_sha256=pin, program_sha256=sha256(pe.data).hexdigest(), linux_sha256=linux_sha,
                table_rvas=tables, sites=sorted(sites.values(), key=lambda row: row['line']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--installer', type=Path, required=True)
    args = parser.parse_args()
    try:
        print(dumps(collect(Config(Path(__file__).resolve().parents[1]), args.installer)), end='')
    except (OSError, ValueError, ReconError, KeyError, IndexError) as error:
        parser.error(str(error))
