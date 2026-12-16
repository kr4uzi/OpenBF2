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


def _branch(match):
    test, first, alternate, second = match.groups()
    if test == '#if defined(_M_IX86) || defined(__i386__)' and alternate is None:
        return first if header_platform._assertions(first) else match[0]
    if (test, alternate) == ('#if defined(_M_IX86)', '#elif defined(__i386__)'):
        if header_platform._assertions(first) and header_platform._assertions(second):
            return second
        return match[0]
    if test not in _LINUX_SERVER or alternate not in (None, '#else'):
        return match[0]
    chosen = first if _LINUX_SERVER[test] else second or ''
    # Both arms are reviewed before either can be discarded. No field,
    # virtual slot, body, macro, or include can enter through this reduction.
    for block in (first, second):
        if block is not None:
            comparison.style(block)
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
    try:
        clean = auto_headers._clean(data)
        projected = _HEADER_GROUP.sub(_branch, clean)
        if clean != projected:
            # Reject remaining nested, unknown or incomplete groups. The caller
            # must still pass the ordinary draft checks on the retained text.
            comparison.style(projected, header=True)
            return projected.encode()
    except (ValueError, ReconError):
        return None


def _source(data, conditions):
    """Keep physical line numbers and require both arms to pass the source policy."""
    text = data.decode('utf-8-sig').replace('\r\n', '\n')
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
        if compound and re.search(r'\bauto\b', source.masked(selected)):
            # Type deduction and lambdas need a separate C++98 conversion.
            return None
        return selected.encode()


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


def project(profile, path, files, pinned):
    """Retry rejected source only. Leave all ordinary and pinned headers alone."""
    if (not _enabled(profile) or path in pinned or not path.endswith('.cpp')
            or (b'DEDICATED' not in files[path] and b'#if defined(_WIN32)' not in files[path])):
        return {}
    data = _source(files[path], _conditions(profile['spec']))
    if data is None:
        return {}
    original_sha = sha256(files[path]).hexdigest()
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
