"""Two synthetic source objects sharing a weak helper and a mergeable literal."""
from match_fixtures import Writer, u32


PROVIDER = 1
CONSUMER = 3
TAIL_PROVIDER = 3
TAIL_CONSUMER = 5
LITERAL = b'sample\0'
ADDRESS = 0x4000
LINKONCE = '.gnu.linkonce.t.copy'


def fixture(fault='', *, tail=False):
    """Return ELF32 program, provider, consumer bytes. Use TAIL_* records when tail=True."""
    if tail and fault == 'zero separator':
        separator_size = 0
        fault = ''
    else:
        separator_size = 1
    if fault not in ('', 'string', 'extra', 'alias', 'flags', 'alignment', 'renamed',
                     'provider', 'relative', 'interior', 'named', 'code alias', 'code alignment',
                     'extra bytes', 'early', 'caller', 'tail name', 'ambiguous', 'redirect', 'hidden',
                     'provider suffix', 'duplicate section', 'duplicate atom', 'section call'):
        raise ValueError('unknown discard fixture fault')
    program, provider, consumer = Writer(2), Writer(1), Writer(1)
    kept = b'\x31\xc0\xc3'
    reader = b'\xb8'+u32(ADDRESS+int(fault == 'provider suffix'))+b'\xc3'
    target = 0x1000+len(reader)
    caller = b'\xe8'+u32(target-0x1015+int(fault == 'redirect'))+b'\xc3'
    # A single weak-to-local transition bounds the kept copy to provider.cpp.
    code = (reader+kept).ljust(16, b'\x90')+caller
    program.section('.text', code.ljust(32, b'\x90')+b'\xc3'*48 if tail else code, flags=6, address=0x1000)
    literal = b'x'+LITERAL if fault == 'provider suffix' else LITERAL
    program.section('.rodata', literal, address=ADDRESS)
    if tail:
        # The first file has the final address. Both tested files precede
        # the separator in memory and fall between these records on disk.
        program.symbol('end.cpp', kind=4, binding=0, section=0xfff1)
        program.symbol('end', 0x1040, 1, binding=0)
    program.symbol('provider.cpp', kind=4, binding=0, section=0xfff1)
    program.symbol('reader', 0x1000, len(reader), binding=0)
    if fault == 'ambiguous':
        program.symbol('unknown.cpp', kind=4, binding=0, section=0xfff1)
    program.symbol('consumer.cpp', kind=4, binding=0, section=0xfff1)
    program.symbol('consumer', 0x1010, len(caller), binding=0)
    if tail:
        program.symbol('separator.cpp', kind=4, binding=0, section=0xfff1)
        program.symbol('separator', 0x1020, separator_size, binding=0)
        program.symbol('orphan', 0x1030, 1)
    program.symbol('copy', target, len(kept), binding=2)
    if fault == 'alias':
        program.symbol('also_copy', target, len(kept), binding=2)

    provider.symbol('provider.cpp', kind=4, binding=0, section=0xfff1)
    text = provider.section('.text', b'\xb8'+u32(0)+b'\xc3', flags=6)
    provider.symbol('reader', 0, len(reader), binding=0, section=text)
    data = provider.section('.rodata.str1.1', literal, flags=0x32, entry=1)
    anchor = provider.symbol('', kind=3, binding=0, section=data)
    section = provider.section(LINKONCE, b'\x31\xd2\xc3' if fault == 'provider' else kept, flags=6)
    provider.symbol('copy', 0, len(kept), binding=2, section=section)
    provider.relocation(text, [(1, anchor, 1)])

    consumer.symbol('consumer.cpp', kind=4, binding=0, section=0xfff1)
    text = consumer.section('.text', b'\xe8'+u32(-4)+bytes([0x90 if fault == 'caller' else 0xc3]),
                            flags=6, align=16)
    consumer.symbol('consumer', 0, len(caller), binding=0, section=text)
    strings = b'simple\0' if fault == 'string' else LITERAL
    data = consumer.section('.rodata.str1.1', strings*2 if fault == 'duplicate atom' else strings,
                            flags=2 if fault == 'flags' else 0x32, entry=1,
                            align=2 if fault == 'alignment' else 1)
    anchor = consumer.symbol('', kind=3, binding=0, section=data)
    # The pointer starts at +4, beyond the three-byte body retained by the linker.
    prefix = b'\xb8' if fault == 'early' else b'\x55\x89\xe5\xb8'
    discarded = prefix+u32(int(fault == 'interior'))+b'\x5d\xc3'
    section = consumer.section(LINKONCE+'.other' if fault == 'renamed' else LINKONCE,
                               discarded+(b'\x90' if fault == 'extra bytes' else b''), flags=6,
                               align=2 if fault == 'code alignment' else 1)
    helper = consumer.symbol('copy', 0, len(discarded), binding=2, section=section,
                             visibility=2 if fault == 'hidden' else 0)
    if fault == 'section call':
        helper = consumer.symbol('', kind=3, binding=0, section=section)
    consumer.relocation(text, [(1, helper, 2)])
    consumer.relocation(section, [(len(prefix), anchor, 2 if fault == 'relative' else 1)])
    if fault == 'duplicate section':
        consumer.section(LINKONCE, flags=6)
    if fault == 'tail name':
        consumer.symbol('orphan', kind=0, binding=0, section=text)
    if fault == 'code alias':
        consumer.symbol('alias', kind=0, binding=0, section=section)
    if fault == 'extra':
        extra = consumer.section('.rodata', u32(0))
        consumer.relocation(extra, [(0, anchor, 1)])
    if fault == 'named':
        consumer.symbol('named', 0, len(LITERAL), kind=1, section=data)
    return program.build(), provider.build(), consumer.build()
