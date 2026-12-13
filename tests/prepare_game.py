"""Prepare complete, dedicated ia32 reference units for a bounded C++98 study."""
from hashlib import sha256
import json
import posixpath
import re

import prepare_probes as reference
import camera_probe_edits
import mesh_probe_edits
from recon.util import dumps, digest
from recon.source import masked

ROOT = reference.ROOT
BASE = 'cache/calibration-inputs/game98-tuning'
# All source ranges below refer to these exact 77 files, before specialization.
SOURCE_DIGEST = '38c66875faba142621c2b617e5462b4fc49134c6c14f32915738ed58721fb113'


def lines(text, *ranges):
    original = text.splitlines(True)
    return ''.join(''.join(original[a-1:b]) for a, b in ranges)


def native_math(text):
    # Use ordinary expressions for extended arithmetic, declared library calls
    # and the portable square-root and perspective implementations. This is a
    # build hypothesis, not a claim about exceptional floating-point behaviour.
    return (lines(text, (2, 11), (68, 68), (107, 110), (123, 124), (133, 133),
                  (135, 135), (137, 139), (142, 142))
            + 'typedef Real BF2_X87_LIBRARY_RESULT;\n'
              'inline Real libSinf(float a) { return ::sinf(a); }\n'
            + lines(text, (221, 224), (228, 231), (240, 241), (248, 248), (250, 250),
                    (292, 295), (347, 348), (372, 381), (386, 387), (429, 432),
                    (434, 434), (475, 477), (482, 485), (494, 497), (503, 504),
                    (510, 516), (518, 546)))


def response(raw):
    # Keep the vector operations used by the sphere and capsule queries.
    return ('#ifndef PROBE_RESPONSE_H\n#define PROBE_RESPONSE_H\n'
            '#include "../Math/Mat4.h"\n#include "../Platform/X87Compat.h"\n'
            'namespace dice { namespace hfe { namespace world { namespace response_arithmetic {\n'
            'using namespace bf2x87;\n'
            + lines(raw['Physics/DragArithmetic.h'], (9, 9), (12, 15))
            + lines(raw['Physics/MomentArithmetic.h'], (8, 8), (11, 13))
            + lines(raw['Physics/ResponseArithmetic.h'], (10, 15), (23, 23))
            + 'inline Vector triple(Real x, Real y, Real z) { Vector v={x,y,z}; return v; }\n'
            + 'inline Vec3 point(float x,float y,float z) { Vec3 p={x,y,z}; return p; }\n'
            + 'inline Vec3 rotated(const float* o2w, const Vec3& value) {\n'
            + lines(raw['Physics/CollisionMeshTemplate.cpp'], (1390, 1393))
            + '}\ninline Vector rotateSphere(const float* m, const Vector& v) {\n'
            + lines(raw['Physics/CollisionMeshTemplate.cpp'], (1476, 1478))
            + '}\n} } } }\n#endif\n')


def dedicated(text):
    """Select the dedicated sources and portable fallbacks. Retain include guards."""
    enabled = {'DEDICATED', 'DEDICATED && !defined(_MSC_VER)',
               'DEDICATED && defined(BF2X87_NATIVE_EXTENDED)'}
    out = []
    stack = []
    active = True
    for line in text.splitlines(True):
        match = re.match(r'^\s*#(if|ifdef|ifndef|else|elif|endif)\b(.*)', line)
        if match:
            op, expr = match[1], match[2].strip()
            if op == 'ifndef':
                stack.append((active, None))
            elif op in ('if', 'ifdef'):
                stack.append((active, expr in enabled))
                active = active and expr in enabled
                continue
            elif op == 'endif':
                active, taken = stack.pop()
                if taken is not None:
                    continue
            else:
                outer, taken = stack[-1]
                if taken is not None:
                    current = not taken and (op == 'else' or expr in enabled)
                    stack[-1] = outer, taken or current
                    active = outer and current
                    continue
        if active:
            out.append(line)
    if stack:
        raise ValueError('unbalanced source conditions')
    return ''.join(out)


def adapt(raw, name):
    text = raw[name]
    if name == 'Platform/X87Compat.h':
        text = native_math(text)
    elif name == 'Physics/ResponseArithmetic.h':
        text = response(raw)
    else:
        text = dedicated(text)
    if '#pragma once' in text:
        guard = 'PROBE_'+re.sub(r'\W', '_', name).upper()
        text = text.replace('#pragma once', '#ifndef '+guard+'\n#define '+guard)+'\n#endif\n'
    text = text.replace('<cfenv>', '<fenv.h>').replace('<cstdint>', '<stdint.h>')
    text = re.sub(r'std::((?:u?int(?:8|16|32|64|ptr)_t|feraiseexcept|copysign)\b)', r'::\1', text)
    text = text.lstrip('\ufeff').replace('<::', '< ::').replace('__fastcall ', '').replace('__thiscall', '')
    text = text.replace('reinterpret_cast<Function>((*static_cast<void***>(geometry))[offset / 4])',
                        '(*static_cast<Function**>(geometry))[offset / 4]')
    text = text.replace('reinterpret_cast<Fn>((*reinterpret_cast<void***>(object))[ordinal])',
                        '(*static_cast<Fn**>(object))[ordinal]')
    # Fixed underlying type and forward enum syntax postdate C++98. Give
    # each opaque type one guarded definition in its original namespace.
    def opaque(m):
        key = m[1]
        return ('\n#ifndef PROBE_ENUM_'+key+'\n#define PROBE_ENUM_'+key+'\n'
                'enum '+key+' { '+key+'_UNRECOVERED = 0 };\n#endif\n')
    text = re.sub(r'enum (\w+) : int\s*(?:\{ \w+_UNRECOVERED = 0 \})?;', opaque, text)
    text = re.sub(r'(enum \w+) : int', r'\1', text)
    text = text.replace('std::trunc(', '::truncl(').replace('std::rint(', '::rintl(')
    text = text.replace('std::isnan(value)', 'value != value')
    text = text.replace('(std::isfinite)(value)', 'value <= LDBL_MAX && value >= -LDBL_MAX')
    text = text.replace('nullptr', '0')
    text = re.sub(r'using (\w+) = ([\w: ]+);', r'typedef \2 \1;', text)
    text = re.sub(r'static_assert\(([^,]+),\s*"[^"]+"\);',
                  lambda m: 'typedef char check_'+re.sub(r'\W', '_', m[1])+'[('+m[1]+') ? 1 : -1];', text)
    if name == 'Math/LocalBoundingBox.h':
        text = re.sub(r'const auto root=.*?\n        };', '', text, flags=re.S)
        text = text.replace('root(maximum)', 'rootFloat(maximum)')
    if name == 'Physics/TerrainContactArithmetic.h':
        text = re.sub(r'normal=\{([^}]+)\};', r'{ Vec3 components = {\1}; normal = components; }', text)
    if name.endswith('/Camera.cpp'):
        text = re.sub(r'    , m_(chaseRotation|traceAhead|traceOrigin)\{.*\}\n', '', text)
        text = text.replace('    , m_explosionShakeRoll(0.0f)\n{', '''    , m_explosionShakeRoll(0.0f)
{
    const Quat identity = {0,0,0,1};
    const Vec3 zero = {0,0,0};
    m_chaseRotation = identity;
    m_traceAhead = m_traceOrigin = zero;''')
    if name == 'Physics/CollisionMeshTemplate.cpp':
        text = re.sub(r'((?:data->)?\w+)\.data\(\)', r'(\1.empty() ? 0 : &\1[0])', text)
        text = re.sub(r'const auto rotate=.*?\n        };', '', text, flags=re.S)
        text = re.sub(r'const auto rotateSphere=.*?\n    };', '', text, flags=re.S)
        text = text.replace('=rotate(', '=response_arithmetic::rotated(o2w,')
        text = text.replace('Vec3{}', 'Vec3()').replace('{wide(cx),wide(cy),cz}', 'triple(wide(cx),wide(cy),cz)')
        text = re.sub(r'(outNormal|outPosition|worldNormal|colors\[0\]\.color)\s*=\s*\{([^{};]*)\};',
                      r'\1 = response_arithmetic::point(\2);', text)
    # C++98 aggregate return values need an explicitly typed local.
    def aggregate(m):
        types = re.findall(r'inline (\w+) \w+\(', text[:m.start()])
        typ = types[-1]
        return typ+' value98 = {'+m[1]+'}; return value98;'
    text = re.sub(r'return (?:Vec3)?\{([^{};]+)\};', aggregate, text)
    if re.search(r'\b(?:_*asm_*|__attribute__?|__declspec|_Pragma|__pragma|__builtin_\w+|'
                 r'__GNUC__|__clang__|_MSC_VER|auto|constexpr|nullptr|static_assert)\b|#pragma', masked(text)):
        raise ValueError('unexpected extension in '+name)
    return text


def prepare():
    pins = reference.snapshot()
    if digest(pins) != SOURCE_DIGEST:
        raise ValueError('reference inputs changed')
    raw = {name.removeprefix(reference.DEST+'/'): (ROOT/name).read_text() for name in pins}
    todo = [name for name, _ in reference.UNITS.values()]
    result = {}
    while todo:
        name = todo.pop()
        if name in result:
            continue
        result[name] = adapt(raw, name)
        for quoted in re.findall(r'^\s*#\s*include\s*"([^"\n]+)"', result[name], re.M):
            local = posixpath.normpath(posixpath.join(posixpath.dirname(name), quoted))
            todo.append(local if local in raw else quoted)
    return result


def publish(relative, data):
    path = ROOT/relative
    if path.resolve() != path or path.is_symlink() or ROOT not in path.parents or '..' in path.parts:
        raise ValueError('unsafe output '+relative)
    if path.exists():
        if path.read_bytes() != data:
            raise ValueError('different cached input '+relative)
    else:
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open('xb') as stream:
            stream.write(data)


def main():
    sources = prepare()
    camera_probe_edits.apply(sources)
    mesh_probe_edits.apply(sources)
    doc = json.loads((ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())['profile']
    doc['pins'] = {BASE+'/'+name: sha256(text.encode()).hexdigest() for name, text in sources.items()}
    if digest(doc['pins']) != '9cecc7b4c1fdc2cca23a894ef34ff2aef30ec70265ddd1869539e952999c6ceb':
        raise ValueError('adapted sources changed')
    for name, text in sources.items():
        publish(BASE+'/'+name, text.encode())
    for unit, (name, probes) in reference.UNITS.items():
        doc['units'][unit] = BASE+'/'+name
        for index, kind, observation in probes:
            doc['probes'].append(dict(unit=unit, symbol='33:'+str(index), kind=kind,
                                      evidence=observation+'. Dedicated C++98 adaptation of '+reference.REVISION+' '+name))
    doc.update(includes=[BASE], macros=['DEDICATED=1'])
    doc['options'] = ['-fno-pic', '-fno-omit-frame-pointer']
    doc['axes'] = {
        'cpu': [['-march=i686'], []],
        'optimization': [['-O2'], ['-O3']],
        'exceptions': [['-fno-exceptions'], []],
        'aliasing': [['-fno-strict-aliasing'], []],
    }
    publish('cache/game98.json', dumps(doc).encode())
    print(len(sources), 'files,', len(doc['probes']), 'probes')


if __name__ == '__main__':
    main()
