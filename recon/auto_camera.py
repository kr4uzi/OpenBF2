"""Restore Camera.cpp's missing strong definitions in an isolated pilot candidate."""
from hashlib import sha256
import re

from . import comparison, type_inventory
from .config import ReconError


UNIT = '33:1738'
REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
INPUT_SHA = '3c562c2b588d9147ece4c158d74948a00d8c7a499704b58bea5141eff28887c1'
OUTPUT_SHA = '1c4e009525fb41a67c666ca75ef3f34726a58de9877c4ab66d5eed393e7a351b'
TEMPLATE = 'Game/Objects/CameraTemplate.cpp'
VECTOR = 'Math/Vec3.cpp'
PINS = {
    TEMPLATE: '30bf3b898728bfd463688d857cd6e57712a88152190eae3d266d632d68f0e456',
    VECTOR: '50f420e289afcf2f483389fb01bbad0e802237dceec61da97473b103287dba37',
}


def _definition(text, signature):
    # Both pinned bodies close at the left margin. Exclude neighbouring definitions.
    found = re.findall('^'+re.escape(signature)+r'\n.*?^}$', text, re.M | re.S)
    if len(found) != 1:
        raise ReconError('unexpected Camera reference definition '+signature)
    return found[0]


def _constructor(text):
    ctor = _definition(text, 'CameraTemplate::CameraTemplate()')
    ctor = re.sub(r'\n+', '\n', re.sub(r' *//[^\n]*', '', ctor))
    # C++98 supports the vector constructors but needs a separate array copy.
    array = re.search(r'    , m_unresolved270\{([^}]+)\}\n', ctor)
    if not array or len(array[1].split(',')) != 20 or not ctor.endswith('{\n}'):
        raise ReconError('unexpected CameraTemplate defaults')
    ctor, count = re.subn(r'(m_\w+)\{([^}]+)\}', r'\1(\2)', ctor.replace(array[0], ''))
    if count != 6:
        raise ReconError('unexpected CameraTemplate vector initializers')
    return (ctor[:-1]+'    const float defaults[20] = {'+array[1]+'};\n'
            '    std::copy(defaults, defaults + 20, m_unresolved270);\n}')


def _script(text, vector):
    script = _definition(text, 'bool CameraTemplate::makeScript(io::IStream* stream)')
    # Vec3 moved out of Math in the C++98 snapshot. Use the reference stream
    # expression directly, since argument-dependent lookup misses its old namespace.
    op = _definition(vector, 'std::ostream& operator<<(std::ostream& out, const Vec3& v)')
    if "out << v.x << '/' << v.y << '/' << v.z;" not in op:
        raise ReconError('unexpected Vec3 output format')
    script, count = re.subn(r'<< (m_(?:nosePos|chaseOffset|insideStaticSun\w+)) << std::endl;',
                            r"<< \1.x << '/' << \1.y << '/' << \1.z << std::endl;", script)
    if count != 6:
        raise ReconError('unexpected CameraTemplate vector output')
    return script


def candidate(config, text: str) -> str:
    """Insert the constructor variants and makeScript before the last marked setter."""
    if sha256(text.encode()).hexdigest() != INPUT_SHA:
        raise ReconError('expected the frozen marked Camera.cpp')
    try:
        revision, data = type_inventory.headers(config, sources=tuple(PINS))
    except ValueError as error:
        raise ReconError('Camera reference unavailable: '+str(error)) from error
    if revision != REVISION or any(sha256(data.get(k, b'')).hexdigest() != h for k, h in PINS.items()):
        raise ReconError('changed Camera reference inputs')
    template = data[TEMPLATE].decode('utf-8-sig')
    definitions = _constructor(template)+'\n\n'+_script(template, data[VECTOR].decode('utf-8-sig'))
    comparison.style(definitions)
    includes = '#include "../../../IO/Stream/IStream.h"\n#include <algorithm>\n#include <sstream>\n'
    anchor = 'void CameraTemplate::setHasTarget(bool value)\n'
    result = text.replace('#include <cmath>', includes+'#include <cmath>')
    result = result.replace(anchor, definitions+'\n\n'+anchor)
    if sha256(result.encode()).hexdigest() != OUTPUT_SHA:
        raise ReconError('unexpected Camera.cpp transformation')
    return result
