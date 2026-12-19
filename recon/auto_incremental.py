"""Keep one production build in an applying supervisor, never in the worker cache."""
from copy import deepcopy
from hashlib import sha256
from pathlib import Path
import re

from . import auto_owners as owners, build, comparison, stream_units
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


def _profile(profile):
    # The validated selection names this pass's first candidate, which can
    # differ without changing any compiler inputs of the existing units.
    return digest({k: v for k, v in profile.items() if k != 'unit_name'})


def _directories(paths):
    return {folder for name in paths for folder in Path(name).parents}


def _sensitive(data):
    # Direct reuse cannot recreate a clock reading or a conditional probe
    # for a previously absent file. Treat spliced tokens conservatively.
    code = re.sub(rb'\\[ \t\v\f]*(?:\r\n?|\n)', b'', data)
    return bool(re.search(rb'__DATE__|__TIME__|__TIMESTAMP__|__has_include|##|%:%:|\?\?/', code))


def _unit_order(key):
    return tuple(map(int, key.split(':')))


class ProductionObjects:
    """Only capture output from compile_tree or a verified joint replay in this process."""

    def __init__(self):
        self.rows = {}

    def remember(self, rows, files, desc, profile):
        saved = {}
        for key, row in rows.items():
            data = Path(row['object']).read_bytes()
            owners.require(sha256(data).hexdigest() == row['sha256'] and row['unit'] == key,
                           'changed production object during capture '+key)
            meta = {k: v for k, v in row.items() if k not in ('object', 'log')}
            saved[key] = (deepcopy(meta), data)
        self.files = owners.hashes(files)
        self.description = deepcopy(desc)
        self.profile = _profile(profile)
        self.rows = saved

    def reusable(self, files, desc, profile, *, baseline, force):
        if not self.rows or self.profile != _profile(profile):
            return set()
        current = owners.hashes(files)
        # A baseline from an unrelated installation always starts cold.
        if baseline and (self.description != desc or current != self.files):
            return set()
        added = current.keys()-self.files.keys()
        if added:
            # Even an empty intermediate directory can enable a previously
            # failing include search such as "new/../existing.h".
            if _directories(current) != _directories(self.files) or any(
                    name.lower().endswith(('.gch', '.pch')) for name in added):
                return set()
        names = {Path(p).name.casefold() for p in added}
        sensitive = {name for name, data in files.items() if _sensitive(data)}
        result = set()
        for key in (self.rows.keys() & desc['units'].keys()) - set(force):
            record = desc['units'][key]
            row, _ = self.rows[key]
            option = record.get('option_set', desc['defaults'].get(build.language(record['name'])))
            if (self.description['units'][key] != record or option != row['option_set']
                    or desc['option_sets'].get(option) != profile['spec']
                    or row['identity'] != dict(profile['identity'], options=profile['spec'])):
                continue
            if key != owners.RUNTIME:
                deps = row['dependencies']
                # Include kit names as well as local ones. A new local header
                # can silently take precedence over a previously selected file.
                if names and any(Path(path).name.casefold() in names for path in deps):
                    continue
                used = owners.project(deps)
                if (record['source'] not in used or sensitive & used
                        or any(name not in current or current[name] != self.files.get(name) for name in used)):
                    continue
            result.add(key)
        return result

    def compile(self, config, work, files, desc, profile, *, baseline=False, force=()):
        """Build all misses independently and materialize the complete ordered set."""
        hits = self.reusable(files, desc, profile, baseline=baseline, force=force)
        fresh = desc['units'].keys()-hits
        side = 'baseline' if baseline else 'proposal'
        if observe := getattr(config, 'automatic_phase', None):
            observe(f'production {side}: {len(fresh)} to build, {len(hits)} to reuse')
        if not hits:
            rows = owners.compile_tree(config, work, files, desc, profile, desc['units'])
        else:
            rows = self._assemble(config, work, files, desc, profile, hits, fresh)
        if baseline:
            self.remember(rows, files, desc, profile)
        if observe := getattr(config, 'production_counts', None):
            observe(side, len(fresh), len(hits))
        log('Production', side, 'built', len(fresh), 'reused', len(hits), flush=True)
        return rows

    def _assemble(self, config, work, files, desc, profile, hits, fresh):
        tree = work/'tree'
        if fresh:
            # Also stages every input and verifies the live compiler, original
            # and judge. Never supply a cached object to this invocation.
            rows = owners.compile_tree(config, work, files, desc, profile, fresh)
        else:
            owners.require(file_hash(config.original(owners.PROGRAM)) == profile['program_sha256']
                           and build.judge_hash() == profile['judge_sha256']
                           and build.kit_identity(config, profile['spec']['kit']) == profile['identity'],
                           'changed production compiler, original or judge')
            for name, data in files.items():
                atomic_bytes(build.tree_path(tree, name), data)
            atomic_json(work/'build.json', desc)
            rows = {}
        for key in hits:
            meta, data = self.rows[key]
            row = deepcopy(meta)
            if key == owners.RUNTIME:
                owners.require(row['sha256'] == stream_units.CRT_SHA
                               and desc['units'][key]['input'] == stream_units.runtime_input(config),
                               'changed runtime provider')
            else:
                deps = row['dependencies']
                owners.require(build.dependency_hashes(tree, deps) == deps, 'changed build dependencies '+key)
                row['status'] = 'cached'
            path = work/'reused'/(key.replace(':', '-')+'.o')
            atomic_bytes(path, data)
            owners.require(file_hash(path) == row['sha256'], 'changed reused production object '+key)
            rows[key] = dict(row, object=str(path))
        owners.require(rows.keys() == desc['units'].keys() and comparison.source_inputs(tree) == owners.hashes(files),
                       'changed production population or inputs')
        ordered = {k: rows[k] for k in sorted(rows, key=_unit_order)}
        atomic_json(work/'manifest.json', dict(version=1, program_sha256=profile['program_sha256'],
                                              units=list(ordered.values())))
        return ordered
