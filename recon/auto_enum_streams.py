"""C++98 candidates for the game module's paired enum stream operators.

The input comes from several pinned units. The generated definitions are
private trial inputs. The matcher still decides binding, ownership and bytes.
"""
from collections import Counter
import re

from . import auto_console_inventory, build, comparison, source


SOURCES = ('Game/Objects/Game/ModuleWorldObjTemplGame.cpp',
           'Game/Objects/Projectiles/SeekComponents/FixedTargetComp.cpp',
           'Game/Objects/Weapons/TargetComponents/TargetComp.cpp',
           'Game/GameLogic/GameLogicConsole.cpp')
_WORLD = '_ZN4dice3hfe5world'
_ANCHOR = _WORLD+'17addConstantHelperERKSsj'
_CONTROL = 'ControlPointType'
_OUTER = {'KitType', 'MaskObjectType'}
_TYPES = (_CONTROL, 'AmmoType', 'AmmoBar', 'CrossHairType', 'VehicleCategory', 'VehicleType',
          'ToolTipType', 'KitType', 'MaskObjectType', 'CameraShakeTriggers', 'TargetType',
          'RemoteControlledObjectType', 'TargetSystem', 'WeaponTrigger', 'WeaponAction',
          'TriggerType', 'ReplenishingType', 'RadiusTriggerType', 'CameraViewMode')
_HEADERS = {
    'TargetSystem': 'Game/Objects/CompTemplateBases.h',
    'WeaponTrigger': 'Game/Objects/Weapons/FireComponents/FireComp.h',
    'WeaponAction': 'Game/Objects/Weapons/FireComponents/FireComp.h',
    'ReplenishingType': 'Game/Objects/Weapons/AmmoComponents/ReplenishingAmmoComp.h',
    'RadiusTriggerType': 'Game/Objects/Projectiles/ProjectileCompTemplates.h',
}
_LABEL = r'[A-Za-z][A-Za-z0-9_]*'


def _text(headers, path):
    text = headers.get(path, b'').decode('utf-8-sig')
    # Preserve string contents and keep commented definitions out of the search.
    return source.MASK.sub(lambda m: ' ' if m[0].startswith('/') else m[0], text)


def _body(text, name, read):
    stream, op, ref = ('istream', '>>', '&') if read else ('ostream', '<<', '')
    pattern = (r'^std::'+stream+r'& operator'+op+r'\(std::'+stream+r'& stream, '+name+ref+
               r' (\w+)\)\s*(\{.*?^\})')
    (arg, body), = re.findall(pattern, text, re.M | re.S | re.ASCII)
    if (len(body) > 8192 or not body.rstrip().endswith('return stream;\n}')
            or re.search(r'#|__LINE__|__FILE__|BF_ASSERT|\bDebug\b', body)):
        raise ValueError('unsupported enum stream body')
    comparison.style(body)
    return arg, '\n'.join(line.rstrip() for line in body.splitlines() if line.strip())


def _array(body):
    values, = re.findall(r'const char\* const names\[\]\s*=\s*\{([^{}]*)\};', body)
    tokens = re.findall(r'"('+_LABEL+r'|)"', values)
    if not tokens or ','.join('"'+s+'"' for s in tokens) != re.sub(r'\s+', '', values):
        raise ValueError('ambiguous enum names')
    return tokens


def _cases(headers, name, writer, reader):
    """Derive output labels and values. The control point writer is absent in the reference."""
    if name == _CONTROL:
        pairs = re.findall(r'if \(token == "('+_LABEL+r')"\) type = static_cast<ControlPointType>\((\d+)\);', reader)
        return [(token, int(value)) for token, value in pairs]
    if name in ('CameraShakeTriggers', 'CameraViewMode', 'ToolTipType'):
        start = -1 if name == 'CameraShakeTriggers' else 0
        return [(token, n) for n, token in enumerate(_array(writer), start) if token]
    named = {}
    if name in _HEADERS:
        enum, = re.findall(r'enum '+name+r'\s*:\s*int\s*\{([^{}]+)\};', _text(headers, _HEADERS[name]))
        for field in enum.split(','):
            key, value = re.split(r'\s*=\s*', field.strip())
            if key in named or not re.fullmatch(_LABEL, key) or not value.isdecimal():
                raise ValueError('ambiguous enum constant')
            named[key] = int(value)
    cases = re.findall(r'case (\w+):\s*stream << "('+_LABEL+r')";\s*break;', writer)
    if len(cases) != writer.count('case ') or named and {key for key, _ in cases} != named.keys():
        raise ValueError('incomplete enum switch')
    return [(token, named[key] if key in named else int(key)) for key, token in cases]


def _expand_table(name, writer, arg, reader):
    """Use direct literal comparisons for tables that the reference consolidated."""
    values = _array(reader)
    if len(values) != {'ToolTipType': 22, 'CameraShakeTriggers': 5, 'CameraViewMode': 8}[name]:
        raise ValueError('incomplete enum table')
    if name == 'ToolTipType':
        tests = [f'token == "TT{t}" || token == "{t}"' for t in values]
        if _array(writer) != ['TT'+t if t != 'DefGun' else '' for t in values]:
            raise ValueError('inconsistent tooltip names')
        cases = list(enumerate(tests))
    else:
        if values != _array(writer):
            raise ValueError('inconsistent camera names')
        shake = name == 'CameraShakeTriggers'
        cases = [(i, f'equalsIgnoreCase(token, "{token}")') for i, token in enumerate(values, -1 if shake else 0)]
        if shake:
            # The linked reader calls formatString for each numeric fallback.
            cases = [(i, test+f' || token == formatString("%d", {i})') for i, test in cases]
    prefix = reader[:reader.index('static const char* const names[]')]
    lines = [prefix.rstrip()]
    for value, test in cases:
        branch = 'if' if len(lines) == 1 else 'else if'
        lines.append(f'    {branch} ({test}) {arg} = static_cast<{name}>({value});')
    if name == 'ToolTipType':
        lines.insert(1, '    std::string token;\n    stream >> token;')
        lines.append(f'    else {arg} = static_cast<ToolTipType>({len(values)});')
    return '\n'.join(lines)+'\n    return stream;\n}'


def _pair(headers, text, name):
    read_arg, reader = _body(text, name, True)
    writer = '' if name == _CONTROL else _body(text, name, False)[1]
    cases = _cases(headers, name, writer, reader)
    if not cases or len(set(dict(cases).values())) != len(cases):
        raise ValueError('missing or duplicate stream values')
    values = list(cases)
    lines = ['{', '    switch (value)', '    {']
    for label, _ in cases:
        lines.append(f'    case {label}: stream << "{label}"; break;')
    if name == 'VehicleType':
        if ('default: stream << "VTNoVehicleType"' not in writer
                or 'type = static_cast<VehicleType>(26)' not in reader
                or not re.search(r'token == "VTDefGun".*?\n\s*type = static_cast<VehicleType>\(15\);', reader)):
            raise ValueError('unsupported vehicle fallback')
        values.extend([('VTDefGun', 15), ('VTNoVehicleType', 26)])
        lines.append('    default: stream << "VTNoVehicleType"; break;')
    elif name == 'KitType':
        # The game logic overload names the out-of-range value of the world reader.
        if ('case 13: out << "KTNoKit";' not in _text(headers, SOURCES[3])
                or 'static_cast<KitType>(13)' not in reader):
            raise ValueError('unsupported kit fallback')
        values.append(('KTNoKit', 13))
    lines.extend(['    }', '    return stream;', '}'])
    if name in ('CameraShakeTriggers', 'CameraViewMode', 'ToolTipType'):
        reader = _expand_table(name, writer, read_arg, reader)
    if 'std::to_string' in reader:
        raise ValueError('unsupported enum conversion')
    declaration = 'enum '+name+'\n{\n'+',\n'.join(f'    {t} = {n}' for t, n in values)+'\n};'
    return declaration, '\n'.join(lines), read_arg, reader


def _symbol(name, read, anonymous):
    outer = name in _OUTER
    prefix = _WORLD + (str(len(anonymous))+anonymous if name == _CONTROL else '')
    suffix = ('rsERSiR' if read else 'lsERSo')+('NS0_' if outer else 'NS1_')+str(len(name))+name+'E'
    scope = 'dice::hfe::world::'+('(anonymous namespace)::' if name == _CONTROL else '')
    arg = ('dice::hfe::' if outer else 'dice::hfe::world::')+name
    signature = ('operator>>(std::istream&, '+arg+'&)' if read else 'operator<<(std::ostream&, '+arg+')')
    return prefix+suffix, scope+signature


def _linked(image, starts, symbol, body):
    """Every generated spelling must also occur as an address in this operator."""
    entries = image.functions.get(symbol, [])
    if len(entries) != 1:
        raise ValueError('missing or ambiguous stream operator')
    fn = entries[0]
    if (fn.binding != 1 or fn.visibility or not 0 < fn.size <= 4096 or starts[fn.value] != 1
            or not 0 < fn.section < len(image.sections)):
        raise ValueError('unsupported stream symbol')
    section = image.section(fn.section)
    offset = fn.value-section.address
    if section.flags & 6 != 6 or section.kind != 1 or offset < 0 or offset+fn.size > section.size:
        raise ValueError('invalid stream extent')
    data = image.bytes(fn.section, offset, fn.size)
    literals = set(re.findall(r'"([^"]+)"', body))
    for pos in range(len(data)-3):
        if not literals:
            break
        addr = int.from_bytes(data[pos:pos+4], 'little')
        literals.discard(auto_console_inventory._literal(image, addr))
    if literals:
        raise ValueError('missing linked stream spelling for '+symbol)
    return fn


def generate(image, owner, headers):
    """Insert declarations in dice::hfe and definitions in world after addConstantHelper."""
    anonymous = '_GLOBAL__N_'+_ANCHOR
    if (image.kind != 2 or owner.get('namespace') != 'dice::hfe::world' or owner.get('anchor') != _ANCHOR
            or owner.get('anonymous') != anonymous or owner.get('file') != 'ModuleWorldObjTemplBF.cpp'):
        raise ValueError('unexpected stream owner')
    sources = [_text(headers, path) for path in SOURCES[:3]]
    starts = Counter(s.value for s in image.symtab if s.kind == 2 and s.section and s.size)
    helpers = _text(headers, 'Core/StringUtil.h')
    if ('bool equalsIgnoreCase(const std::string& a, const std::string& b);' not in helpers
            or 'std::string formatString(const char* fmt, ...);' not in helpers):
        raise ValueError('missing stream conversion helpers')
    outer = ['bool equalsIgnoreCase(const std::string&, const std::string&);',
             'std::string formatString(const char*, ...);']
    inner, functions, symbols = [], [], {}
    for name in _TYPES:
        unit = sources[1] if name == 'TargetType' else sources[2] if name == 'TargetSystem' else sources[0]
        decl, writer, arg, reader = _pair(headers, unit, name)
        (outer if name in _OUTER else inner).append(decl)
        for read in (False, True):
            body = reader if read else writer
            symbol, prototype = _symbol(name, read, anonymous)
            fn = _linked(image, starts, symbol, body)
            symbols[build.record_key(fn)] = prototype
            sig = (f'std::istream& operator>>(std::istream& stream, {name}& {arg})' if read else
                   f'std::ostream& operator<<(std::ostream& stream, {name} value)')
            if name == 'CameraShakeTriggers' and not read:
                # The input function precedes its writer in the linked image.
                inner.append(sig+';')
            text = sig+'\n'+body
            if name == _CONTROL:
                text = 'namespace {\n'+text+'\n}'
            functions.append((fn.value, text))
    declarations = '\n\n'.join(outer)+'\n\nnamespace world {\n'+'\n\n'.join(inner)+'\n}\n'
    definitions = '\n\n'.join(text for _, text in sorted(functions))+'\n'
    comparison.style(declarations+definitions, header=True)
    return declarations, definitions, symbols
