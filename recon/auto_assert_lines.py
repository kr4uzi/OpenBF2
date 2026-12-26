"""Append original diagnostic line hints to existing marked assertions, never to the ledger."""
from collections import defaultdict
from pathlib import Path
import re
import sqlite3

from match.pe import PE
from . import (auto_serialization, editor_units, extract, serialization_debug_sites as serial,
               source, stream_checks, stream_debug_sites as streams)
from .config import ReconError
from .retail_dispatch import highlow
from .retail_event import Cursor, require


IMAGE = 'BF2_r.exe'
_STREAM = 'src/'+stream_checks.SOURCE
PATHS = frozenset([_STREAM, *auto_serialization.PAIRS])
_ERRORS = (OSError, ValueError, ReconError, KeyError, TypeError, IndexError, sqlite3.Error)
_PARAMETERS = {
    'setFromDataBlock': 'constvoid*data,unsignedintsize', 'updateNetBuffer': '',
    'read': 'void*dest,unsignedintn', 'write': 'constvoid*src,unsignedintn',
    'beginRead': 'void*dest,unsignedintoffset,unsignedintn',
    'beginWrite': 'constvoid*src,unsignedintoffset,unsignedintn',
    'endRead': 'IAsyncResult*result', 'endWrite': 'IAsyncResult*result', 'setMaxSize': 'unsignedintn',
}


def _image(config):
    """Use a pinned extracted image. Never run setup or acquire another coordinator lock."""
    folder = config.original_folder('editor')
    require(folder and folder.resolve() == folder, 'missing or linked diagnostic image folder')
    pin = editor_units.read(config)['bf2-client']['editor']
    size, expected = extract.read_lock(config.root/'targets/sources/editor.lock')[IMAGE]
    require(pin['name'] == IMAGE and pin['sha256'] == expected and 0 < size <= 32 << 20,
            'different diagnostic image')
    data, = editor_units._cached_image(folder, IMAGE, size, expected)
    return PE(data)


def _records(config, paths):
    """Map each reviewed procedure to its assertion sequence and Linux slot."""
    pe = _image(config)
    groups = defaultdict(list)
    if paths & auto_serialization.PAIRS.keys():
        files = {Path(path).name: path for path in auto_serialization.PAIRS}
        for site in serial._sites(Cursor(pe, highlow(pe))):
            path = files[site['file']]
            pair = auto_serialization.PAIRS[path]
            method = site['method']
            index, _ = {'setFromDataBlock': pair.reader, 'updateNetBuffer': pair.writer}[method]
            require(site['kind'] == 3 and site['expression'] == serial.SITES[site['file']][site['line']],
                    'unexpected serialization diagnostic')
            groups[path, method, '33:'+str(index)].append((site['expression'], site['line']))
    if _STREAM in paths:
        # The stream reader ties each guard to its vtable slot or direct allocation helper.
        # Only the reviewed source spellings may substitute for the diagnostic expression.
        for site in streams.verified(config, pe)['sites']:
            method = site['method']
            original = {'setMaxSize': '!mData', 'endRead': 'result != 0',
                        'endWrite': 'result != 0'}.get(method, 'mData && buffer != 0')
            require(site['kind'] == 3 and site['expression'] == original, 'unexpected stream diagnostic')
            groups[_STREAM, method, site['linux_symbol']].append((stream_checks.CHECKS[method], site['line']))
    return groups


def _apply(path, data, groups):
    text = data.decode('utf-8')
    if re.search(r'\\[ \t]*\r?\n|\?\?/|\x00', text):
        return data
    names = source.definitions(text)
    lines = text.splitlines(keepends=True)
    visible = source.masked(text).splitlines()
    if len(visible) != len(lines) or len(lines) != text.count('\n')+int(not text.endswith('\n')):
        return data
    scope = 'dice::hfe::'+('io::' if path == _STREAM else '')+Path(path).stem+'::'
    changed, seen = {}, set()
    for (file, method, symbol), sites in groups.items():
        if file != path:
            continue
        definitions = names.get(scope+method, ())
        if len(definitions) != 1:
            continue
        start, end, params = definitions[0]
        if params != _PARAMETERS[method] or not re.fullmatch(r'33:[1-9]\d*', symbol):
            continue
        slot = 'slot_'+symbol.replace(':', '_')
        opening, closing = '/* recon:'+slot+' */', '/* end:'+slot+' */'
        if (text.count(opening) != 1 or text.count(closing) != 1 or end <= start+1
                or lines[start].strip() != opening+' {' or lines[end-1].strip() != '} '+closing):
            continue
        body = visible[start+1:end-1]
        if any(line.lstrip().startswith('#') for line in body):
            continue
        calls = [i for i in range(start+1, end-1) if re.search(r'\bBF_ASSERT\b', visible[i])]
        if len(calls) != len(sites):
            continue
        proposed = {}
        for pos, (expr, number) in zip(calls, sites):
            statement = 'BF_ASSERT('+expr+');'
            suffix = ' // '+IMAGE+' line '+str(number)
            if (type(number) is not int or not 1 <= number <= 65535 or number in seen
                    or visible[pos].strip() != statement or lines[pos].strip() not in (statement, statement+suffix)):
                return data
            seen.add(number)
            if lines[pos].strip() == statement:
                proposed[pos] = lines[pos].replace(statement, statement+suffix, 1)
        if changed.keys() & proposed.keys():
            return data
        changed.update(proposed)
    return ''.join(changed.get(i, line) for i, line in enumerate(lines)).encode()


def edits(config, files):
    """Return only changed marked sources. Unavailable or inconsistent evidence supplies no edits."""
    paths = {path for path in PATHS & files.keys() if isinstance(files[path], bytes)
             and re.search(rb'(?m)^[ \t]*BF_ASSERT\([^\n]*?\);[ \t]*\r?$', files[path])}
    if not paths or not hasattr(config, 'original_folder'):
        return {}
    try:
        records = _records(config, paths)
        return {p: new for p in paths if (new := _apply(p, files[p], records)) != files[p]}
    except _ERRORS:
        return {}


def annotate(config, path, data):
    return edits(config, {path: data}).get(path, data)
