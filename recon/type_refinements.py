"""Small reviewed changes to the pinned ia32 candidates, tested by the full comparison."""
from hashlib import sha256
import re

from match import ELF
from .comparison import style
from .type_evidence import key


IDS = 'Core/Ids.h'
INTERFACES = ('IBase', 'IStream', 'INonlinearStream', 'IMemMapStream', 'IMemStream', 'IAsyncStream')


def identifiers(image, text):
    """Replace only constants with a unique, equally valued external definition."""
    result = {}
    for name in INTERFACES:
        field = 'IID_'+name
        symbol = '_ZN4dice3hfe'+('' if name == 'IBase' else '2io')+str(len(field))+field+'E'
        choices = [s for s in image.symtab if s.name == symbol and s.kind == 1 and s.binding == 1
                   and s.size == 4 and 0 < s.section < len(image.sections)]
        found = list(re.finditer(r'^const unsigned int '+field+r'\s*= (\d+)u?;', text, re.M))
        if len(choices) != 1 or len(found) != 1:
            raise ValueError('missing or ambiguous interface identifier '+field)
        target, = choices
        declaration, = found
        section = image.section(target.section)
        if (section.kind != 1 or not section.flags & 2 or
                int.from_bytes(image.bytes(target.section, target.value-section.address, 4), 'little')
                != int(declaration[1])):
            raise ValueError('inconsistent interface identifier '+field)
        text = text[:declaration.start()]+'extern const unsigned int '+field+';'+text[declaration.end():]
        result[field] = key(target)
    return text, result


def stream_header(text):
    """Try separate counter accesses and direct returns of each supported interface."""
    if sha256(text.encode()).hexdigest() != '4ab2470d9dbe0d542c4bbaec26b11630f5a5ba0946b51dec82517222e3d673fe':
        raise ValueError('changed stream proposal')
    text = text.replace('    int m_refCount;\n    char*', '    volatile int m_refCount;\n    char*')
    start = text.index('    const int remaining = --m_refCount;', text.index('inline int MemStream::release'))
    end = text.index('    if (remaining == 0)', start)
    text = text[:start]+'''    int remaining = m_refCount;
    --remaining;
    m_refCount = remaining;
'''+text[end:]
    start = text.index('{', text.index('inline void* MemStream::queryInterface'))
    end = text.index('\n}', start)
    lines = ['{']
    for name in INTERFACES:
        interface = 'IAsyncStream' if name == 'IAsyncStream' else 'IMemStream'
        lines.extend(['    if (iid == IID_'+name+')',
                      '        return static_cast<'+interface+'*>(const_cast<MemStream*>(this));'])
    lines.append('    return 0;')
    text = text[:start]+'\n'.join(lines)+text[end:]
    style(text, header=True)
    return text


def stream(item, proposed, interface):
    if interface['owner'] != 'dice::hfe::io::MemStream' or IDS not in proposed:
        raise ValueError('expected the stream candidate and identifier declarations')
    image = ELF.read(item.config.original(item.doc['program']))
    if sha256(image.data).hexdigest() != item.evidence['original']:
        raise ValueError('changed stream original')
    proposed[IDS], symbols = identifiers(image, proposed[IDS])
    header = item.plan['header']
    proposed[header] = stream_header(proposed[header])
    counter, = [f for f in interface['fields'] if f['offset'] == 8 and f['name'] == 'm_refCount']
    counter.update(type='volatile int', type_hint='candidate')
    interface.update(identifiers=symbols)


def camera(header, source, evidence):
    """Move only reviewed weak methods. Keep gaps in the class unresolved."""
    from .type_camera import CAMERA
    from .type_header import _inline
    if (evidence['table']['name'] != CAMERA or
            sha256(header.encode()).hexdigest() != 'a896b5726dce79ed0c2762aebf188db326926a452b7e9af26010c382b0d45fbb'
            or sha256(source.encode()).hexdigest() != 'fb3ceabbb82ed047419ba880ac6e69e0f6a932fd4b58344159ef2fdb3e0ac443'):
        raise ValueError('changed Camera input')
    owner = 'dice::hfe::world::Camera'
    methods = ['getRef', 'isActive', 'setIsActive', 'getCameraId', 'setCameraId', 'prevViewMode',
               'setTraceObjectId', 'getTraceObjectId', 'getExternCameraTrans']
    for method in methods:
        choices = [s for s in evidence['signatures'].values() if s.get('owner') == owner
                   and s.get('method') == method]
        if (len(choices) != 1 or not choices[0]['weak'] or choices[0]['aliases']
                or choices[0]['state'] != 'resolved'):
            raise ValueError('unconfirmed weak method '+method)
    bodies, source = _inline(source, 'Camera', methods)
    for body in bodies:
        style(body)
    close = '} // namespace world'
    header = header.replace(close, '\n\n'.join(bodies)+'\n\n'+close)
    return header, source, dict(owner=owner, table=CAMERA, slots=[], fields=[], declarations=[],
                                inline=methods, partial=True)
