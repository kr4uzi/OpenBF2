"""One searchable comment per static peer. Never read generated notes as evidence."""
from functools import lru_cache
import json
from pathlib import Path
import re
import sqlite3

from match import Unusable
from . import auto_plan, auto_similarity_scan, disasm, headers, source
from .config import Config, ReconError
from .util import atomic_bytes


PATH = 'state/auto-similarity/'+auto_plan.PROGRAM+'.cpp'
_ERRORS = (OSError, sqlite3.Error, ReconError, ValueError, TypeError, LookupError, AttributeError, Unusable)
_ID = re.compile(r'[1-9]\d*:[1-9]\d*', re.ASCII)
_SIGNATURE = re.compile(r'[a-zA-Z0-9_: ,*&.()\[\]<>]{1,180}')
_PATH = re.compile(r'src/(?:[A-Za-z0-9_.-]+/)*[A-Za-z0-9_.-]+\.cpp')
_ASSERT = re.compile(r'\b(?:BF_ASSERT\w*|assert|Debug|__LINE__|__FILE__)\b|\bline [0-9]+|#')


def _tag(sid, row, paths, *, full=False):
    target, peer, label, common, total = row
    if (not _ID.fullmatch(sid) or not _ID.fullmatch(peer) or sid == peer
            or not _SIGNATURE.fullmatch(target) or not _SIGNATURE.fullmatch(label)
            or not (type(common) is type(total) is int and 4 <= common <= total <= 1024)):
        return ''
    path = paths.get(peer, '')
    location = ' '+path if _PATH.fullmatch(path) and '..' not in path else ''
    origin = sid+' '+target if full else sid
    return f'/* RECON_SIMILAR {origin} -> {peer} {label}{location} [{common}/{total}] */'


def _paths(desc):
    return {sid: row['source'] for row in desc['units'].values() if row.get('kind') == 'source'
            for sid in row.get('bodies', {})}


def _stamp(config):
    program = auto_plan.PROGRAM
    manifest = disasm.index_path(config, program)
    if not manifest.is_file():
        return
    data = manifest.read_bytes()
    relative = Path(json.loads(data)['database'])
    if relative.is_absolute() or '..' in relative.parts or relative.parts[:2] != ('cache', 'disasm'):
        raise ReconError('unsafe similarity listing path')

    def identity(path):
        stat = path.stat()
        return path, stat.st_dev, stat.st_ino, stat.st_size, stat.st_mtime_ns, stat.st_ctime_ns
    return data, identity(config.original(program)), identity(config.root/relative)


@lru_cache(maxsize=1)
def _load(root, stamp):
    config = Config(root)
    rows = auto_similarity_scan.scan(config)
    if _stamp(config) != stamp:
        raise ReconError('changed original or index during similarity scan')
    return rows


def _index(config):
    stamp = _stamp(config)
    if stamp is None:
        raise ReconError('missing Linux instruction index')
    return _load(config.root, stamp)


def report(config):
    """Refresh a private search file. It has no role in the compiler input or progress ledger."""
    rows = _index(config)
    path = headers._path(config.root, PATH)
    mapping = headers._path(config.root, 'targets/'+auto_plan.PROGRAM+'/build.json')
    paths = _paths(json.loads(mapping.read_bytes())) if mapping.is_file() else {}
    lines = ['// Linux IA-32 instruction similarities. Counts show shared windows over the union.',
             '// These comments suggest related methods. Check the target instructions independently.']
    for sid, row in sorted(rows.items()):
        if note := _tag(sid, row, paths, full=True):
            lines.append(note)
    data = ('\n'.join(lines)+'\n').encode()
    if not path.is_file() or path.read_bytes() != data:
        atomic_bytes(path, data)
    return dict(program=auto_plan.PROGRAM, methods=len(lines)-2, path=PATH)


def annotate(data, slots, rows, paths):
    """Insert a block comment outside each marked body without shifting a source line."""
    text = data.decode()
    markers = {m[0] for m in source.MASK.finditer(text) if m[0].startswith(('/* recon:', '/* end:'))}
    lines = text.splitlines(keepends=True)
    definitions = source.definitions(text)
    for sid, slot in slots.items():
        if sid not in rows or slot != 'slot_'+sid.replace(':', '_'):
            continue
        token, end = '/* recon:'+slot+' */', '/* end:'+slot+' */'
        if (token not in markers or end not in markers or text.count(token) != 1 or text.count(end) != 1
                or '/* RECON_SIMILAR '+sid+' ' in text):
            continue
        # A slot alone cannot identify a declaration. Re-bind the qualified
        # name and both ends of this definition before touching the source.
        owner = rows[sid][0].partition('(')[0]
        spans = [(first-1, last-1) for first, last, _ in definitions.get(owner, ())
                 if first < last and token in lines[first] and end in lines[last-1]]
        if len(spans) != 1:
            continue
        first, _ = spans[0]
        if (_ASSERT.search(lines[first]) or '/*' in lines[first] or '//' in lines[first]
                or first and lines[first-1].rstrip().endswith('\\')):
            continue
        if note := _tag(sid, rows[sid], paths):
            # Prefer an existing blank line. Otherwise prefix the signature.
            # Leave every slot, declaration suffix and assertion line intact.
            if first and not lines[first-1].strip() and not (
                    first > 1 and lines[first-2].rstrip().endswith('\\')):
                lines[first-1] = note+lines[first-1]
            else:
                lines[first] = note+' '+lines[first]
    return ''.join(lines).encode()


def stage(config, files, desc):
    """Propose notes only as part of a joint comparison, never during a standalone scan."""
    try:
        rows = _index(config)
        paths = _paths(desc)
        changes = {}
        for record in desc['units'].values():
            path = record.get('source')
            if record.get('kind') == 'source' and path in files and record.get('bodies'):
                revised = annotate(files[path], record['bodies'], rows, paths)
                if revised != files[path]:
                    changes[path] = revised
        return files | changes if changes else files
    except _ERRORS:
        return files


def refresh(config):
    """Update the local search file on supervised passes, outside recovery."""
    try:
        report(config)
    except _ERRORS:
        # Optional evidence cannot interrupt compiler comparisons.
        return


def hint(unit, available):
    """A static peer can be useful before either method has a verified body."""
    try:
        if unit.program != auto_plan.PROGRAM or available < 140:
            return ''
        sid = unit.item['symbol']
        row = _index(unit.config).get(sid)
        if row and row[0] == unit.item['prototype'] and (tag := _tag(sid, row, {})):
            text = ('## Related original method\n'+tag+'\n'
                    'The count measures shared instruction sequences. Check behavior against this target.\n')
            if len(text.encode()) <= available:
                return text
    except _ERRORS:
        pass
    return ''
