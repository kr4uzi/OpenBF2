"""Compare the editor's _r images with their registered retail counterparts in memory."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import tomllib

from . import extract, inventory
from .config import Config, ReconError
from .media import open_regular
from .util import atomic_json, digest, dumps


_REPORT = 'targets/editor-units.json'
_PATH = re.compile(rb'code[\\/]bf2[\\/]([a-z0-9_ .+()~\\/-]{1,512}\.(?:cpp|c))\0', re.I)
_HASH = re.compile('[0-9a-f]{64}')
_LIMIT = 32 << 20


def _require(value, reason='invalid evidence'):
    if not value:
        raise ReconError('editor units: '+reason)


def _paths(data):
    """Only literal project-relative suffixes, never inferred object identities."""
    names = set()
    for match in _PATH.finditer(data):
        if match.start() and data[match.start()-1] not in b'/\\\0':
            continue
        path = match[1].lower().replace(b'\\', b'/')
        if all(p not in (b'', b'.', b'..') for p in path.split(b'/')):
            names.add(path)
    return names


def _metadata(data, settings, kind):
    meta = inventory.metadata(data)
    _require(meta['format'] == 'PE' and meta['bits'] == 32 and meta['machine'] == 332
             and meta['kind'] == kind and meta['rich'], 'expected an ia32 image with a Rich header')
    def count(language):
        ids = inventory.tool_ids(settings, language)
        return sum(r['count'] for r in meta['rich'] if r['tool_id'] in ids)
    c, cpp = count('c'), count('cpp')
    _require(c+cpp > 0, 'unrecognized compiler object totals')
    paths = _paths(data)
    return dict(sha256=sha256(data).hexdigest(), c_objects=c, cpp_objects=cpp,
                objects=c+cpp, paths=len(paths)), paths


def _mapping(config):
    # Public identities and tool IDs come from the checked files, independent
    # of any local directory overrides used to locate the private binaries.
    settings = tomllib.loads((config.root/'recon.toml').read_text(encoding='utf-8'))
    by_name = {}
    for row in inventory.read_reference(config) or []:
        if row['root'] == 'windows' and row['class'] == 'reconstruct':
            key = row['file'].lower()
            _require(key not in by_name, 'duplicate inventory name')
            by_name[key] = row
    pairs = {}
    for key, spec in settings['programs'].items():
        if spec['root'] != 'windows' or 'step' not in spec:
            continue
        name = spec['file'].lower()
        if name not in by_name:
            continue
        stem, ext = name.rsplit('.', 1)
        editor = stem+'_r.'+ext
        _require(editor not in pairs, 'duplicate retail name')
        pairs[editor] = key, by_name[name]
    return settings, pairs


def _retail(config, key, row, settings):
    directory = (config.data['originals'].get('windows') or
                 config.data['sources'].get('patch150', {}).get('output'))
    if not directory or not config.path(directory).is_dir():
        return None, None
    if not any(p.name.lower() == row['file'].lower() for p in config.path(directory).iterdir()):
        return None, None
    path = config.original(key)
    _require(path.stat().st_size == int(row['size']) <= _LIMIT, 'wrong retail size for '+key)
    data = inventory.read_binary(path)
    _require(data and sha256(data).hexdigest() == row['sha256'], 'wrong retail digest for '+key)
    result, paths = _metadata(data, settings, row['kind'])
    _require(result['objects'] == int(row['c_cpp_objects']), 'wrong retail object count for '+key)
    return result, paths


def collect(config, installer):
    settings, pairs = _mapping(config)
    spec = settings['sources']['editor']
    programs = {}
    path = Path(installer)
    with open_regular(path.parent, path.name) as stream:
        image = extract.View(stream)
        stamp = extract.source_stamp(stream, path)
        _require(image.size == spec['size'], 'installer size mismatch')
        h = sha256()
        for block in image.chunks():
            h.update(block)
        _require(h.hexdigest() == spec['sha256'], 'installer SHA-256 mismatch')
        cab = extract.READERS[spec['kind']](image)
        budget = 64 << 20
        for index, entry in enumerate(cab.files):
            name = entry.path.lower()
            if entry.groups != ['Editor Root'] or name not in pairs:
                continue
            key, row = pairs[name]
            _require(key not in programs, 'duplicate editor counterpart for '+key)
            _require(0 < entry.size <= min(_LIMIT, budget), 'oversized editor image')
            budget -= entry.size
            # Exhaust the generator to run Cabinet's length and MD5 checks.
            editor, hints = _metadata(b''.join(cab.extract(index)), settings['inventory'], row['kind'])
            retail, paths = _retail(config, key, row, settings['inventory'])
            programs[key] = dict(editor=dict(editor, name=entry.path), retail=retail,
                                 shared_paths=len(hints & paths) if paths is not None else None,
                                 editor_only_paths=len(hints - paths) if paths is not None else None,
                                 retail_only_paths=len(paths - hints) if paths is not None else None,
                                 unresolved_objects=editor['objects'])
        _require(extract.source_stamp(stream, path) == stamp, 'installer changed during reading')
    _require(programs, 'no matching editor programs')
    result = dict(version=1, installer_sha256=spec['sha256'], programs=programs)
    return dict(result, checksum=digest(result))


def _counts(image, *, editor=False):
    names = {'sha256', 'objects', 'c_objects', 'cpp_objects', 'paths'}
    _require(set(image) == (names | {'name'} if editor else names) and _HASH.fullmatch(image['sha256']))
    _require(all(type(image[k]) is int and 0 <= image[k] <= _LIMIT for k in names-{'sha256'}))
    _require(image['objects'] == image['c_objects']+image['cpp_objects'] > 0)


def read(config):
    """Check the aggregate report for offline display without any original images."""
    path = config.root/_REPORT
    if not path.exists():
        return {}
    try:
        _require(path.resolve() == path and path.stat().st_size < 1 << 20)
        data = path.read_bytes()
        doc = json.loads(data)
        _require(data == dumps(doc).encode() and doc.pop('checksum') == digest(doc))
        settings, pairs = _mapping(config)
        _require(set(doc) == {'version', 'installer_sha256', 'programs'} and doc['version'] == 1
                 and doc['installer_sha256'] == settings['sources']['editor']['sha256']
                 and isinstance(doc['programs'], dict) and doc['programs'])
        for key, record in doc['programs'].items():
            overlaps = ('shared_paths', 'editor_only_paths', 'retail_only_paths')
            _require(set(record) == {'editor', 'retail', 'unresolved_objects', *overlaps})
            editor, retail = record['editor'], record['retail']
            _counts(editor, editor=True)
            expected, row = pairs[editor['name'].lower()]
            _require(key == expected and record['unresolved_objects'] == editor['objects']
                     and type(record['unresolved_objects']) is int)
            if retail is None:
                _require(all(record[n] is None for n in overlaps))
                continue
            _counts(retail)
            _require(retail['sha256'] == row['sha256'] and retail['objects'] == int(row['c_cpp_objects']))
            _require(all(type(record[n]) is int and record[n] >= 0 for n in overlaps))
            _require(record['shared_paths']+record['retail_only_paths'] == retail['paths']
                     and record['shared_paths']+record['editor_only_paths'] == editor['paths'])
        return doc['programs']
    except (AttributeError, KeyError, TypeError, ValueError, OSError) as error:
        raise ReconError('editor units: invalid report') from error


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path.cwd())
    parser.add_argument('--installer', type=Path, required=True)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    try:
        config = Config(args.root)
        result = collect(config, args.installer)
        path = config.root/_REPORT
        _require(path.resolve() == path, 'linked report')
        if args.check:
            _require(read(config) == result['programs'], 'checked report differs from measured inputs')
        else:
            atomic_json(path, result)
        print('Checked' if args.check else 'Wrote', _REPORT, 'for', len(result['programs']), 'editor images')
    except (OSError, ValueError, ReconError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
