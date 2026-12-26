"""Recheck blocked stream consumers in their isolated, measured source queues."""
from hashlib import sha256
import re

from . import (auto, auto_filemanager, auto_headers, auto_issue_replay, auto_owners,
               auto_reconcile, auto_storage, build, headers, source,
               stream_stage, stream_tree)
from .config import ReconError
from .util import digest


_STREAM = 'src/'+stream_tree.STREAM
_MEMORY = 'src/'+stream_tree.MEMORY
_FILES = 'src/IO/File/IFileSystem.h'
_VECTOR = re.compile(r'^/checkout/'+re.escape(_FILES)+
                     r":(\d+):(?:\d+:)? error: `vector' undeclared in\s+namespace `std'", re.M)


def _missing_vector(owner, policy, staged):
    """Require the current owner failure and the same use in the prepared header."""
    from . import auto_advance, auto_promote
    rules, storage, _ = auto_promote._rules()
    _, _, stamp = auto_promote._inputs(owner, policy.live, auto_advance.COMPLETION_TRIALS,
                                       rules, storage, auto_storage.parked(owner))
    path = headers._path(owner.view.root, 'state/owners/blocked/'+stamp+'.json')
    if not path.is_file() or path.stat().st_size > 256*1024:
        return False
    detail = auto.read(path)
    desc = dict(units=policy.mapped | policy.partial)
    if (detail['status'] != 'blocked' or detail['source'] != owner.path or detail['trials'] != []
            or _STREAM not in detail['reused'] or _FILES not in detail['headers']
            or detail['total'] != len(owner.rows) or detail['exact'] != owner.exact
            or not detail['reason'].startswith(owner.key+' compiler exit 1 ')
            or not auto_promote._unchanged(path, desc, owner.view.root, policy.live)):
        return False
    lines = source.masked(staged.decode()).splitlines()
    return any(0 < n <= len(lines) and re.search(r'\bstd::vector\s*<', lines[n-1])
               for n in map(int, _VECTOR.findall(detail['reason'])))


def _edits(owner, files, policy):
    live = policy.sources
    _, _, overlay = auto_reconcile.prepare(owner.path, files, live, dedicated=True, config=owner.view)
    if _STREAM not in overlay['reused']:
        return
    if overlay['conflicts'] == {_MEMORY: 'incompatible existing header'}:
        # Reproduce the bootstrap transformation, including whitespace in the
        # virtual declarations. Never substitute an arbitrary live interface.
        if sha256(files[_MEMORY]).hexdigest() != stream_tree.PINS[stream_tree.MEMORY]:
            return
        raw = {name: build.tree_path(owner.view.root, stream_stage.ROOT+name).read_bytes().decode()
               for name in stream_tree.PINS}
        memory = stream_tree.candidate(raw)[stream_tree.MEMORY].encode()
        if memory == live[_MEMORY]:
            return {_MEMORY: memory}
        return
    staged = overlay['changes'].get(_FILES)
    if (overlay['conflicts'] or not staged or _FILES in live
            or sha256(files[_FILES]).hexdigest() != auto_filemanager._LAYOUT[_FILES]
            or b'#include <vector>' not in files[_STREAM] or b'#include <vector>' in live[_STREAM]
            or b'#include <vector>' in staged or not _missing_vector(owner, policy, staged)):
        return
    # The installed interface omits the string reader and its vector
    # include. Test the actual reduced interface and direct include together.
    text = staged.decode()
    guard = auto_headers._GUARD.fullmatch(text)
    pos = guard.start(2) if guard else 0
    return {_STREAM: live[_STREAM], _FILES: (text[:pos]+'#include <vector>\n'+text[pos:]).encode()}


def candidate(q):
    """Only reopen an unpublished file with a current exact body and a changed header proposal."""
    current = q.state.get('files', {})
    if _STREAM not in current or current.keys().isdisjoint({_MEMORY, _FILES}):
        return
    try:
        plan, policy, unit = q.plan, q.policy, q.view.pool_unit
        if ((current[_STREAM], policy.live.get(_STREAM)) != auto_reconcile._NARROW[_STREAM]
                or unit in policy.partial or plan['units'][unit] in policy.live
                or not q.rows.keys().isdisjoint(policy.covered)):
            return
        checked = auto_issue_replay.checked_owner(q)
        if not checked:
            return
        owner, files = checked
        if _STREAM not in files or files.keys().isdisjoint({_MEMORY, _FILES}):
            return
        edits = _edits(owner, files, policy)
        if not edits or any(plan['files'][p] != current[p] or '/checkout/'+p not in owner.dependencies for p in edits):
            return
        for path in {_STREAM, *edits}:
            target = headers._path(q.view.root, path)
            if path == _FILES:
                if path in policy.live or target.exists():
                    return
                continue
            data = policy.sources[path]
            if sha256(data).hexdigest() != policy.live[path] or target.read_bytes() != data:
                return
        _, _, after = auto_reconcile.prepare(owner.path, files | edits, policy.sources, dedicated=True, config=q.view)
        if (after['conflicts'] or _STREAM not in after['reused']
                or _MEMORY in edits and _MEMORY not in after['reused']
                or _FILES in edits and after['changes'].get(_FILES) != edits[_FILES]):
            return
        key = digest(['stream-consumer', digest(plan), owner.dependencies, auto_owners.hashes(edits)])
        if key not in q.state.get('type_trials', {}):
            item = next(i for s, i in owner.items.items() if q.rows[s]['state'] == 'exact')
            return key, item, dict(kind='stream-consumer', type='dice::hfe::io::IStream',
                                   changes={p: data.decode() for p, data in edits.items()})
    except (OSError, ValueError, LookupError, TypeError, AttributeError, ReconError):
        return


def replay(q, image):
    if image is None or auto.paused(q.view) or sha256(image.data).hexdigest() != q.plan['profile']['program_sha256']:
        return
    if prepared := candidate(q):
        return auto_issue_replay._check(q, image, *prepared)
