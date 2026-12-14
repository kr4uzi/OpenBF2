"""Stage a partial C++98 interface and its callers. Never publish or grant credit."""
from hashlib import sha256
import re

from . import comparison, interface_evidence, source
from .config import ReconError
from .util import file_hash


CAMERA = 'src/Game/Objects/Base/Camera.cpp'
ADAPTER = 'src/Game/Objects/GeometryPartAccess.h'
HEADER = 'src/Geom/IGeometry.h'
CALLER = '33:22232'
_OLD_INCLUDE = b'#include "../GeometryPartAccess.h"'
_NEW_INCLUDE = b'#include "../../../Geom/IGeometry.h"'
_ADAPTER = '3ee7ed00254ee530a80680f2cafa0f555e1a1ffcd61740c842d8fafb67d88dc0'
_HELPERS = '6a09e9e4e7fb6597016a0c9511e382d4d56b7964a9a311609f45545cc5668a1b'
_BODY = '8c944775e3c6c96b0175a5489ac90ad47926c6c79cb26fcc9430574fe376bc01'
# Names are provisional. Neither the const qualifiers nor the discarded
# returns of the two setters can be recovered from these calls.
_GEOMETRY = {
    28: (27, 'setSubGeometry', 'selector'),
    30: (29, 'getSubGeometryCount', 'count'),
    31: (30, 'setLod', 'selector'),
}


def pins(paths, live):
    if CAMERA not in paths or ADAPTER not in paths:
        return {}
    result = dict(interface=file_hash(__file__), evidence=file_hash(interface_evidence.__file__))
    if HEADER in live:
        result[HEADER] = live[HEADER]
    return result


def _require(test, reason):
    if not test:
        raise ReconError('partial interface: '+reason)


def declaration(qualified, methods, destructor):
    """Render a prefix only when the two ABI orders agree after destructor expansion."""
    *parts, name = qualified.split('::')
    _require(parts and all(re.fullmatch('[A-Za-z][A-Za-z0-9_]*', n) for n in parts+[name]),
             'unsupported type name')
    _require(type(destructor) is int and 0 <= destructor < 128 and methods, 'missing destructor evidence')
    members = {destructor: ('protected', '~'+name+'()')}
    seen = set()
    for linux, (windows, method, kind) in methods.items():
        _require(type(windows) is int and type(linux) is int and 0 <= windows < 128
                 and windows not in members and linux == windows + (windows > destructor),
                 'inconsistent slot order')
        _require(re.fullmatch('[A-Za-z][A-Za-z0-9_]*', method) and method not in seen
                 and kind in ('selector', 'count'), 'unsupported or ambiguous operation')
        seen.add(method)
        signature = 'int '+method+'()' if kind == 'count' else 'void '+method+'(int index)'
        members[windows] = 'public', signature
    guard = (parts[-1]+'_'+name+'_H').upper()
    lines = ['#ifndef '+guard, '#define '+guard, '']
    lines.extend('namespace '+part+' {' for part in parts)
    lines.extend(['', 'class '+name, '{'])
    access = None
    for slot in range(max(members)+1):
        visibility, member = members.get(slot, ('private', 'void unknown'+str(slot)+'()'))
        if access != visibility:
            lines.append(visibility+':')
            access = visibility
        lines.append('    virtual '+member+' = 0;')
    lines.extend(['};', '']+['}']*len(parts)+['', '#endif', ''])
    text = '\n'.join(lines)
    comparison.style(text, header=True)
    return text.encode()


def _span(text, start, stop, pin):
    _require(text.count(start) == text.count(stop) == 1, 'missing or duplicated reviewed source')
    left, right = text.index(start), text.index(stop)
    _require(left < right and sha256(text[left:right].encode()).hexdigest() == pin,
             'changed reviewed source')
    return left, right


def _camera(text):
    old = '#include "../GeometryPartAccess.h"'
    _require(text.count(old) == 1, 'unexpected adapter include')
    text = text.replace(old, '#include "../../../Geom/IGeometry.h"')
    start = '#  define BF2_VCALL'
    last = 'inline void geomSetLod('
    _require(text.count(start) == text.count(last) == 1, 'missing or duplicated adapter')
    left, right = text.index(start), text.find('}', text.index(last))+1
    _require(sha256(text[left:right].encode()).hexdigest() == _HELPERS, 'changed forwarding helpers')
    text = text[:left]+text[right:]
    a, b = _span(text, '/* recon:slot_33_22232 */', '/* end:slot_33_22232 */', _BODY)
    body = text[a:b].replace('void*', 'geom::IGeometry*')
    body = re.sub(r'(object_detail::LayoutAccess::geometry\([^;]*\));', r'static_cast<geom::IGeometry*>(\1);', body)
    body = re.sub(r'geomSubGeometryCount\((\w+)\)', r'\1->getSubGeometryCount()', body)
    body = body.replace('geomSetSubGeometry(g, ', 'g->setSubGeometry(').replace('geomSetLod(g, ', 'g->setLod(')
    # The original calls through queryInterface again after inserting the first geometry.
    body = body.replace('if (pcoObject->getTemplate()->getClassID()',
                        'if (static_cast<IObject*>(pco->queryInterface(IID_IObject))->getTemplate()->getClassID()')
    revised = text[:a]+body+text[b:]
    _require(not re.search(r'\b(?:BF2_VCALL|geometry_part|geomSubGeometryCount|geomSetSubGeometry|geomSetLod)\b',
                           source.masked(revised)), 'remaining adapter consumer')
    return revised.encode()


def project(config, path, files):
    """Propose only the measured adapter. Unrelated inputs keep their ordinary checks."""
    if path != CAMERA or ADAPTER not in files:
        return files
    _require(config is not None and HEADER not in files, 'expected pinned geometry evidence inputs')
    evidence = interface_evidence.inspect(config)
    _require(evidence['linux']['sites'].keys() == _GEOMETRY.keys(), 'missing Linux calls')
    slot = evidence['renderers']['renddx9']['destructor_slot']
    header = declaration('dice::hfe::geom::IGeometry', _GEOMETRY, slot)
    if files[ADAPTER] == header:
        # An exact worker can already have replaced the adapter under its
        # frozen include path. Translate only the name for production.
        _require(files[path].count(_OLD_INCLUDE) == 1 and not re.search(
            r'\b(?:BF2_VCALL|geometry_part|geomSubGeometryCount|geomSetSubGeometry|geomSetLod)\b',
            source.masked(files[path].decode())), 'unexpected typed geometry caller')
        revised = files[path].replace(_OLD_INCLUDE, _NEW_INCLUDE)
    else:
        _require(sha256(files[ADAPTER]).hexdigest() == _ADAPTER, 'unexpected geometry adapter')
        revised = _camera(files[path].decode())
    result = files.copy()
    del result[ADAPTER]
    result[path], result[HEADER] = revised, header
    return result


def isolated(config, files):
    """Use the existing input paths so a successful trial can recover both files atomically."""
    mapped = project(config, CAMERA, files)
    _require(mapped[CAMERA].count(_NEW_INCLUDE) == 1, 'missing projected geometry declaration')
    return {CAMERA: mapped[CAMERA].replace(_NEW_INCLUDE, _OLD_INCLUDE), ADAPTER: mapped[HEADER]}
