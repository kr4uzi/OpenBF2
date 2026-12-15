"""Checked inputs for local data and a weak provider. No verdicts or live writes."""
from hashlib import sha256
import posixpath
import re
import struct

from match import Unusable


LOGIC = 'Game/IGameLogic.h'
SERVER = 'Game/GameServer/ServerInfo.cpp'
INPUT = 'src/IO/Input/Input.h'
AXES = '_ZN4dice3hfe2io15playerInputAxesE'
SQUADS = '_ZN4dice3hfe17defaultSquadNamesE'
ZERO = '_ZN4dice3hfe5world7zeroVecE'
_DEPENDENCIES = {
    LOGIC: '50a6f56c2ffffd1cc2207c1d5e91db7fc9665cd8e2aac42ffc7ea4f8dd501510',
    'Game/IEventListener.h': '339f8aa20791d8294d83455d48c73a3b9df07198cc577a6d7a7636fc8c2a2c2d',
    'Math/Vec3.h': '9c00b20dc7f8244613ffcd30fcb27d86d2ee9576f2cb31dfc04008308258f6ad',
}
_SERVER_INPUTS = {
    SERVER: 'd625b0be2172ae62862ea67cd9d4795060588df1e8e1e6d316128a79b7440a3c',
    SERVER[:-4]+'.h': 'cf43967788238408748b1961b0821c5c9b7eb80964cbecbcd8860f4761b7652f',
}
_INPUT_SHA = '3ccdc1b2ba8725b3d8c2cb7971fd2061e0fe683c084f5ac83cdc9fc5e036a868'


def _pinned(files, expected):
    return all(sha256(files.get(path, b'')).hexdigest() == pin for path, pin in expected.items())


def applicable(source, best):
    """Decide whether prior owner diagnostics can exclude the additional local repairs."""
    if not isinstance(source, str) or not isinstance(best, dict):
        return True
    tasks = best.get('tasks')
    if not isinstance(tasks, list) or not tasks or len(tasks) >= 64:
        return True  # Tasks can be truncated.
    for task in tasks:
        if not isinstance(task, dict) or not isinstance(task.get('name'), str):
            return True
        if task['name'] in (AXES, SQUADS, ZERO, '_ZSt8__ioinit'):
            return True
        if source.startswith('src/Game/GameEvents/') and task.get('kind') in ('binding', 'constructor', 'destructor'):
            return True
    return False


def declarations(files, pinned):
    """Use the complete event enum and the Vec3 declaration of this C++98 context.

    Resolve the include before computing the closure, for every user of this
    header. Never override a pinned declaration of the logic interface.
    """
    if LOGIC in pinned or not _pinned(files, _DEPENDENCIES):
        return {}
    data = files[LOGIC].replace(b'#include <list>', b'#include "IEventListener.h"\n#include <list>')
    data = re.sub(br'^enum +EventCategory +: int;[^\n]*\n', b'', data, flags=re.M)
    # These three enums already have empty definitions. Supply no new enumerators.
    data = re.sub(br'^(enum +(BeginRoundState|MaterialCollisionType|TargetType)) +: int \{\};',
                  br'\1 {};', data, flags=re.M)
    data = data.replace(b'namespace Math { struct Vec3; struct Vec4; }',
                        b'struct Vec3;\nnamespace Math { struct Vec4; }')
    return {LOGIC: data.replace(b'typedef Math::Vec3 Vec3;\n', b'')}


def provider(files, path, selected, image):
    """Correct a conflicting cv qualifier and the linked function-static name.

    Restrict these edits to the owning draft. The generated headers for
    other translation units retain their own independent input hashes.
    """
    if (path != SERVER or selected.get('33:41958') != 'dice::hfe::ServerInfo::getRequestResponse()'
            or not _pinned(files, _SERVER_INPUTS)):
        return {}
    names = {s.index: s.name for s in image.symtab if s.scope == (33, 135) and s.table == 33
             and s.kind == 1 and not s.binding and image.section(s.section).kind == 8}
    if (names.get(136) != '_ZSt8__ioinit'
            or names.get(138) != '_ZGVZN4dice3hfe10ServerInfo8instanceEvE3obj'
            or names.get(139) != '_ZZN4dice3hfe10ServerInfo8instanceEvE3obj'):
        return {}
    result = {name: files[name].replace(b'getRequestResponse() const', b'getRequestResponse()')
              for name in _SERVER_INPUTS}
    result[path] = b'#include <iostream>\n'+result[path].replace(
        b'static ServerInfo s_instance;\n    return &s_instance;', b'static ServerInfo obj;\n    return &obj;')
    return result


def local_axes(image, record, row):
    """Identify one independent, unrelocated local array in its own file scope."""
    try:
        owner = image.file_record(record['index'])
        if (owner.table, owner.name) != (record['table'], record['name']):
            return False
        s, = [s for s in image.symtab if s.scope == owner.scope and s.name == AXES]
        if (row.get('check') != 'data' or row.get('state') != 'missing'
                or row.get('symbol') != dict(table=s.table, index=s.index, address=s.value, name=s.name)
                or (s.kind, s.binding, s.visibility, s.size) != (1, 0, 0, 36) or s.value % 4
                or image.relocated(s.value, s.size)):
            return False
        section, offset = image.at(s.value, s.size)
        data = image.section(section)
        return (section == s.section and (data.name, data.kind, data.flags) == ('.data', 1, 3)
                and image.bytes(section, offset, s.size) == struct.pack('<9I', *range(8), 64)
                and not any(other is not s and other.section == section and other.kind != 3
                            and other.value < s.value+s.size and other.value+max(1, other.size) > s.value
                            for other in image.symbols))
    except (KeyError, ValueError, Unusable):
        return False


def input_dependency(path, files, image, report):
    """A production enum can be reused only for the verified same-scope data."""
    if (image is None or not re.fullmatch(r'src/(?:[\w-]+/)*[\w-]+\.cpp', path, re.ASCII)
            or path.rsplit('/', 1)[-1] != report['unit']['name']
            or not _pinned(files, {INPUT: _INPUT_SHA})
            or report.get('program_sha256') != sha256(image.data).hexdigest()):
        return False
    missing = [r for r in report['checks'] if r['name'] == AXES]
    return len(missing) == 1 and local_axes(image, report['unit'], missing[0])


def input_include(path):
    return '#include "'+posixpath.relpath(INPUT, posixpath.dirname(path))+'"'


def parked(owner):
    """Select only previously measured bodies with a data-only diagnostic."""
    output = {}
    for sid, row in getattr(owner, 'state', {}).get('finished', {}).items():
        evidence = row.get('best') or {}
        if (sid in owner.items and owner.rows[sid]['state'] == 'different'
                and row.get('status') == 'parked' and evidence.get('state') == 'unverified'
                and evidence.get('percentage') == 100
                and str(evidence.get('diagnostics')).startswith('uninitialised data: requires unit verification')):
            for job in row.get('runs', ()):
                for ticket in job.get('evidence', ()):
                    if (all(ticket.get(k) == evidence.get(k) for k in
                            ('candidate', 'context', 'report', 'percentage', 'state'))
                            and all(re.fullmatch('[a-f0-9]{64}', str(ticket.get(k)))
                                    for k in ('candidate', 'context', 'report'))):
                        output[sid] = ticket
    return output


def retries(owner, files):
    """Splice just the old body into the newly reconciled owner, never its headers."""
    from . import auto_repair, auto_slots, comparison
    from .config import ReconError
    for sid, evidence in sorted(parked(owner).items()):
        try:
            body, report = auto_repair.saved(owner.view, owner.plan['profile'], owner.items[sid], evidence)
            if (report['percentage'] != 100 or not report['diagnostics'].startswith(
                    'uninitialised data: requires unit verification')):
                continue
            slot = owner.plan['description']['units'][owner.key]['bodies'][sid]
            text = files[owner.path]
            auto_slots.declarations(text.decode(), slot, '')
            begin, end = (('/* '+tag+':'+slot+' */').encode() for tag in ('recon', 'end'))
            prefix, _, rest = text.partition(begin)
            old, _, suffix = rest.partition(end)
            edited = comparison.body_bytes(body)
            if comparison.body_bytes(old) == edited:
                continue
            value = prefix+begin+b' '+edited+b' '+end+suffix
        except (KeyError, OSError, ValueError, ReconError):
            continue
        yield dict(kind='storage', reason='Recheck the retained body for '+sid+' with current declarations.',
                   changes={owner.path: value})
