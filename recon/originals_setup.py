"""Prepare original inputs from pinned media without changing the reference inventory."""
from hashlib import md5, sha256
import os
from pathlib import Path
import re
import sys
from types import SimpleNamespace

from . import extract, inventory
from .config import ReconError, ORIGINAL_CACHES
from .output import status


GROUPS = {'linux': ('linux_ia32', 'linux_amd64'), 'windows': ('windows',), 'editor': ('editor',)}


def _pins(config, roots):
    pins, optional = {}, set()
    for row in inventory.read_reference(config) or ():
        root = row['root']
        if root not in roots:
            continue
        name = row['file']
        if (extract.safe_path(name) != name or root != 'editor' and '/' in name
                or not re.fullmatch('[0-9a-f]{64}', row['sha256'])
                or not 0 < int(row['size']) <= inventory.MAX_BINARY_SIZE):
            raise ReconError('invalid original inventory pin')
        if (root, name) in pins:
            raise ReconError('duplicate original inventory pin')
        pins[root, name] = int(row['size']), row['sha256']
        # Editions differ in supporting DLLs. As in inventory checks, only
        # reconstruction and calibration inputs must match across editions.
        if root == 'windows' and row.get('class') == 'library':
            optional.add((root, name))
    for root in roots:
        files = [file for key, file in pins if key == root]
        if not files:
            raise ReconError('no pinned inventory for '+root)
        extract.check_destinations(files)
        expected = {inventory.name_key(config.data.get('inventory', {}), root, n) for n in files
                    if (root, n) not in optional}
        for spec in config.data.get('programs', {}).values():
            if spec['root'] == root and inventory.name_key(config.data.get('inventory', {}), root, spec['file']) not in expected:
                raise ReconError('missing inventory pin for '+spec['file'])
    return pins, optional


def _dest(config, root):
    # Paths selected by the user are strictly read-only. Only managed cache
    # directories can receive files from the installer or a second source.
    override = config.data.get('originals', {}).get(root)
    managed = config.root/ORIGINAL_CACHES[root]
    return Path(os.path.abspath(config.root/override)) if override else managed


def _inspect(config, roots, pins, optional):
    missing, different = [], 0
    for root in roots:
        dest = _dest(config, root)
        names = [file for key, file in pins if key == root]
        if not dest.exists() and not dest.is_symlink():
            missing.extend((root, file) for file in names)
            continue
        with extract.directory(dest) as fd:
            table = {}
            for actual in os.listdir(fd):
                key = inventory.name_key(config.data.get('inventory', {}), root, actual)
                table.setdefault(key, []).append(actual)
            for name in names:
                found = table.get(inventory.name_key(config.data.get('inventory', {}), root, name), [])
                if len(found) > 1:
                    raise ReconError('ambiguous original '+root+'/'+name)
                if not found:
                    missing.append((root, name))
                    continue
                size, sha = pins[root, name]
                if (os.stat(found[0], dir_fd=fd, follow_symlinks=False).st_size != size
                        or extract.hash_output(fd, found[0])[2] != sha):
                    if (root, name) in optional:
                        different += 1
                        continue
                    raise ReconError('changed original '+root+'/'+name+' (left untouched)')
    return missing, different


def _require_complete(missing, hint):
    if missing:
        names = ', '.join(root+'/'+name for root, name in missing)
        raise ReconError('missing '+names+'. '+hint)


def _windows(config, offline):
    from . import originals_windows
    spec = config.data.get('original_setup', {}).get('windows', {})
    media = config.data.get('media', {})
    folder = media.get('bf2_install')
    patch = config.data.get('sources', {}).get('patch150', {}).get('path')
    # Empty paths in the example do not opt into a build. A legacy disc path
    # alone should still allow discovery of an already patched installation.
    if (spec.get('patch141') or spec.keys() - {'patch141'}
            or (media.get('bf2_disc') and patch and not folder)):
        from . import originals_disc
        return originals_disc.acquire(config, spec, offline=offline)
    return originals_windows.acquire(config, installed=config.root/folder if folder else None)


def _retail(config, group, check, offline):
    roots = GROUPS[group]
    pins, optional = _pins(config, roots)
    missing, different = _inspect(config, roots, pins, optional)
    needed = [key for key in missing if key not in optional]
    if not needed:
        return len(pins)-len(missing)-different, 0, len(missing)+different
    if check:
        _require_complete(needed, 'Run setup --only originals --name '+group)
    external = [key for key in needed if _dest(config, key[0]) != config.root/ORIGINAL_CACHES[key[0]]]
    _require_complete(external, 'Explicit originals folders are read-only. Supply complete folders or clear the overrides.')
    if group == 'linux':
        from . import originals_linux
        spec = config.data.get('original_setup', {}).get('linux')
        if not spec:
            raise ReconError('original_setup.linux is not configured')
        data = originals_linux.acquire(config, spec, download=not offline)
    else:
        data = _windows(config, offline)
    hint = ('Set media.bf2_install to a patched installation or configure the disc and required patches.'
            if group == 'windows' else 'Check the pinned Linux installer and the reference inventory.')
    _require_complete([key for key in needed if key not in data], hint)
    selected = [key for key in missing if key in data]
    # Check the entire selection before publishing even the first file.
    for key in selected:
        payload = data[key]
        if (len(payload), sha256(payload).hexdigest()) != pins[key]:
            raise ReconError('wrong original bytes for '+'/'.join(key))
    for root, name in selected:
        payload = data[root, name]
        with extract.directory(_dest(config, root), create=True) as fd:
            if extract.hash_output(fd, name) is not None:
                raise ReconError('original appeared during setup: '+name)
            entry = SimpleNamespace(size=len(payload), md5=md5(payload).hexdigest())
            extract.publish(fd, name, [payload], entry)
    remaining, different = _inspect(config, roots, pins, optional)
    _require_complete([key for key in remaining if key not in optional], 'Incomplete cache after publication.')
    return len(pins)-len(remaining)-different, len(selected), len(remaining)+different


def _editor(config, check):
    pins, _ = _pins(config, GROUPS['editor'])
    locked = extract.read_lock(config.root/'targets/sources/editor.lock')
    if not locked or any(locked.get(name) != pin for (_, name), pin in pins.items()):
        raise ReconError('editor lock and inventory disagree')
    folder = config.data.get('originals', {}).get('editor')
    source = config.data.get('sources', {}).get('editor', {})
    if not (folder or source.get('output')):
        raise ReconError('sources.editor.output is not configured')
    dest = config.root/(folder or source['output'])
    missing = []
    if not dest.exists() and not dest.is_symlink():
        missing = list(locked)
    else:
        with extract.directory(dest) as fd:
            for name, expected in locked.items():
                try:
                    got = extract.hash_output(fd, name)
                except FileNotFoundError:
                    got = None
                if not got:
                    missing.append(name)
                elif (got[0], got[2]) != expected:
                    raise ReconError('changed editor input '+name+' (left untouched)')
    if missing:
        if check or folder or not source.get('path'):
            raise ReconError(f'{len(missing)} editor files missing, including {missing[0]}. '
                             'Supply the complete editor folder or set sources.editor.path.')
        extract.run(config, 'editor')
        extract.run(config, 'editor', check=True)
    return len(locked), len(missing), 0


def run(config, *, name=None, check=False, offline=False):
    """Report each source independently so an absent disc cannot hide a missing installer."""
    if name is not None and name not in GROUPS:
        raise ReconError('expected --name linux, windows or editor')
    failures = 0
    for group in ([name] if name else GROUPS):
        try:
            verified, added, skipped = (_editor(config, check) if group == 'editor' else
                                        _retail(config, group, check, offline))
        except (OSError, ReconError, ValueError) as error:
            status(group, str(error), file=sys.stderr)
            failures += 1
        else:
            status(group, verified, 'verified,', added, 'added')
            if skipped:
                status(group, skipped, 'optional library files missing or different')
    return int(bool(failures))
