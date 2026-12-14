"""Publish a single receipt-selected source change without staging the user's tree."""
from hashlib import sha256
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile

from .config import ReconError


_HASH = r'[0-9a-f]{64}'
_OID = re.compile(r'(?:[0-9a-f]{40}|[0-9a-f]{64})')
_PATH = re.compile(
    r'src/(?:[\w+-]+/)*[\w+.-]+\.(?:cpp|c|h|hpp)'
    r'|results/functions/'+_HASH+r'\.json|results/headers/(?:owners-'+_HASH+r'|stream-bootstrap)\.json'
    r'|targets/bf2-linux-ia32/build\.json|README\.md|docs/progress/[\w-]+\.(?:md|json|svg)', re.ASCII)
_MESSAGE = 'Reconstruct verified source and update matching evidence'
_OPERATIONS = ('MERGE_HEAD', 'MERGE_AUTOSTASH', 'CHERRY_PICK_HEAD', 'REVERT_HEAD', 'REBASE_HEAD',
               'rebase-merge', 'rebase-apply', 'sequencer', 'BISECT_START', 'BISECT_LOG', 'index.lock')


def _require(condition, reason):
    if not condition:
        raise ReconError('publication: '+reason)


def _git(root, *args, data=b'', index=None, optional=False, network=False):
    # Neither a failed process's argv nor its output belongs in the journal.
    env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
    env.update(GIT_LITERAL_PATHSPECS='1', GIT_NO_REPLACE_OBJECTS='1', GIT_NO_LAZY_FETCH='1',
               GIT_TERMINAL_PROMPT='0', GIT_ASKPASS='false', SSH_ASKPASS='false',
               GIT_SSH_COMMAND='ssh -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=10',
               GIT_OPTIONAL_LOCKS='0')
    if index is not None:
        env['GIT_INDEX_FILE'] = str(index)
    command = ['git', '-c', 'credential.interactive=false', '-c', 'protocol.ext.allow=never', *args]
    try:
        child = subprocess.run(command, env=env, cwd=root, input=data, capture_output=True,
                               timeout=90 if network else 20)
    except (OSError, subprocess.TimeoutExpired):
        raise ReconError('publication: git '+args[0]+' unavailable or timed out') from None
    if optional and child.returncode == 1:
        return b''
    _require(child.returncode == 0, 'git '+args[0]+' failed (exit '+str(child.returncode)+')')
    return child.stdout


def _line(root, *args, **kwargs):
    return _git(root, *args, **kwargs).removesuffix(b'\n').decode('utf-8', 'surrogateescape')


def _state(root, remote, branch):
    _require(isinstance(remote, str) and re.fullmatch(r'[\w][\w.-]*', remote, re.ASCII)
             and isinstance(branch, str) and re.fullmatch(r'[\w][\w./-]*', branch, re.ASCII)
             and branch != 'HEAD', 'invalid remote or branch')
    ref = 'refs/heads/'+branch
    _require(Path(_line(root, 'rev-parse', '--show-toplevel')) == Path(root).resolve(), 'wrong checkout')
    _require(_line(root, 'symbolic-ref', '--no-recurse', '-q', 'HEAD', optional=True) == ref,
             'unexpected branch or detached HEAD')
    directory = Path(_line(root, 'rev-parse', '--absolute-git-dir'))
    _require(not any(os.path.lexists(directory/name) for name in _OPERATIONS)
             and not _git(root, 'ls-files', '--unmerged', '-z'), 'Git operation or conflicts in progress')
    tracking = 'refs/remotes/'+remote+'/'+branch
    _require(_line(root, 'config', '--get-all', 'branch.'+branch+'.remote', optional=True) == remote
             and _line(root, 'config', '--get-all', 'branch.'+branch+'.merge', optional=True) == ref,
             'unexpected tracking remote or branch')
    refs = _line(root, 'for-each-ref', '--format=%(refname)%00%(objectname)%00%(symref)%00%(upstream)',
                 ref, tracking)
    entries = {}
    for line in refs.splitlines():
        name, oid, symref, upstream = line.split('\0')
        _require(not symref and (name != ref or upstream == tracking), 'unexpected symbolic or tracking ref')
        entries[name] = oid
    _require(entries.keys() == {ref, tracking}, 'missing branch or tracking ref')
    _require(_line(root, 'config', '--bool', '--get-all', 'remote.'+remote+'.mirror', optional=True)
             in ('', 'false'), 'mirror remote refused')
    url = _git(root, 'remote', 'get-url', '--all', remote)
    _require(url.count(b'\n') == 1 and url.strip() and
             url == _git(root, 'remote', 'get-url', '--push', '--all', remote),
             'expected one shared fetch and push URL')
    return entries[ref], entries[tracking], directory


def base(root, remote, branch):
    """Local preflight. The advertised tip is queried only during delivery."""
    head, tracking, _ = _state(root, remote, branch)
    _require(head == tracking, 'branch is ahead of or behind its upstream')
    return head


def clean(root, scope):
    """Check a literal publication scope without reporting private file names."""
    _require(not _git(root, 'status', '--porcelain=v1', '--untracked-files=all', '--', *scope),
             'review existing production or dashboard edits before automatic publication')


def _paths(files):
    _require(isinstance(files, dict) and 1 <= len(files) <= 512, 'invalid publication file count')
    for name, expected in files.items():
        _require(isinstance(name, str) and len(name) <= 512 and _PATH.fullmatch(name)
                 and not any(p.startswith('.') for p in name.split('/'))
                 and isinstance(expected, str) and re.fullmatch(_HASH, expected), 'invalid publication path or hash')
    _require(len({name.casefold() for name in files}) == len(files)
             and any(name.startswith('src/') for name in files), 'expected distinct paths and a source change')
    return sorted(files)


def _read(root, name, expected):
    path = root/name
    try:
        _require(path.resolve() == path, 'linked publication input')
        info = path.lstat()
        _require(stat.S_ISREG(info.st_mode) and info.st_nlink == 1 and not info.st_mode & 0o111,
                 'expected a regular non-executable publication input')
        data = path.read_bytes()
    except (OSError, RuntimeError):
        raise ReconError('publication: missing or unreadable input') from None
    _require(sha256(data).hexdigest() == expected, 'changed publication input '+name)
    return data


def _entries(root, names, *, tree=None, index=None):
    if tree is None:
        raw = _git(root, 'ls-files', '--stage', '-z', '--', *names, index=index)
    else:
        raw = _git(root, 'ls-tree', '-r', '-z', tree, '--', *names)
    result = {}
    for line in raw.split(b'\0'):
        if not line:
            continue
        meta, path = line.split(b'\t', 1)
        mode, second, third = meta.split()
        kind, oid = (third, second) if tree is None else (second, third)
        name = os.fsdecode(path)
        _require(mode == b'100644' and kind == (b'0' if tree is None else b'blob')
                 and name in names and name not in result, 'unexpected staged or tracked entry')
        result[name] = oid.decode('ascii')
    return result


def _stage(root, index, blobs):
    rows = b''.join(f'100644 {oid}\t{name}\0'.encode() for name, oid in sorted(blobs.items()))
    _git(root, 'update-index', '-z', '--index-info', data=rows, index=index)
    _require(_entries(root, sorted(blobs), index=index) == blobs, 'private index mismatch')


def _verify(root, parent, tree, files):
    names = _paths(files)
    changed = _git(root, 'diff-tree', '-r', '--no-commit-id', '--no-renames', '--name-only', '-z', parent, tree)
    delta = {os.fsdecode(name) for name in changed.split(b'\0') if name}
    _require(delta <= files.keys() and any(name.startswith('src/') for name in delta),
             'commit changed unrelated files or contained no source change')
    blobs = _entries(root, names, tree=tree)
    _require(blobs.keys() == files.keys(), 'publication cannot delete files')
    for name, oid in blobs.items():
        _require(sha256(_git(root, 'cat-file', 'blob', oid)).hexdigest() == files[name], 'changed staged blob')
    return blobs


def create(root, remote, branch, parent, files):
    """Build an unattached child from verified raw blobs and a private parent index."""
    root = Path(root).resolve()
    names = _paths(files)
    _require(base(root, remote, branch) == parent, 'publication parent changed')
    before = _entries(root, names, tree=parent)
    _require(_entries(root, names) == before, 'selected path already staged')
    try:
        with tempfile.TemporaryDirectory(prefix='publish-') as temp:
            index = Path(temp)/'index'
            _git(root, 'read-tree', parent, index=index)
            blobs = {name: _line(root, 'hash-object', '-w', '--stdin', '--no-filters',
                                 data=_read(root, name, files[name])) for name in names}
            _stage(root, index, blobs)
            tree = _line(root, 'write-tree', index=index)
    except OSError:
        raise ReconError('publication: cannot prepare private index') from None
    _verify(root, parent, tree, files)
    for name in names:
        _read(root, name, files[name])
    _require(base(root, remote, branch) == parent and _entries(root, names) == before,
             'publication parent or selected index entries changed')
    return _line(root, 'commit-tree', tree, '-p', parent, '-m', _MESSAGE)


def _tip(root, remote, ref):
    response = _git(root, 'ls-remote', '--exit-code', '--refs', remote, ref, network=True)
    oid, _, name = response.partition(b'\t')
    _require(name == ref.encode()+b'\n', 'ambiguous remote tip')
    return os.fsdecode(oid)


def _sync(root, directory, names, before, blobs):
    """Hold Git's index lock while changing a copy of only the selected entries."""
    index = directory/'index'
    lock = directory/'index.lock'

    def unrelated():
        selected = {name.encode() for name in names}
        raw = _git(root, 'ls-files', '-z', '--stage', index=lock)
        return [item for item in raw.split(b'\0') if item and item.partition(b'\t')[2] not in selected]

    try:
        output = lock.open('xb')
    except FileExistsError:
        raise ReconError('publication: Git index locked') from None
    installed = False
    try:
        with output, index.open('rb') as source:
            shutil.copyfileobj(source, output)
        current = _entries(root, names, index=lock)
        if current != blobs:
            _require(current == before, 'selected staged entries changed')
            siblings = unrelated()
            _stage(root, lock, blobs)
            _require(unrelated() == siblings, 'unrelated staged entries would change')
            lock.replace(index)
            installed = True
    finally:
        if not installed:
            lock.unlink(missing_ok=True)


def deliver(root, remote, branch, parent, commit, files):
    """Resume after ref attachment, index synchronization or an unacknowledged push."""
    root = Path(root).resolve()
    names = _paths(files)
    _require(all(isinstance(k, str) and _OID.fullmatch(k) for k in (parent, commit)), 'invalid commit identity')
    head, tracking, directory = _state(root, remote, branch)
    _require(head in (parent, commit) and tracking in (parent, commit), 'publication HEAD or upstream changed')
    raw = _git(root, 'cat-file', 'commit', commit)
    header, _, message = raw.partition(b'\n\n')
    _require([line for line in header.splitlines() if line.startswith(b'parent ')] == [b'parent '+parent.encode()]
             and message == (_MESSAGE+'\n').encode(), 'unexpected publication commit or parent')
    before = _entries(root, names, tree=parent)
    blobs = _verify(root, parent, commit, files)
    ref = 'refs/heads/'+branch

    def check(expected, *, pending=False):
        current = _entries(root, names)
        _require(pending and current == before or expected == commit and current == blobs,
                 'selected staged entries changed')
        for name in names:
            _read(root, name, files[name])
        now, upstream, _ = _state(root, remote, branch)
        _require(now == expected and upstream in (parent, commit), 'branch or upstream changed during publication')

    check(head, pending=True)
    _require(_tip(root, remote, ref) in (parent, commit), 'remote branch diverged')
    check(head, pending=True)
    if head == parent:
        _git(root, 'update-ref', '-m', _MESSAGE, ref, commit, parent)
        _require(_line(root, 'symbolic-ref', '--no-recurse', '-q', 'HEAD', optional=True) == ref
                 and _line(root, 'rev-parse', '--verify', 'HEAD') == commit, 'HEAD changed before index update')
    try:
        _sync(root, directory, names, before, blobs)
    except OSError:
        raise ReconError('publication: cannot synchronize Git index') from None
    tip = _tip(root, remote, ref)
    _require(tip in (parent, commit), 'remote branch diverged')
    check(commit)
    if tip == parent:
        _git(root, 'push', '--porcelain', '--no-force', '--no-follow-tags', '--recurse-submodules=no',
             remote, commit+':'+ref, network=True)
        _require(_tip(root, remote, ref) == commit, 'remote commit did not verify')
    check(commit)
    if _line(root, 'rev-parse', '--verify', 'refs/remotes/'+remote+'/'+branch) == parent:
        _git(root, 'update-ref', 'refs/remotes/'+remote+'/'+branch, commit, parent)
    _require(base(root, remote, branch) == commit and _entries(root, names) == blobs,
             'branch or index changed after publication')
