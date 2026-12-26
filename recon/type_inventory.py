"""Read unverified header hints from an existing local Git object database."""
from contextlib import contextmanager
import hashlib
import os
import posixpath
import re
import subprocess

from . import programs
from .source import MASK


SUFFIXES = ('.h', '.hh', '.hpp', '.hxx', '.inc', '.inl', '.ipp', '.tcc', '.tpp')
MAX_TREE = 16 << 20
MAX_HEADERS = 20000
MAX_HEADER = 4 << 20
MAX_TOTAL = 64 << 20


def _safe(path):
    return (isinstance(path, str) and len(path) <= 4096 and
            not re.search(r'[\x00-\x1f\x7f:\\]', path) and
            all(p.casefold() not in ('', '.', '..', '.git') for p in path.split('/')))


@contextmanager
def _git(config, *args):
    # Suppress lazy promisor fetches and prohibit every transport on older Git.
    env = dict(os.environ, GIT_NO_LAZY_FETCH='1', GIT_ALLOW_PROTOCOL='', GIT_TERMINAL_PROMPT='0')
    cmd = [programs.path('git'), '--no-replace-objects', '-C', str(config.root), *args]
    with subprocess.Popen(cmd, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.DEVNULL) as proc:
        try:
            yield proc
            proc.stdin.close()
            if proc.wait():
                raise ValueError('missing or invalid local reference object')
        finally:
            if proc.poll() is None:
                proc.kill()


def headers(config, prefix='Code/BF2', *, sources=()):
    """Read headers plus only the explicitly requested translation units."""
    sources = tuple(sources)
    if any(not _safe(p) or not p.endswith('.cpp') for p in sources):
        raise ValueError('invalid additional reference source')
    revision = config.data.get('reference', {}).get('commit')
    if not isinstance(revision, str) or not re.fullmatch('[0-9a-f]{40}(?:[0-9a-f]{24})?', revision):
        raise ValueError('expected a full reference commit ID')
    if not _safe(prefix):
        raise ValueError('unsafe reference prefix')
    with _git(config, 'cat-file', '-t', revision) as git:
        if git.stdout.read(32) != b'commit\n':
            raise ValueError('reference commit not available locally')
    with _git(config, 'ls-tree', '-rz', revision+':'+prefix) as git:
        tree = git.stdout.read(MAX_TREE+1)
        if len(tree) > MAX_TREE:
            raise ValueError('reference tree too large')
    objects = {}
    for row in tree.split(b'\0'):
        if not row:
            continue
        meta, name = row.split(b'\t', 1)
        mode, kind, oid = meta.split()
        if mode not in (b'100644', b'100755') or kind != b'blob':
            continue
        path = name.decode()
        if not path.lower().endswith(SUFFIXES) and path not in sources:
            continue
        if not _safe(path) or path in objects:
            raise ValueError('invalid reference header path')
        objects[path] = oid
        if len(objects) > MAX_HEADERS:
            raise ValueError('too many reference headers')
    if set(sources)-objects.keys():
        raise ValueError('missing regular reference source')
    if not objects:
        raise ValueError('no reference headers in '+prefix)
    files = {}
    total = 0
    with _git(config, 'cat-file', '--batch') as git:
        for path, oid in sorted(objects.items()):
            git.stdin.write(oid+b'\n')
            git.stdin.flush()
            fields = git.stdout.readline(128).split()
            if len(fields) != 3 or fields[:2] != [oid, b'blob'] or not fields[2].isdigit():
                raise ValueError('missing local reference blob '+path)
            size = int(fields[2])
            total += size
            if size > MAX_HEADER or total > MAX_TOTAL:
                raise ValueError('reference header size limit exceeded at '+path)
            data = git.stdout.read(size)
            if len(data) != size or git.stdout.read(1) != b'\n':
                raise ValueError('short reference blob '+path)
            hash_object = hashlib.sha1 if len(revision) == 40 else hashlib.sha256
            if hash_object(b'blob '+fields[2]+b'\0'+data).hexdigest().encode() != oid:
                raise ValueError('reference blob digest mismatch '+path)
            files[path] = data
    return revision, files


def _directives(data):
    # Keep both arms of conditionals. Never expand macros or consult host include paths.
    text = re.sub(r'\\\r?\n', '', data.decode('utf-8-sig', errors='replace'))
    def comments(match):
        token = match.group()
        return ' '+'\n'*token.count('\n') if token.startswith('/') else token
    text = MASK.sub(comments, text)
    for directive in re.finditer(r'^[ \t]*#[ \t]*include\b(.*)$', text, re.M):
        yield directive[1].strip()


def graph(files):
    """Literal includes under the project root. Keep ambiguous spellings unresolved."""
    result = dict(edges={}, unresolved={}, external={}, sha256={})
    for path, data in sorted(files.items()):
        if not _safe(path):
            raise ValueError('invalid header path')
        edges, unresolved, external = set(), set(), set()
        for directive in _directives(data):
            include = re.fullmatch(r'"([^"]+)"|<([^>]+)>', directive)
            if not include:
                unresolved.add(directive)
                continue
            name = (include[1] or include[2]).replace('\\', '/')
            candidates = {posixpath.normpath(name)}
            if include[1]:
                candidates.add(posixpath.normpath(posixpath.join(posixpath.dirname(path), name)))
            found = candidates.intersection(files)
            if len(found) == 1:
                edges.update(found)
            elif include[2] and not found and _safe(name):
                external.add(name)
            else:
                unresolved.add(name)
        result['edges'][path] = sorted(edges)
        result['unresolved'][path] = sorted(unresolved)
        result['external'][path] = sorted(external)
        result['sha256'][path] = hashlib.sha256(data).hexdigest()
    return result


def closure(graph, paths):
    """Return the reachable project paths, including roots, even in cyclic graphs."""
    todo = [paths] if isinstance(paths, str) else list(paths)
    seen = set()
    while todo:
        path = todo.pop()
        if path in seen:
            continue
        if path not in graph['edges']:
            raise ValueError('unknown header '+path)
        seen.add(path)
        todo.extend(graph['edges'][path])
    return sorted(seen)
