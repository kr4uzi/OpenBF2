"""Project literal server branches of pinned sources for private Linux drafts."""
from hashlib import sha256
import re

from . import auto_headers, comparison, source, type_inventory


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
