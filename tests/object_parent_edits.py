"""C++98 spelling for the complete dedicated Object.cpp and its new includes."""
import re

import prepare_game as game


UNIT = 'Scene/Object/Object.cpp'


def adapt(raw, name):
    """Keep the dedicated arithmetic branches, including their helper definitions."""
    text = raw[name]
    if name == UNIT:
        # Keep the direct dependency on the portable path. The common
        # selector already keeps every dedicated arithmetic and translation path.
        text = text.replace('#if !defined(_MSC_VER) || defined(BF2_NATIVE_X87)\n'
                            '#include "../../Platform/X87Compat.h"\n#endif',
                            '#include "../../Platform/X87Compat.h"')
        text = text.replace('const auto rayHeight =', 'const ground_contact_arithmetic::RayHeight rayHeight =')
        text = text.replace('#  define BF2_OBJECT_VCALL\n', '')
    elif name == 'Game/IGameLogic.h':
        # C++98 requires the actual EventCategory definition before by-value uses.
        text = text.replace('#include <list>', '#include "IEventListener.h"\n#include <list>')
        text = re.sub(r'(?m)^enum +EventCategory : int;.*\n', '', text)
        text = re.sub(r'enum +(\w+) +: int (?=\{)', r'enum \1 ', text)
    elif name == 'Game/Objects/ActiveObjectArithmetic.h':
        text = text.replace('#include <initializer_list>\n', '')
        text = text.replace('const auto ceiling=', 'const BF2_X87_LIBRARY_RESULT ceiling=')
        text = text.replace('for (int i : {0,3,4,2,1,5}) value=mul(value,wide(factors[i]));',
                            'const int order[] = {0,3,4,2,1,5};\n'
                            '    for (int i=0; i<6; ++i) value=mul(value,wide(factors[order[i]]));')
        text = re.sub(r'\b(sweep|center|delta|v|result)=\{([^{};]+)\};',
                      r'\1=Vec3(\2);', text)
    elif name in ('Physics/DragArithmetic.h', 'Physics/MomentArithmetic.h'):
        text = re.sub(r'(const Vector \w+)\{', r'\1 = {', text)
    elif name == 'Platform/ObjectTickLibrary.h':
        text = text.replace('unsigned long long ', '::uint64_t ')
    result = game.adapt({name: text}, name)
    if name in ('Game/Objects/ActiveObjectArithmetic.h', 'Physics/DragArithmetic.h',
                'Physics/MomentArithmetic.h'):
        # The ordered snapshot's Vec3 has a constructor, so brace initialization
        # is only appropriate for the plain Vector and RayHeight aggregates.
        result = re.sub(r'Vec3 (value98|step)\s*=\s*\{([^{};]+)\};', r'Vec3 \1(\2);', result)
    if name == UNIT:
        script = game.lines(raw[name], (1796, 1838))
        if not script.startswith('bool Object::makeScript(') or result.count(script) != 1:
            raise ValueError('Object::makeScript changed')
    return result
