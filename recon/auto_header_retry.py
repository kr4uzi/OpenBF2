"""Rebuild diagnosed shared headers from frozen inputs in separate Linux queues."""
from hashlib import sha256
import re

from . import auto, auto_dedicated, auto_filemanager, comparison, source
from .config import ReconError
from .util import digest


SUFFIX = '-headers'
_CSTDINT = re.compile(r'^/checkout/(src/[^:\n]+\.h):\d+(?::\d+)?: cstdint: No such file or directory$', re.M)
_FIXED = re.compile(r'\bstd::(u?int(?:8|16|32|64|ptr)_t)\b')
_DIAGNOSTIC = re.compile(r'^/checkout/(src/[^:\n]+\.h):\d+(?::\d+)?: (?:error:|[^\n]+: No such file)', re.M)


def groups(root, catalog):
    """Group only reports for identical header bytes, including unsupported failures."""
    affected = {}
    for unit in catalog['units']:
        base = root/unit
        failure = base/'blocked.json'
        if not failure.is_file():
            continue
        record = auto.read(failure)
        paths = set(_DIAGNOSTIC.findall(record['reason']))
        if not paths:
            continue
        plan = auto.read(base/'plan.json')
        if record['plan'] != digest(plan) or plan['units'].keys() != {unit}:
            raise ReconError('changed automatic failure record '+unit)
        for path in paths & plan['files'].keys():
            pin = plan['files'][path]
            group = affected.setdefault((path, pin), dict(header=path, sha256=pin, units=[], functions=0, retries=[]))
            group['units'].append(unit)
            group['functions'] += len(plan['remainder'])
            if path in catalog.get('header_retries', {}).get(unit, ()):
                group['retries'].append(unit)
    return sorted((v for v in affected.values() if len(v['units']) > 1),
                  key=lambda g: (-g['functions'], g['header'], g['sha256']))


def _stdint(data):
    text = data.decode()
    if len(re.findall(r'^#include <cstdint>$', text, re.M)) != 1:
        return data
    for token in reversed(list(_FIXED.finditer(source.masked(text)))):
        text = text[:token.start()]+'::'+text[token.start(1):]
    return text.replace('#include <cstdint>', '#include <stdint.h>').encode()


def project(files, reason):
    """Only apply recognized corrections to headers named in the failed build."""
    result = files
    if ('/checkout/'+auto_filemanager.HEADER+':' in reason and 'check_sizeof_FileManager_____0x5C' in reason):
        result = auto_filemanager.project(files)
    for path in set(_CSTDINT.findall(reason)) & files.keys():
        result = result | {path: _stdint(files[path])}
    return result


def _derive(root, unit):
    failure = root/'blocked.json'
    if not failure.is_file():
        return
    blocked = auto.read(failure)
    reason = blocked.get('reason', '')
    if (not reason.startswith(tuple('queue build failed '+unit+' '+phase+' exit 1\n'
                                   for phase in ('compiler', 'dependency scan')))
            or not ('check_sizeof_FileManager_____0x5C' in reason or _CSTDINT.search(reason))):
        return
    plan = auto.read(root/'plan.json')
    if not auto_dedicated._enabled(plan['profile']):
        return
    tree = root/'baseline'
    if (blocked['status'] != 'blocked' or blocked['plan'] != digest(plan)
            or plan['version'] != 3 or set(plan['units']) != {unit} or plan['pilot']
            or plan.get('experiments') or 'header_retry' in plan or 'iterator_retry' in plan
            or any((root/name).exists() for name in ('current', 'baseline.json', 'run.json'))
            or comparison.source_inputs(tree) != plan['files']):
        raise ReconError('changed failed header inputs '+unit)
    files = {name: (tree/name).read_bytes() for name in plan['files']}
    changed = {k: v for k, v in project(files, reason).items() if v != files[k]}
    if not changed:
        return
    pins = {k: sha256(v).hexdigest() for k, v in changed.items()}
    proposal = dict(plan, files=plan['files'] | pins,
                    header_retry=dict(plan=blocked['plan'], failure=digest(blocked), changed=sorted(pins)))
    if 'fragments' in proposal:
        from . import auto_fragments
        proposal, selected = auto_fragments.restore(root.with_name(root.name+SUFFIX), proposal, files | changed)
        changed = {k: v for k, v in selected.items() if v != files[k]}
    return proposal, changed


def retry(root, unit):
    """A changed or orphaned retry must never silently replace a measured plan."""
    sibling = root.with_name(root.name+SUFFIX)
    if not ((root/'blocked.json').exists() or sibling.exists() or sibling.is_symlink()):
        return
    try:
        for path in (root/'blocked.json', root/'plan.json', root/'baseline', sibling, sibling/'plan.json'):
            if path.resolve() != path:
                raise ReconError('linked header retry input '+unit)
        result = _derive(root, unit)
        if sibling.exists():
            if not result or not sibling.is_dir():
                raise ReconError('orphaned header retry '+unit)
            record = sibling/'plan.json'
            if record.exists():
                if auto.read(record) != result[0]:
                    raise ReconError('changed header retry '+unit)
            elif any((sibling/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json')):
                raise ReconError('missing header retry plan '+unit)
        return result
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        raise ReconError('malformed header retry inputs '+unit) from None
