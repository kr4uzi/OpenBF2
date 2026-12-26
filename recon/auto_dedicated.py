"""Project literal server branches of pinned sources for private Linux drafts."""
from hashlib import sha256
import re

from . import auto_headers, comparison, header_platform, source, type_inventory
from .config import ReconError


def _enabled(profile):
    if profile.get('program') != 'bf2-linux-ia32':
        return False
    options = profile['spec']['options']
    # Do not infer a value from the host or interpret an option stream that
    # may redefine the switch, inject a header or pass more preprocessor flags.
    indirect = ('-UDEDICATED', '-include', '-imacros', '-Wp,', '-Xpreprocessor', '@')
    return ([opt for opt in options if opt.startswith('-DDEDICATED')] == ['-DDEDICATED=1']
            and not any(opt in ('-D', '-U') or opt.startswith(indirect) for opt in options))


_SERVER = {'#if DEDICATED': True, '#if !DEDICATED': False}
_LINUX_SERVER = _SERVER | {
    '#if defined(_WIN32)': False,
    '#if DEDICATED && !defined(_MSC_VER)': True,
    '#if !DEDICATED || defined(_MSC_VER)': False,
    '#if !(DEDICATED && !defined(_MSC_VER))': False,
}


def _conditions(spec):
    # Only the known Linux toolchain and ordinary server flags justify this
    # additional projection. No injected preprocessor, target or spec options.
    flags = {'-fno-pic', '-fno-omit-frame-pointer', '-fno-strict-aliasing', '-march=i686',
             '-fno-exceptions', '-O2', '-DDEDICATED=1'}
    if (spec.get('kit') == 'gcc336-i386' and spec.get('compiler') == 'g++-3.3'
            and set(spec['options']) <= flags):
        return _LINUX_SERVER
    return _SERVER


_HEADER_GROUP = re.compile(r'^(#if [^\n]+)\n([^#]*?)(?:^(#else|#elif defined\(__i386__\))\n([^#]*?))?^#endif\n', re.M)
_NAME = r'[A-Za-z_][A-Za-z_0-9]*'
_TYPE = rf'{_NAME}(?:::{_NAME})*'
_VALUE = rf'(?:const +)?{_TYPE}(?: *[&*])?'
_ARG = rf'{_VALUE}(?: +{_NAME})?'
_DECL = re.compile(rf'(?:static +)?{_VALUE} +{_NAME}\((?:{_ARG}(?:, *{_ARG})*)?\)(?: const)?;')
_ALIAS = re.compile(rf'using +({_NAME}) *= *({_TYPE});')
_WIN32_WIDTH = {'#if defined(_M_IX86)', '#if defined(_MSC_VER) && defined(_M_IX86)'}
_SETTER = re.compile(rf'void +({_NAME})\(({_TYPE}) +({_NAME})\);')
_TICK_SHA = '1c9bed941571ffd92969f8752bddd88d0b1d8a42b1505e6019c568e153fa27c8'
_SOLDIER_SHA = 'ec6c062c37a792031a5f79692539ae6a618ad9bc013f67eb78add0be2d2223c5'
_SAMPLE_SHA = '50c54628294fb33e9356f9c0ac9262ae5a6f25cafa8637d135ab5546033bc255'


def _inline_setter(declaration, definition):
    """A by-value client prototype can correspond to a server reference setter."""
    match = _SETTER.fullmatch(declaration.strip())
    if not match:
        return False
    method, value, arg = map(re.escape, match.groups())
    return re.fullmatch(rf'void +{method}\(const +{value} *& *{arg}\)\s*'
                        rf'\{{\s*m_{_NAME} *= *{arg};\s*\}}', definition.strip())


def _branch(match):
    test, first, alternate, second = match.groups()
    if test == '#if defined(_M_IX86) || defined(__i386__)' and alternate is None:
        return first if header_platform._assertions(first) else match[0]
    if test in _WIN32_WIDTH and alternate in (None, '#elif defined(__i386__)'):
        if header_platform._assertions(first) and (not alternate or header_platform._assertions(second)):
            return second or ''
        return match[0]
    if test not in _LINUX_SERVER or alternate not in (None, '#else'):
        return match[0]
    chosen = first if _LINUX_SERVER[test] else second or ''
    # Both arms are reviewed before either can be discarded. The only
    # supported body here is a single assignment to an existing member.
    for block in (first, second):
        if block is not None:
            comparison.style(block)
    if test == '#if !DEDICATED' and second and _inline_setter(first, second):
        return second
    if second and (left := _ALIAS.fullmatch(first.strip())) and (right := _ALIAS.fullmatch(second.strip())):
        if left[1] == right[1] and not any(auto_headers._UNSUPPORTED.search(m[2]) for m in (left, right)):
            alias = left if _LINUX_SERVER[test] else right
            return f'typedef {alias[2]} {alias[1]};\n'
        return match[0]
    for block in (first, second):
        if block is None:
            continue
        if (not block.strip() or auto_headers._UNSUPPORTED.search(block)
                or re.search(r'\b(?:return|virtual|delete|throw|new|using|typedef)\b', block)
                or not all(_DECL.fullmatch(line.strip()) for line in block.splitlines() if line.strip())):
            return match[0]
    return chosen


def header(profile, data):
    """Retry failed private header drafts only under the known IA32 server profile."""
    if not _enabled(profile) or _conditions(profile['spec']) != _LINUX_SERVER:
        return None
    from . import header_drafts
    try:
        clean = auto_headers._clean(header_drafts.contracts(data))
        stamp = sha256(data).hexdigest()
        if stamp == _TICK_SHA:
            # Preserve the actual truncation expressions and their different spill points.
            projected = re.sub(r'^#if DEDICATED && !defined\(_MSC_VER\)\n([^#]*)'
                               r'(?:#elif DEDICATED\n[^#]*)?#else\n[^#]*#endif\n', r'\1', clean, flags=re.M)
        elif stamp == _SOLDIER_SHA:
            # The two overloads occupy different slots on each platform.
            projected = re.sub(r'^#if defined\(_MSC_VER\)\n[^#]*(?:#else\n([^#]*))?#endif\n',
                               r'\1', clean, flags=re.M)
        elif stamp == _SAMPLE_SHA:
            projected = re.sub(r'^#if DEDICATED\n([^#]*)#else\n[^#]*#endif\n', r'\1', clean, flags=re.M)
            projected = projected.replace('using RandomSample = bf2x87::Real;', 'typedef bf2x87::Real RandomSample;')
        else:
            projected = _HEADER_GROUP.sub(_branch, clean)
        if clean != projected:
            # Reject remaining nested, unknown or incomplete groups. The caller
            # must still pass the ordinary draft checks on the retained text.
            comparison.style(projected, header=True)
            return projected.encode()
    except (ValueError, ReconError):
        return None


_WIDTH = re.compile(rf'static_assert\((sizeof\(({_TYPE})\) *== *(?:[1-9]\d*|0x[0-9a-fA-F]+)),\s*"[^"\\\n]*"\);')


def _source_widths(text):
    """Retain a paired x86 size assertion as a C++98 negative-bound check."""
    code = source.masked(text)
    for m in reversed(list(_HEADER_GROUP.finditer(text))):
        test, first, alternate, second = m.groups()
        if (test not in _WIN32_WIDTH or alternate != '#elif defined(__i386__)'
                or not code.startswith(test, m.start()) or not code.startswith(alternate, m.start(3))
                or not code.startswith('#endif', m.end()-7)):
            continue
        left, right = (_WIDTH.fullmatch(auto_headers._clean(s.encode()).strip()) for s in (first, second))
        if not left or not right or left[2] != right[2]:
            continue
        name = 'check_'+re.sub(r'\W', '_', right[1])
        check = f'typedef char {name}[({right[1]}) ? 1 : -1];'
        text = text[:m.start()]+check+'\n'*m[0].count('\n')+text[m.end():]
    return text


def _real_locals(text):
    """Name the result of a direct call to the frozen extended-precision helpers."""
    code = source.masked(text)
    calls = re.compile(rf'(?m)^[ \t]*(?:const +)?(auto) +{_NAME} *= *'
                       r'bf2x87::(?:add|sub|mul|div|wide|abs|squareRoot)\(')
    for match in reversed(list(calls.finditer(code))):
        depth = 1
        for mark in re.finditer(r'[();{}]', code[match.end():]):
            if mark[0] not in '()':
                break
            depth += 1 if mark[0] == '(' else -1
            if depth == 0:
                if re.match(r'[ \t]*;', code[match.end()+mark.end():]):
                    text = text[:match.start(1)]+'bf2x87::Real'+text[match.end(1):]
                break
    return text


def _source(data, conditions, *, real=False):
    """Keep physical line numbers and require both arms to pass the source policy."""
    text = data.decode('utf-8-sig').replace('\r\n', '\n')
    if conditions == _LINUX_SERVER and '#elif defined(__i386__)' in text:
        reduced = _source_widths(text)
        if reduced != text:
            comparison.style(reduced, header=True)
            return reduced.encode()
    active, alternate, seen, compound = None, False, False, False
    kept, reviewed = [], []
    for raw, line in zip(text.split('\n'), source.masked(text).split('\n'), strict=True):
        directive = line.strip()
        if not directive.startswith('#') or re.match(r'#\s*include\b', directive):
            reviewed.append(raw)
            kept.append('' if active is False else raw)
            continue
        if directive != raw.strip(' \t'):
            return None
        if active is None and directive in conditions:
            active, alternate, seen = conditions[directive], False, True
            compound |= directive not in _SERVER
        elif active is not None and directive == '#else' and not alternate:
            active, alternate = not active, True
        elif active is not None and directive == '#endif':
            active = None
        else:
            return None
        kept.append('')
        reviewed.append('')
    if seen and active is None:
        comparison.style('\n'.join(reviewed), header=True)
        selected = '\n'.join(kept)
        if real and compound:
            selected = _real_locals(selected)
        if compound and re.search(r'\bauto\b', source.masked(selected)):
            # Type deduction and lambdas need a separate C++98 conversion.
            return None
        return selected.encode()


_ORDINARY = {'#if defined(_WIN64) || defined(__LP64__)': False,
             '#if defined(__unix__) || defined(__linux__) || defined(BF2_PLATFORM_POSIX)': True,
             '#if defined(BF2_LINUX_CLIENT) && !DEDICATED': False,
             '#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED': False}


def fragment_source(profile, data, compat, *, split=False, ordinary=False):
    """Resolve literal target guards before checking complete, isolated definitions."""
    if not _enabled(profile) or _conditions(profile['spec']) != _LINUX_SERVER:
        raise ValueError('conditional scope')
    text = data.decode('utf-8-sig').replace('\r\n', '\n')
    conditions = _LINUX_SERVER | {'#if !DEDICATED || defined(_WIN32)': False,
                                  '#if defined(__APPLE__)': False,
                                  '#if defined(__APPLE__) && !DEDICATED': False,
                                  '#if !defined(_WIN32)': True, '#ifdef _WIN32': False,
                                  '#if DEDICATED && defined(_WIN32)': False,
                                  '#if defined(_M_IX86)': False, '#ifdef _MSC_VER': False,
                                  '#if defined(_MSC_VER)': False, '#if !defined(_MSC_VER)': True,
                                  '#if defined(_MSC_VER) && !defined(_M_IX86)': False}
    if split:
        # The verified dedicated target excludes both conjunctions regardless
        # of optional plugin defines in another image.
        conditions.update({'#if defined(_MSC_VER) && defined(_M_IX86)': False,
                           '#if !DEDICATED && (defined(_MSC_VER) || defined(BF2_STATIC_PLUGINS))': False})
    if ordinary:
        # Only the verified 32-bit Linux profile reaches this point. The
        # client terms cannot change the conjunction on a dedicated server.
        conditions.update(_ORDINARY)
    if compat and sha256(compat).hexdigest() == _X87_SHA:
        # The pinned compatibility declarations define neither optional carrier.
        conditions.update({'#if defined(BF2X87_NATIVE_EXTENDED)': False,
                           '#if defined(BF2X87_SOFT_EXTENDED)': False})
    stack, active = [], True
    kept, reviewed = [], []
    for raw, line in zip(text.split('\n'), source.masked(text).split('\n'), strict=True):
        directive = line.strip()
        if not directive.startswith('#') or re.match(r'#\s*include\b', directive):
            reviewed.append(raw)
            kept.append(raw if active else '')
            continue
        if directive != raw.strip(' \t') and not (
                ordinary and directive == '#endif' and re.fullmatch(r'[ \t]*#endif[ \t]+//[ \w.-]+', raw)):
            raise ValueError('conditional scope')
        if directive in conditions:
            take = conditions[directive]
            stack.append((active, take, False))
            active = active and take
        elif directive == '#endif' and stack:
            active, _, _ = stack.pop()
        elif stack and not stack[-1][2] and (directive == '#else' or directive.startswith('#elif ')):
            parent, taken, _ = stack.pop()
            alternate = directive == '#else'
            test = '#if '+directive[6:]
            if not alternate and test not in conditions:
                raise ValueError('conditional scope')
            take = alternate or conditions[test]
            stack.append((parent, taken or take, alternate))
            active = parent and not taken and take
        else:
            raise ValueError('conditional scope')
        reviewed.append('')
        kept.append('')
    if stack:
        raise ValueError('unfinished conditional')
    comparison.style('\n'.join(reviewed), header=True)
    return '\n'.join(kept).encode()


def fragment_header(data):
    """Retain the active x86 size checks in a private sibling."""
    from . import header_drafts
    clean = auto_headers._clean(header_drafts.contracts(data))
    projected = re.sub(r'^#if defined\(__i386__\) && !defined\(_MSC_VER\)\n([^#]+)#endif\n',
                       lambda m: m[1] if header_platform._assertions(m[1]) else m[0], clean, flags=re.M)
    return projected.encode() if projected != clean else data


_WRAPPED = re.compile(r'(?m)(^#if !DEDICATED\n)([ \t\w:*&]+\([\w:,*&. \t\n]*\);)\n(?=^#endif$)')
_CAMERA = 'Game/DemoRecorder/DemoSpectatorCamera.cpp'
_CAMERA_SHA = '1590db0bc9abb974bd464fd137dadd9982f42d9f21eee7a70a8e27cf183a4382'
_SUPPLY = 'Game/Objects/Game/SupplyDropManager.cpp'
_SUPPLY_SHA = '45ece4cc08397d1726c30033354f7bd19909d764fe2f00c0016f3925f34fbaed'
_VECTOR_SHA = '9c00b20dc7f8244613ffcd30fcb27d86d2ee9576f2cb31dfc04008308258f6ad'
_VECTOR = re.compile(rb'(?m)^([ \t]*(?:const )?Vec3 (?:result|target|angles|eye|up|parked|sum)) = \{([^{};]+)\};')
_SUPPLY_VECTOR = re.compile(rb'(?m)^([ \t]*(?:const )?Vec3 (?:position|rayEnd|hitPoint|rotation)) = \{([^{};]+)\};')
_HEIGHTMAP = 'Physics/HeightmapEditable.cpp'
_HEIGHTMAP_SHA = 'bedb8ae1dd778ad942fb9e92234f0341d27f439a5f7a93aabf9bc24c81230690'
_X87_SHA = '054d674ebee5bec7ff026e51e1fa73b08e15f894ab40659ac7e96fbc62119ee0'
_MATERIAL_SHA = '3e180759fb997e65ed797c434ccc38118e1df6df72b34d8ee6257d2f6412ad06'
_CELL_SHA = 'e76116f05d752d723f2d5cdf8190478b76395d7fd16e0cfb18fe4260f48f4ea6'
_VARS_SHA = '77f6f8d9c5974df8cc030ea34ce73e65753e3281f02c52c513658059e80971fa'


def _cell_ranges(data):
    """The three authoring maps share an unsigned key and a read-only loop."""
    for name, value in ((b'effect', b'IObjectTemplate*'), (b'decal', b'IObjectTemplate*'),
                        (b'sound', b'MMCell::CellSound')):
        field = b'cell->m_'+name+b'Templates'
        pattern = rb'for \(const auto& '+name+rb' : '+field+rb'\)\n([^\n]+;)'
        iterator = b'std::map<unsigned int, '+value+b'>::const_iterator'
        loop = (b'for ('+iterator+b' '+name+b' = '+field+b'.begin(); '+name+b' != '
                +field+b'.end(); ++'+name+b')\n')
        data, count = re.subn(pattern, lambda m: loop+m[1].replace(name+b'.', name+b'->'), data)
        if count != 1:
            raise ValueError('unexpected material map range')
    return data


def project(profile, path, files, pinned):
    """Retry rejected source only. Leave all ordinary and pinned headers alone."""
    if not _enabled(profile) or path in pinned or not path.endswith('.cpp'):
        return {}
    conditions = _conditions(profile['spec'])
    original = files[path]
    original_sha = sha256(original).hexdigest()
    if (conditions == _LINUX_SERVER and path == 'Physics/MaterialManager.cpp'
            and original_sha == _MATERIAL_SHA and sha256(files.get('Physics/MMCell.h', b'')).hexdigest() == _CELL_SHA):
        original = _cell_ranges(original)
        conditions = conditions | {'#if defined(_MSC_VER)': False}
    if (conditions == _LINUX_SERVER and path == 'Game/Utility/Vars.cpp' and original_sha == _VARS_SHA
            and sha256(pinned.get('Platform/X87Compat.h', b'')).hexdigest() == _X87_SHA):
        # The pinned compatibility header defines no BF2X87_NATIVE_EXTENDED.
        # Resolve only this inner guard before checking the outer server group.
        original = re.sub(rb'#if defined\(BF2X87_NATIVE_EXTENDED\)\n[^#]*?#else\n([^#]*)#endif\n',
                          lambda m: m[1]+b'\n'*(m[0].count(b'\n')-m[1].count(b'\n')), original)
    real = (conditions == _LINUX_SERVER and b'auto' in original and 'Platform/X87Compat.h' in pinned
            and sha256(pinned['Platform/X87Compat.h']).hexdigest() == _X87_SHA)
    data = _source(original, conditions, real=real)
    if data is None:
        return {}
    vectors = {_CAMERA: (_CAMERA_SHA, 7, _VECTOR), _SUPPLY: (_SUPPLY_SHA, 4, _SUPPLY_VECTOR)}
    if (path in vectors and original_sha == vectors[path][0]
            and sha256(pinned.get('Math/Vec3.h', b'')).hexdigest() == _VECTOR_SHA):
        # The pinned vector provides a three-float constructor, so it is
        # not an aggregate in C++98. Preserve each active initializer's terms.
        data, count = vectors[path][2].subn(rb'\1(\2);', data)
        if count != vectors[path][1]:
            raise ValueError('unexpected dedicated vector initializers')
    if (path == _HEIGHTMAP and original_sha == _HEIGHTMAP_SHA
            and sha256(pinned.get('Platform/X87Compat.h', b'')).hexdigest() == _X87_SHA):
        # The included compatibility header supplies the global type via <stdint.h>.
        if data.count(b'std::uint32_t') != 2:
            raise ValueError('unexpected dedicated unsigned width conversions')
        data = data.replace(b'std::uint32_t', b'::uint32_t')
    result = {path: data}
    header = path[:-4]+'.h'
    if header not in pinned and b'#if !DEDICATED' in files.get(header, b''):
        # A wrapped parameter list is still a single declaration. Keep the
        # guard for the existing inactive-client validator in header discovery.
        original = auto_headers._clean(files[header])
        joined = _WRAPPED.sub(lambda m: m[1]+re.sub(r'\n[ \t]*', ' ', m[2])+'\n', original)
        if joined != original:
            result[header] = joined.encode()
    return result


def dependencies(graph, projection):
    """Replace only affected graph rows, including changed client-only includes."""
    # Resolution uses the complete set of names. Leave unchanged contents
    # unparsed here and retain their original edges, diagnostics and hashes.
    changed = type_inventory.graph(dict.fromkeys(graph['edges'], b'') | projection)
    return {field: rows | {name: changed[field][name] for name in projection}
            for field, rows in graph.items()}
