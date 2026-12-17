"""Shared C++98 enum drafts for reviewed Linux IA-32 weapon and projectile types."""
from hashlib import sha256
import posixpath
import re

from . import auto_slots, comparison, header_drafts, source
from .config import ReconError


# Pins cover the converted declarations, field uses and inline code together.
# The server's world::FireRate store (0x082626b9) and vector step (0x086624cf),
# FireState store (0x08265179), ReloadState read (0x08259327) and TargetType
# getters (0x082934ea, 0x082949da) use four bytes. The alternate display
# argument at 0x082531cc and lock state at 0x0822ebd7 also use a word of 32 bits.
# No enumerator, valid range or signedness is recovered by these checks.
_SITES = {
    'Game/Objects/FireCompTemplate.h':
        ('6c18248fe8a0601abbb5b9dad5d8a7af106519c734e2cba17a18e577bfd768b6', ('FireRate',)),
    'Game/Objects/IWeaponObject.h':
        ('2c0ce1fa6617d4e27847a3f6de34fd297173bdeff05ffa1941e753093bec5a45', ('FireRate',)),
    'Game/Objects/Weapons/FireComponents/FireComp.h':
        ('2395e7d65ddbf2806e6a869873f27e9a7119839ffbaccc68ed352ee26081fb82', ('FireState', 'ReloadState')),
    'Game/Objects/Weapons/GenericFireArm.h':
        ('76d580b15ab5cfe0f1d9fb9efdf015a1fdde876e9696ec861ef63978c054fcdd', ('FireState', 'AlternateDisplayMode')),
    'Game/Objects/IWeaponHudComp.h':
        ('98ac5ff8e49dd7fcc6127115aa1efef843883f67b36a0f73f4018c3d93e3c4d1', ('WarningState',)),
    'Game/Objects/Projectiles/GenericProjectile.h':
        ('c9fe49b4c7cb00afb13ceeb32692c13cdc6e1afce585e06b01a5a9b025311779', ('TargetType',)),
}
_AMMO = 'src/Game/Objects/Weapons/AmmoComponents/AmmoComp.h'
_AMMO_PIN = '3d70d2bd7d17181e54f04d6505f8084b9d2badc6c219fb8a739b4b1056f684ab'
_WORLD = ('dice', 'hfe', 'world')
_SIGNATURE = (
    r'(?:(?:void|bool) +(?:\w+::)*\w+\((?:FireRate|ReloadState|FireState)'
    r'(?: +\w+)?(?:, *bool +\w+)?\)|(?:FireRate|ReloadState|FireState|TargetType) +(?:\w+::)*\w+\(\))'
    r'(?: +const)?')


def _scope(code, end):
    stack = []
    for token in re.finditer(r'\bnamespace\s+(\w+)\s*\{|[{}]', code[:end]):
        if token[0] == '}':
            if not stack:
                raise ValueError('unbalanced enum scope')
            stack.pop()
        else:
            stack.append(token[1])
    return tuple(stack)


def _check_uses(path, data, word):
    code = source.masked(data.decode('utf-8-sig'))
    if not word.search(code):
        return
    if path == _AMMO and sha256(data).hexdigest() == _AMMO_PIN:
        return
    if path.endswith('.h'):
        for line in re.finditer(r'(?m)^.*$', code):
            if not word.search(line[0]):
                continue
            if (_scope(code, line.start()) != (*_WORLD, None)
                    or not re.fullmatch(r'(?:virtual +)?'+_SIGNATURE+r'(?: *= *0)?;', line[0].strip())):
                raise ValueError('unreviewed enum use in '+path)
    else:
        # Only the signature can mention the type. Keep casts and values out.
        spans = {}
        auto_slots._definitions(code, ranges=spans)
        allowed = [(start, end) for end, (start, _, scope) in spans.items()
                   if scope == _WORLD and re.fullmatch(_SIGNATURE, code[start:end].strip())]
        if any(not any(a <= m.start() < b for a, b in allowed) for m in word.finditer(code)):
            raise ValueError('unreviewed enum use in '+path)


def rejected_methods(path, marked, spans):
    """Identify whole isolated methods to exclude before repeating extraction."""
    names = {name for _, types in _SITES.values() for name in types}
    word = re.compile(r'\b(?:'+'|'.join(sorted(names))+r')\b')
    path = 'src/'+path.removeprefix('src/')
    lines = marked.split('\n')
    rejected = {}
    for sid, (start, stop) in spans.items():
        fragment = '\n'.join(lines[start-1:stop-1])
        marker = 'slot_'+sid.replace(':', '_')
        if (not 1 <= start < stop <= len(lines) or fragment.count('/* recon:'+marker+' */') != 1
                or fragment.count('/* end:'+marker+' */') != 1):
            raise ValueError('invalid enum method span '+sid)
        try:
            _check_uses(path, fragment.encode(), word)
        except ValueError as exc:
            rejected[sid] = str(exc)
    return rejected


def _header(name):
    guard = 'GAME_ENUMS_'+name.upper()+'_H'
    lines = ['#ifndef '+guard, '#define '+guard, '']
    lines.extend('namespace '+part+' {' for part in _WORLD)
    lines.extend(['', '// The original enumerators are unknown.', 'enum '+name+' {};',
                  'typedef char check_sizeof_'+name+'[(sizeof('+name+') == 4) ? 1 : -1];', ''])
    lines.extend('}' for _ in _WORLD)
    return '\n'.join(lines)+'\n\n#endif\n'


def _vector_initializers(values):
    # The recovered vector is a class with a three-float constructor. These
    # braced initializers are valid for aggregates only in the server dialect.
    path = 'src/Game/Objects/Weapons/AmmoComponents/ReplenishingAmmoComp.cpp'
    if (sha256(values.get(path, b'')).hexdigest() != '3f8e1661ccf04ef2d49f8b6b83b4e8858d13e027db84ee6fcbda68e68cacf056'
            or sha256(values.get('src/Math/Vec3.h', b'')).hexdigest()
            != '9c00b20dc7f8244613ffcd30fcb27d86d2ee9576f2cb31dfc04008308258f6ad'):
        return values
    data, count = re.subn(rb'(Vec3 (?:hitPoint|hitNormal|direction)) = \{([^{};]+)\};',
                          rb'\1(\2);', values[path])
    if count != 3:
        raise ValueError('changed vector constructors')
    return values | {path: data}


def project(values, cache):
    """Retry a rejected Linux discovery closure, leaving the shared draft cache intact."""
    sites = {}
    for key, (pin, names) in _SITES.items():
        path = 'src/'+key
        if path not in values:
            continue
        data = values[path]
        item = cache.get(key)
        if (not item or item[0] != data or item[2] or sha256(data).hexdigest() != pin
                or tuple(e['name'] for e in item[1] if e['kind'] == 'opaque-enum') != names):
            raise ValueError('unreviewed enum draft '+path)
        sites[path] = names
    types = {name for names in sites.values() for name in names}
    if not types.intersection(('FireRate', 'TargetType')):
        raise ValueError('no reviewed enum draft')
    word = re.compile(r'\b(?:'+'|'.join(sorted(types))+r')\b')
    occupied = {path.casefold() for path in values}
    changes = {}
    for path, data in values.items():
        if path not in sites:
            if any(name.encode() in data for name in types):
                _check_uses(path, data, word)
            continue
        text = data.decode('utf-8-sig')
        includes = []
        for name in sites[path]:
            target = 'src/Game/Enums/'+name+'.h'
            code = source.masked(text)
            enum = 'enum '+name+' {};'
            if (target.casefold() in occupied or code.count(enum) != 1
                    or _scope(code, code.index(enum)) != _WORLD):
                raise ValueError('ambiguous enum '+name)
            changes[target] = _header(name)
            includes.append('#include "'+posixpath.relpath(target, posixpath.dirname(path))+'"')
            pos = code.index(enum)
            text = text[:pos]+text[pos+len(enum):]
        pos = source.masked(text).index('namespace dice')
        changes[path] = text[:pos]+'\n'.join(includes)+'\n\n'+text[pos:]
    try:
        for text in changes.values():
            comparison.style(text, header=True)
    except ReconError as exc:
        raise ValueError(str(exc)) from exc
    result = values | {path: text.encode() for path, text in changes.items()}
    # Modified headers contained exactly the reviewed edits. All other opaque
    # types still have their original cache entries and must pass normal checks.
    header_drafts.check_discovery(result, cache)
    return _vector_initializers(result)
