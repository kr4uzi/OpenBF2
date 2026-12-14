"""Check editor diagnostics independently of serialization candidates and scoring."""
import argparse
from hashlib import sha256
from pathlib import Path

from stream_debug_sites import _editor, _import
from recon.config import Config, ReconError
from recon.retail_dispatch import _operands, _storage, highlow
from recon.retail_event import Cursor, STRING_CTOR, STRING_DTOR, _local, locate, require
from recon.util import dumps


STATUS = 'bs.getErrorStatus() == io::BSNoError'
SITES = {
    'DemoAvailableInfo.cpp': {36: 'urlLen < 256', 43: 'mapNameLen < 256', 49: STATUS, 79: STATUS},
    'MapInfo.cpp': {55: STATUS, 89: STATUS},
    'ClientInfo.cpp': {28: STATUS, 52: STATUS},
}
# Size logs carry an empty expression and kind zero.
LOG = {'DemoAvailableInfo.cpp': (83,), 'MapInfo.cpp': (93,), 'ClientInfo.cpp': (29, 56)}
CLIENT_LOG = {29: 'dep: read clientinfo from datablock of size ',
              56: 'dep: created clientinfo marshalling buffer of size '}


def _filename(pe, file):
    suffix = ('Game\\'+file+'\0').encode()
    sections = [(r, pe.read_range(r, size)) for r, size, _, code in pe._sections if not code]
    pos = locate(sections, suffix, 'serialization filename suffix')
    start, data = next((r, b) for r, b in sections if r <= pos < r+len(b))
    before = pos-start
    end = data.rfind(b'\0', max(0, before-512), before)
    require(end >= 0 and (end+1 == before or data[before-1] == 92), 'unbounded source path')
    _storage(pe, start+end+1, before-end-1+len(suffix), writable=False)
    return start+end+1


def _literal(pe, rva, expected):
    raw = expected.encode('ascii')+b'\0'
    _storage(pe, rva, len(raw), writable=False)
    require(pe.read_range(rva, len(raw)) == raw, 'unexpected diagnostic text')


def _push_local(c, local):
    reg, slot = _local(c, '8d')
    require(reg in (0, 1, 2) and slot == local and c.op('', 1) == 0x50+reg, 'wrong diagnostic argument')


def _site(c, file, path, field):
    """Consume both string constructions and check which locals reach the diagnostic."""
    fixups = []

    def pointer(op):
        value = c.absolute(op)
        fixups.append(c.pc-4)
        return value

    def string(local=None):
        _, pos = _local(c, '8d', 1)
        require(local is None or pos == local, 'wrong string destructor')
        fixups.append(c.pc+2)
        _import(c, STRING_CTOR if local is None else STRING_DTOR)
        return pos

    c.pc = field-15
    expression = pointer('68')
    arg = string()
    require(c.pc+1 == field and pointer('68') == path, 'unexpected source path')
    filename = string()
    require(abs(arg-filename) == 28, 'overlapping diagnostic strings')
    log = c.pe.read_range(expression, 1) == b'\0'
    if log:
        if file == 'ClientInfo.cpp':
            # Only the writer computes a vector size. The reader has the input count.
            size_from_vector = c.pe.read_range(c.pc, 1) == b'\x8b'
            if size_from_vector:
                c.op('8b 43 04 3b c6 74 05 8b 73 08 2b f0')
        else:
            c.op('8b 47 04 85 c0 75 04')
            c.op('33 f6 eb 05 8b 77 08 2b f0' if file == 'DemoAvailableInfo.cpp' else
                 '33 ff eb 05 8b 7f 08 2b f8')
    _push_local(c, arg)
    line = c.op('6a', 1)
    _push_local(c, filename)
    kind = c.op('6a', 1)
    _, receiver = _local(c, '8d', 1)
    ctor = c.call()
    if log:
        require(kind == 0 and line in LOG[file], 'unexpected non-assertion reference')
        if file == 'ClientInfo.cpp':
            require(size_from_vector == (line == 56), 'unexpected size source')
            c.op('57 83 c0 40' if line == 29 else '56 83 c0 40')
            _literal(c.pe, pointer('68'), CLIENT_LOG[line])
            c.op('50')
            if line == 29:
                c.op('ff d6')
            else:
                require(pointer('ff 15') in c.pe.imports, 'missing size log operation')
        return dict(line=line, kind=kind)
    require(kind == 3 and line in SITES[file], 'unexpected assertion line or kind')
    expected = SITES[file][line]
    _literal(c.pe, expression, expected)

    # Verify the guard skips the entire message and destruction sequence.
    after_ctor = c.pc
    c.pc = start = field-17
    length = line in (36, 43)
    if length:
        c.pc = start = start-8
        c.op('8b d8 81 fb 00 01 00 00')  # compare the returned unsigned length to 256
    elif line == 28:
        c.pc = start = start-22
        c.op('8b 45 84 85 c0')
        insertion = pointer('8b 35')
        c.op('c7 45 84 00 00 00 00 c6 45 80 00')
    elif line == 52:
        c.pc = start = start-17
        c.op('8b 45 80 33 f6 3b c6 89 75 80 c6 85 7c ff ff ff 00')
    resume = c.branch('72' if length else '74')
    c.pc = after_ctor
    c.op('83 c0 40')
    message = pointer('68')
    if length:
        text = 'url length too long' if line == 36 else 'mapname length too long'
    elif line in (49, 55):
        text = 'deserialize of '+file[:-4]+' failed'
    elif file == 'ClientInfo.cpp':
        # Both operations use the same wording, including the read-side check.
        text = 'dep: stream write size mismatch, check data size members of ClientInfo'
    else:
        text = 'dep: stream write size mismatch, check data size for members of '+file[:-4]
    _literal(c.pe, message, text)
    c.op('50')
    if line == 28:
        c.op('ff d6')
    elif line == 89:
        c.op('ff d3')
        saved = c.pc
        c.pc = start = field-37
        insertion = pointer('8b 1d')
        c.op('c7 45 80 00 00 00 00 c6 85 7c ff ff ff 00')
        require(c.pc == field-17, 'unexpected message setup')
        c.pc = saved
    else:
        insertion = pointer('ff 15')
    require(insertion in c.pe.imports, 'expected imported message operation')
    c.op('83 c4 08')
    require(_local(c, '8d', 1)[1] == receiver, 'different diagnostic receiver')
    dtor = c.call()
    string(filename)
    string(arg)
    require(c.pc == resume and ctor != dtor, 'incomplete assertion branch')
    _operands(c.fixups, start, resume-start, *(v-start for v in fixups))
    return dict(file=file, line=line, expression=expected, kind=kind, rva=field-17,
                message=text, call_rvas=[ctor, dtor], insertion_rva=insertion)


def _client_log(c, line, field):
    """Follow each successful status branch to the corresponding size log."""
    start = c.pc
    if line == 56:
        # Choose the bit cursor and pass (cursor + 7) >> 3 to the buffer operation.
        c.op('83 7d 94 01 8b 85 70 ff ff ff 74 06 8b 85 74 ff ff ff')
        c.op('83 c0 07 56 c1 e8 03 50 8b cb')
        c.call()
        _operands(c.fixups, start, c.pc-start)
    require(c.pc == field-15, 'status branch does not reach the size log')


def _sites(c):
    rows = []
    for file, expected in SITES.items():
        path = _filename(c.pe, file)
        ptr = (c.pe.base+path).to_bytes(4, 'little')
        fields = [f for f in c.fixups if c.pe.read_range(f, 4) == ptr]
        lines = sorted([*expected, *LOG[file]])
        require(len(fields) == len(lines), 'unexpected filename reference count')
        group = []
        for line, field in zip(lines, sorted(fields)):
            if file == 'ClientInfo.cpp' and line in CLIENT_LOG:
                _client_log(c, line, field)
            group.append(_site(c, file, path, field))
        require([r['line'] for r in group] == lines, 'missing or duplicate diagnostic')
        rows.extend(r for r in group if r['kind'] == 3)
    require(len({(*r['call_rvas'], r['insertion_rva']) for r in rows}) == 1,
            'inconsistent diagnostic targets')
    return rows


def collect(config, installer):
    pe, pin = _editor(config, Path(installer))
    return dict(scope='Editor assertion sites only. Linux source spelling and placement remain hypotheses.',
                installer_sha256=pin, program_sha256=sha256(pe.data).hexdigest(),
                sites=_sites(Cursor(pe, highlow(pe))))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--installer', type=Path, required=True)
    args = parser.parse_args()
    try:
        print(dumps(collect(Config(Path(__file__).resolve().parents[1]), args.installer)), end='')
    except (OSError, ValueError, ReconError, KeyError, IndexError) as error:
        parser.error(str(error))
