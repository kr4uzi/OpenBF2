"""Shared BitStream declarations and paired metadata reader/writer proposals.

These are compiler inputs only. The source and original identity checks scope
each replacement. The independent unit and production comparisons grant credit.
"""
from dataclasses import dataclass
from hashlib import sha256
import re

from . import auto_headers
from .config import ReconError


STREAM = 'src/IO/BitStream.h'
DEBUG = 'src/Core/Debug.h'
STRINGS = 'src/Core/StringUtil.h'
_DEBUG_SHA = '38e3e0535cf44c1470d3070c896775701c90045e7d6d7fcb8fa7751f3d212511'
_STREAM_SHA = '77eb4c7b359239c0c6a58082763726b2164692d547aeff295ad56fd99aebc055'
PROGRAM_SHA = '375142257fd35ccef948701755ec133015251664eb8bdf8b5c1ef0b95379d675'


@dataclass(frozen=True)
class Pair:
    owner: int
    reader: tuple
    writer: tuple
    # Fingerprint just the local helpers and two marked bodies. Changes
    # elsewhere in the file are independent of the serialization proposal.
    inputs: str


MAP = 'src/Game/MapInfo.cpp'
DEMO = 'src/Game/DemoAvailableInfo.cpp'
CLIENT = 'src/Game/GameServer/ClientInfo.cpp'
PAIRS = {
    MAP: Pair(119, (39785, 1823), (26823, 1472),
              'c22b517e413c41c9c7cae4d526c5f9dd36721ba409e682078fb0283414ea4d99'),
    DEMO: Pair(91, (42716, 459), (20773, 639),
               '5e6489e91a244fdefc0180ca307bd6bf0cac8b6bb3cda7d3293006d7a77ea352'),
    CLIENT: Pair(85, (30676, 1615), (25724, 1184),
                 '0aa726f09128cb1b51baef5586a4452152696809f615c1cc28902efe9d2a4fc7'),
}


def _stream_header(data):
    """Keep the compared record layout. Omit unrelated vector math declarations."""
    if sha256(data).hexdigest() != _STREAM_SHA:
        raise ReconError('different isolated BitStream layout')
    text = auto_headers._clean(data)
    start = text.index('unsigned char* m_buffer;')
    end = text.index('unsigned int getBitPosition()', start)
    fields = '\n'.join('    '+' '.join(line.split()) for line in text[start:end].splitlines()
                       if line.strip() and line.strip() != 'public:')
    return ('''#ifndef IO_NETWORK_BITSTREAM_H
#define IO_NETWORK_BITSTREAM_H

#include <string>
#include <vector>

namespace dice {
namespace hfe {
namespace io {

enum BitStreamError { BSNoError = 0 };

class BitStream
{
public:
    BitStream(unsigned char* buf, unsigned int sizeBytes);
    ~BitStream();

    void setReadMode() { m_readWriteSwitch = 1; }
    void setBitSize(unsigned int nbits);
    unsigned int getWriteBitPosition() const { return m_bitPos; }
    unsigned int getBitPosition() const { return m_readWriteSwitch == 1 ? m_readBitPos : m_bitPos; }
    int getErrorStatus() const { return m_errorCode; }

    bool readBits(void* dst, unsigned int nbits);
    bool writeBits(const void* src, unsigned int nbits);

    unsigned int readUnsigned(unsigned int bits)
    {
        unsigned int value = 0;
        readBits(&value, bits);
        return value;
    }

    bool readBool()
    {
        return readUnsigned(1) == 1;
    }

    void readSigned(int& value)
    {
        value = readUnsigned(1) == 1 ? -static_cast<int>(readUnsigned(31))
                                     : static_cast<int>(readUnsigned(31));
    }

    void readShort(unsigned short& value)
    {
        value = static_cast<unsigned short>(readUnsigned(16));
    }

    void readString(std::string& out)
    {
        unsigned short n;
        readShort(n);
        if (!n)
            out.resize(0);
        else
        {
            std::vector<char> buffer(n);
            readBits(&buffer[0], 8u * n);
            out = std::string(&buffer[0], n);
        }
    }

    void writeUnsigned(unsigned int value, unsigned int bits)
    {
        writeBits(&value, bits);
    }

    void writeBool(bool value)
    {
        if (value)
            writeUnsigned(1, 1);
        else
            writeUnsigned(0, 1);
    }

    void writeSigned(int value)
    {
        if (value < 0)
        {
            writeUnsigned(1, 1);
            writeUnsigned(-static_cast<unsigned int>(value), 31);
        }
        else
        {
            writeUnsigned(0, 1);
            writeUnsigned(value, 31);
        }
    }

    void writeString(const std::string& value)
    {
        writeUnsigned(static_cast<unsigned short>(value.length()), 16);
        writeBits(value.c_str(), 8 * static_cast<unsigned short>(value.length()));
    }

private:
'''+fields+'''
};

}
}
}

#endif
''').encode()


def inputs(path, files, live):
    """Share one checked layout. The paired proposal also needs the release assertions."""
    unused = {'src/Math/Quat.h', 'src/Math/Vec3.h', 'src/Platform/X87Compat.h'}
    header = path[:-4]+'.h'
    closure = unused | {path, header, STREAM}
    if path not in PAIRS:
        # A later consumer can have the same isolated stream and no other project
        # dependencies. Try the installed subset without changing any of its bodies.
        if (STREAM in live and files.keys() == closure
                and sha256(files[STREAM]).hexdigest() == _STREAM_SHA
                and live[STREAM] == _stream_header(files[STREAM])):
            return {path: files[path], header: files[header], STREAM: live[STREAM]}, set()
        return files, set()
    if sha256(live.get(DEBUG, b'')).hexdigest() != _DEBUG_SHA:
        raise ReconError('expected the checked release assertion header')
    if path != CLIENT:
        closure.add(STRINGS)
    if files.keys() != closure:
        raise ReconError('changed metadata include closure')
    prefix = '../' * (path.count('/')-1)
    marker = f'#include "{prefix}IO/BitStream.h"'.encode()
    if files[path].count(marker) != 1 or b'Core/Debug.h' in files[path]:
        raise ReconError('different metadata includes')
    result = {k: v for k, v in files.items() if k not in unused}
    result[path] = files[path].replace(marker, f'#include "{prefix}Core/Debug.h"\n'.encode()+marker)
    cleaned = auto_headers._clean(files[header])
    result[header] = re.sub(r'(?m)^      (?=\S.* m_\w+)', '    ', cleaned).encode()
    result[STREAM] = _stream_header(files[STREAM])
    return result, {DEBUG}


# Map and client records use 16-bit lengths and bulk bytes. Announcements encode a
# length and individual characters in eight bits, including the original cap.
_MAP_FIELDS = (('m_gameMode', 32), ('m_levelPath', 256), ('m_mapName', 64),
               ('m_maxNumberOfPlayers', 'signed'), ('m_commanderEnabled', 'bool'),
               ('m_challengeOrdinal', 'signed'), ('m_field18', 'bool'), ('m_field19', 'bool'))
_CLIENT_FIELDS = (('m_playerName', 64), ('m_playerNameHash', 'unsigned'), ('m_profileId', 'signed'),
                  ('m_clanTag', 32), ('m_gameSpyAuthString', 92), ('m_usesVoip', 'bool'))
_FORMATS = {MAP: (369, 'm_netBufferDirty', _MAP_FIELDS),
            CLIENT: (198, 'm_shouldUpdateNetBuffer', _CLIENT_FIELDS),
            DEMO: (367, 'm_dirty', ())}
_ANNOUNCEMENTS = (('m_url', 'urlLen'), ('m_mapName', 'mapNameLen'))
_STATUS = '    BF_ASSERT(bs.getErrorStatus() == io::BSNoError);'
_SHORTER = '''namespace {
inline unsigned int shorter(unsigned int a, unsigned int b)
{
    return a < b ? a : b;
}
}'''


def _bodies(path):
    reader = ['{', '    io::BitStream bs(static_cast<unsigned char*>(const_cast<void*>(data)), size);',
              '    bs.setReadMode();', '    bs.setBitSize(8 * size);', '']
    reserve, dirty, fields = _FORMATS[path]
    writer = ['{', f'    m_netBuffer.resize({reserve}, 0);',
              '    io::BitStream bs(&m_netBuffer[0], static_cast<unsigned int>(m_netBuffer.size()));', '']
    if fields:
        for field, kind in fields:
            if kind == 'signed':
                reader.append(f'    bs.readSigned({field});')
                writer.append(f'    bs.writeSigned({field});')
            elif kind == 'bool':
                reader.append(f'    {field} = bs.readBool();')
                writer.append(f'    bs.writeBool({field});')
            elif kind == 'unsigned':
                reader.append(f'    {field} = bs.readUnsigned(32);')
                writer.append(f'    bs.writeUnsigned({field}, 32);')
            else:
                reader.append(f'    bs.readString({field});')
                writer.append(f'    bs.writeString(std::string({field}, 0, {kind}));')
    else:
        reader.append('    char buffer[257];')
        for field, length in _ANNOUNCEMENTS:
            reader.extend([f'    const unsigned int {length} = bs.readUnsigned(8);',
                           f'    BF_ASSERT({length} < 256);', '    std::memset(buffer, 0, sizeof(buffer));',
                           f'    for (unsigned int i = 0; i < {length}; ++i)',
                           '        buffer[i] = static_cast<char>(bs.readUnsigned(8));', f'    {field} = buffer;', ''])
            writer.extend([f'    const unsigned int {length} = shorter({field}.size(), 256);',
                           f'    bs.writeUnsigned({length}, 8);', f'    for (unsigned int i = 0; i < {length}; ++i)',
                           f'        bs.writeUnsigned({field}[i], 8);', ''])
    reader.extend([_STATUS, '}'])
    writer.extend([_STATUS, '    int bytes = (bs.getBitPosition() + 7) / 8;',
                   '    m_netBuffer.resize(bytes, 0);', f'    {dirty} = false;', '}'])
    return '\n'.join(reader), '\n'.join(writer)


def repair(path, text, report):
    """Replace an identified pair together. No partial or already exact body is overwritten."""
    pair = PAIRS.get(path)
    prefix = '../' * (path.count('/')-1)
    if (not pair or report.get('program_sha256') != PROGRAM_SHA
            or report['unit'] != dict(table=33, index=pair.owner, name=path.split('/')[-1])
            or text.count(f'#include "{prefix}Core/Debug.h"') != 1 or text.count('namespace {') != 1):
        return
    blocks = []
    for index, size in (pair.reader, pair.writer):
        rows = [r for r in report['checks'] if r['check'] == 'functions' and
                r.get('function', {}).get('original', {}).get('index') == index]
        if len(rows) != 1 or rows[0]['state'] != 'different':
            return
        fn = rows[0]['function']
        if fn['original'].get('table') != 33 or fn.get('original_size') != size:
            return
        left, right = (f'/* {t}:slot_33_{index} */' for t in ('recon', 'end'))
        if text.count(left) != 1 or text.count(right) != 1 or text.index(left) >= text.index(right):
            return
        lo, hi = text.index(left)+len(left), text.index(right)
        blocks.append((lo, hi, text[lo:hi].strip()))
    helper = re.search(r'(?ms)^namespace \{\n.*?^\}\n\}', text)
    if not helper:
        return
    # The combined demo trial may already have inlined its two local helpers.
    local = helper[0].replace('\ninline void ', '\nvoid ') if path == DEMO else helper[0]
    source = local + blocks[1][2] + blocks[0][2]
    if sha256(source.encode()).hexdigest() != pair.inputs:
        return
    edits = [(lo, hi, ' '+body+' ') for (lo, hi, _), body in zip(blocks, _bodies(path))]
    edits.append((*helper.span(), _SHORTER if path == DEMO else ''))
    for lo, hi, replacement in sorted(edits, reverse=True):
        text = text[:lo]+replacement+text[hi:]
    return text
