"""Configuration overlay and paths, independent of the current directory."""
import copy
from datetime import date, datetime, timezone
import math
from pathlib import Path
import re
import tomllib


ORIGINAL_CACHES = dict(linux_ia32='cache/originals/ia32', linux_amd64='cache/originals/amd64',
                       windows='cache/originals/windows')


class ReconError(Exception):
    pass


def editor_target(name):
    """Canonical editor paths only. Reference builds and bundled tools stay separate."""
    return re.fullmatch(r'BF2Editor\.exe|(?:BF2Editor|Editor)[A-Za-z0-9]+\.dll|'
                        r'BF2Editor/(?:P4Wrapper|Plugin/[A-Za-z0-9]+)\.dll', name) is not None


def positive_seconds(value, key):
    if type(value) is not int or not 0 < value <= 86400:
        raise ReconError(f'{key}: expected positive integer seconds, at most 86400')
    return value


def merge(base, overlay):
    result = copy.deepcopy(base)
    for key, value in overlay.items():
        if isinstance(value, dict) and isinstance(result.get(key), dict):
            result[key] = merge(result[key], value)
        else:
            result[key] = copy.deepcopy(value)
    return result


def expect(value, kind, key):
    if type(value) is not kind:
        raise ReconError(f"{key}: expected {kind.__name__}")


# The share of the objects judged on a host which this computer judges again, unless judge_hosts sets another.
AUDIT_PERCENT = 3


def judge_hosts(value):
    """The table judge_hosts of recon.local.toml: machines which judge corpus objects beside this computer."""
    expect(value, dict, 'judge_hosts')
    if 'hosts' not in value or set(value) - {'hosts', 'audit_percent'}:
        raise ReconError('judge_hosts: expected hosts and optionally audit_percent')
    share = value.get('audit_percent', AUDIT_PERCENT)
    if type(share) not in (int, float) or not 0 <= share <= 100:
        raise ReconError('judge_hosts.audit_percent: expected a number from 0 to 100')
    if type(value['hosts']) is not list or not value['hosts']:
        raise ReconError('judge_hosts.hosts: expected a list of host tables')
    seen = set()
    for number, host in enumerate(value['hosts']):
        key = f'judge_hosts.hosts[{number}]'
        if type(host) is not dict or set(host) != {'host', 'identity_file', 'root', 'workers'}:
            raise ReconError(key+': expected exactly host, identity_file, root and workers')
        if type(host['host']) is not str or not re.fullmatch(r'[A-Za-z0-9_][\w.-]*@[A-Za-z0-9][A-Za-z0-9.-]*',
                                                             host['host'], re.ASCII):
            raise ReconError(key+'.host: expected user@host')
        for field in ('identity_file', 'root'):
            path = host[field]
            if (type(path) is not str or not re.fullmatch(r'(?:/[a-zA-Z0-9_+.@-]+)+', path)
                    or any(part in ('.', '..') for part in path.split('/'))):
                raise ReconError(f'{key}.{field}: expected a canonical absolute path')
        if type(host['workers']) is not int or not 1 <= host['workers'] <= 16:
            raise ReconError(key+'.workers: expected an integer from 1 to 16')
        if (host['host'], host['root']) in seen:
            raise ReconError(key+': the same host and root twice')
        seen.add((host['host'], host['root']))


class Config:
    def __init__(self, root):
        self.root = Path(root).resolve()
        path = self.root / 'recon.toml'
        source = path
        try:
            with path.open('rb') as stream:
                self.data = tomllib.load(stream)
            # Validate the committed table before the local overlay can hide it.
            for key in ('build_host', 'publication', 'emission', 'sessions', 'judge_hosts'):
                if key in self.data:
                    raise ReconError(f'{key}: set only in recon.local.toml')
            if isinstance(self.data.get('spending'), dict):
                for key in ('provider_managed', 'stop_at', 'cumulative_since', 'lost_at_maximum'):
                    if key in self.data['spending']:
                        raise ReconError(f'spending.{key}: set only in recon.local.toml')
            committed_models = self.data.get('models', {})
            expect(committed_models, dict, 'models')
            for entry in committed_models.values():
                if isinstance(entry, dict) and set(entry) & {'model', 'effort', 'parallel', 'daily_requests'}:
                    raise ReconError('models: model, effort, parallel and daily_requests belong in the local file only')
            self.local = {}
            local = self.root / 'recon.local.toml'
            if local.exists():
                source = local
                with local.open('rb') as stream:
                    self.local = tomllib.load(stream)
                    self.data = merge(self.data, self.local)
        except (OSError, tomllib.TOMLDecodeError) as error:
            raise ReconError(f"configuration {source}: {error}") from error
        self.validate()

    def validate(self):
        if 'build_host' in self.data:
            from .remote import enabled
            enabled(self)
        if 'judge_hosts' in self.data:
            judge_hosts(self.data['judge_hosts'])
        if 'publication' in self.data:
            target = self.data['publication']
            expect(target, dict, 'publication')
            if target != self.local.get('publication'):
                raise ReconError('publication: set only in recon.local.toml')
            if set(target) != {'remote', 'branch'}:
                raise ReconError('publication: expected exactly remote and branch')
            for key, value in target.items():
                expect(value, str, 'publication.'+key)
                parts = value.split('/') if key == 'branch' else [value]
                if (value == 'HEAD' or value.startswith('refs/') or '..' in value
                        or any(not re.fullmatch(r'[A-Za-z0-9_][A-Za-z0-9_.-]*', part)
                               or part.lower().endswith(('.', '.lock')) for part in parts)):
                    raise ReconError(f'publication.{key}: expected a safe short Git name')
        if 'emission' in self.data:
            target = self.data['emission']
            expect(target, dict, 'emission')
            if target != self.local.get('emission'):
                raise ReconError('emission: set only in recon.local.toml')
            if not target or target.keys()-{'repair', 'positions'}:
                raise ReconError('emission: expected repair, positions or both')
            for key, value in target.items():
                expect(value, bool, 'emission.'+key)

        def check_json(value, key):
            if isinstance(value, dict):
                for name, item in value.items():
                    check_json(item, f'{key}.{name}' if key else name)
            elif isinstance(value, list):
                for index, item in enumerate(value):
                    check_json(item, f'{key}[{index}]')
            elif type(value) not in (str, bool, int, float) or (type(value) is float and not math.isfinite(value)):
                raise ReconError(f'{key}: expected a finite JSON-compatible configuration value')
        check_json(self.data, '')
        if 'keys' in self.data:
            raise ReconError('keys: use keys.local.toml, separate from configuration')
        spending = self.data.setdefault('spending', {})
        expect(spending, dict, 'spending')
        if set(spending) - {'daily_limits', 'provider_managed', 'stop_at', 'cumulative_since', 'lost_at_maximum'}:
            raise ReconError('spending: unknown key')
        limits = spending.setdefault('daily_limits', {})
        expect(limits, dict, 'spending.daily_limits')
        from .workers import plain
        for name, limit in limits.items():
            plain(name, 'spending key name')
            if type(limit) not in (int, float) or not math.isfinite(limit) or limit < 0:
                raise ReconError('spending.daily_limits: expected nonnegative finite money limits')
        managed = spending.get('provider_managed', [])
        expect(managed, list, 'spending.provider_managed')
        if managed != self.local.get('spending', {}).get('provider_managed', []):
            raise ReconError('spending.provider_managed: set only in recon.local.toml')
        for name in managed:
            plain(name, 'spending.provider_managed key name')
            if name in limits:
                raise ReconError('spending.provider_managed: key also in spending.daily_limits')
        if len(set(managed)) != len(managed):
            raise ReconError('spending.provider_managed: duplicate key name')
        lost = spending.get('lost_at_maximum', [])
        expect(lost, list, 'spending.lost_at_maximum')
        if lost != self.local.get('spending', {}).get('lost_at_maximum', []):
            raise ReconError('spending.lost_at_maximum: set only in recon.local.toml')
        for name in lost:
            expect(name, str, 'spending.lost_at_maximum')
            if not limits.get(name):
                raise ReconError('spending.lost_at_maximum: expected a positive capped key')
        starts = spending.get('cumulative_since', {})
        expect(starts, dict, 'spending.cumulative_since')
        if starts != self.local.get('spending', {}).get('cumulative_since', {}):
            raise ReconError('spending.cumulative_since: set only in recon.local.toml')
        for name, value in starts.items():
            if limits.get(name, 0) <= 0:
                raise ReconError('spending.cumulative_since: expected a positive capped key')
            expect(value, str, 'spending.cumulative_since')
            try:
                first = date.fromisoformat(value)
            except ValueError:
                raise ReconError('spending.cumulative_since: expected YYYY-MM-DD') from None
            if first.isoformat() != value or first > datetime.now(timezone.utc).date():
                raise ReconError('spending.cumulative_since: expected YYYY-MM-DD by today in UTC')
        stops = spending.get('stop_at', {})
        expect(stops, dict, 'spending.stop_at')
        if stops != self.local.get('spending', {}).get('stop_at', {}):
            raise ReconError('spending.stop_at: set only in recon.local.toml')
        for name, value in stops.items():
            if name not in limits and name not in managed:
                raise ReconError('spending.stop_at: unknown spending key')
            expect(value, str, 'spending.stop_at')
            try:
                stop = datetime.fromisoformat(value)
            except ValueError:
                raise ReconError('spending.stop_at: expected an ISO timestamp') from None
            if stop.tzinfo is None:
                raise ReconError('spending.stop_at: include a time zone offset')
        for section in ('reference', 'originals', 'programs', 'run', 'testing', 'container', 'media'):
            if section in self.data:
                expect(self.data[section], dict, section)
        ref = self.data.setdefault('reference', {})
        for key, default in (('commit', ''), ('path', 'ref')):
            expect(ref.setdefault(key, default), str, 'reference.' + key)
        run = self.data.setdefault('run', {})
        for key, default in (('workers', 4), ('lease_seconds', 120), ('max_attempts', 3),
                             ('tmp_entries', 20000), ('tmp_depth', 64)):
            expect(run.setdefault(key, default), int, 'run.' + key)
            if run[key] < 1:
                raise ReconError(f"run.{key}: must be positive")
        from .workers import MAX_TMP_CLEANUP_DEPTH
        if run['tmp_depth'] > MAX_TMP_CLEANUP_DEPTH:
            raise ReconError(f'run.tmp_depth: must be at most {MAX_TMP_CLEANUP_DEPTH}')
        expect(run.setdefault('gates', 'stop'), str, 'run.gates')
        if run['gates'] not in ('stop', 'continue'):
            raise ReconError('run.gates: expected stop or continue')
        if 'executor' in run:
            raise ReconError('run.executor: removed; configure models and tiers')
        if 'http_only' in run:
            expect(run['http_only'], bool, 'run.http_only')
        expect(run.setdefault('bulk_publish', False), bool, 'run.bulk_publish')
        if run['bulk_publish'] and not self.local.get('publication'):
            raise ReconError('run.bulk_publish: configure publication in recon.local.toml')
        for key, default, minimum in (('bulk_publish_min_exact', 500, 1), ('bulk_publish_max_loss', 0, 0)):
            expect(run.setdefault(key, default), int, 'run.'+key)
            if run[key] < minimum:
                raise ReconError(f'run.{key}: expected at least {minimum}')
        hours = run.setdefault('bulk_publish_hours', 12)
        if type(hours) not in (int, float) or not 0 < hours < float('inf'):
            raise ReconError('run.bulk_publish_hours: expected a positive number of hours')
        # run.bulk_floor_percent is still read and checked so that a local file which sets it stays valid, but the
        # bulk stage no longer uses it: it orders by value, see run.bulk_least_value.
        if 'bulk_least_value' in run and (type(run['bulk_least_value']) not in (int, float)
                                          or not 0 <= run['bulk_least_value'] < float('inf')):
            raise ReconError('run.bulk_least_value: expected a number of at least 0')
        # run.bulk_explore_percent is the share of the places of a round which exploring jobs take while measured
        # jobs compete for them; the places which those leave free go to exploring jobs too, see bulk_work.explorers.
        for key, lower, upper in (('compile_workers', 0, 4), ('parallel_jobs', 1, 12), ('measure_workers', 1, 16),
                                  ('near_match_attempts', 0, 8),
                                  ('bulk_floor_percent', 0, 100), ('bulk_explore_percent', 0, 100),
                                  ('class_jobs', 0, 3), ('class_budget', 0, 10000),
                                  ('dependency_share_percent', 0, 50),
                                  ('random_seed', 0, 2**63-1), ('prompt_experiment_percent', 0, 50)):
            if key in run:
                expect(run[key], int, 'run.' + key)
                if not lower <= run[key] <= upper:
                    raise ReconError(f'run.{key}: expected {lower}..{upper}')
        if run.get('dependency_share_percent') and (
                not run.get('class_jobs')
                or self.local.get('run', {}).get('dependency_share_percent') != run['dependency_share_percent']):
            raise ReconError('run.dependency_share_percent: enable class jobs and set only in recon.local.toml')
        if 'workers_first' in run:
            expect(run['workers_first'], bool, 'run.workers_first')
        if run.get('class_jobs') and (not run.get('http_only') or not run.get('class_budget')
                                      or run['class_jobs'] >= run.get('parallel_jobs', 1)):
            raise ReconError('run.class_jobs: require HTTP, a class budget and spare worker capacity')
        if set(run) - {'workers', 'lease_seconds', 'max_attempts', 'gates', 'tmp_entries', 'tmp_depth',
                       'bulk_floor_percent', 'bulk_least_value', 'bulk_explore_percent',
                       'bulk_publish', 'bulk_publish_min_exact', 'bulk_publish_hours', 'bulk_publish_max_loss',
                       'jobs_per_pass', 'near_match_attempts', 'class_jobs', 'class_budget', 'workers_first', 'dependency_share_percent',
                       'http_only', 'compile_workers', 'parallel_jobs', 'measure_workers', 'random_seed',
                       'prompt_experiment_percent'}:
            raise ReconError('run: unknown key')
        from .chat import DEFAULTS
        chat = self.data.setdefault('chat', {})
        expect(chat, dict, 'chat')
        if set(chat) - set(DEFAULTS):
            raise ReconError('chat: unknown key')
        for key, default in DEFAULTS.items():
            expect(chat.setdefault(key, default), int, 'chat.'+key)
            if not 1 <= chat[key] <= 32*1024*1024:
                raise ReconError(f'chat.{key}: expected byte bound in 1..33554432')
        container = self.data.setdefault('container', {})
        expect(container.setdefault('engine', 'podman'), str, 'container.engine')
        if not container['engine']:
            raise ReconError('container.engine: must name an executable')
        for key, default in (('timeout', 600), ('extract_timeout', 3600)):
            positive_seconds(container.setdefault(key, default), 'container.'+key)
        for key, value in self.data.get('media', {}).items():
            expect(value, str, 'media.' + key)
        for key, value in self.data.get('originals', {}).items():
            expect(value, str, 'originals.' + key)
        inputs = self.data.get('original_setup', {})
        expect(inputs, dict, 'original_setup')
        if inputs.keys() - {'linux', 'windows'}:
            raise ReconError('original_setup: expected linux or windows')
        if 'linux' in inputs:
            from .originals_linux import validate
            validate(inputs['linux'])
        if 'windows' in inputs:
            windows = inputs['windows']
            expect(windows, dict, 'original_setup.windows')
            if (windows.keys() - {'command', 'manifest', 'patch141', 'special_forces'}
                    or windows != self.local.get('original_setup', {}).get('windows')):
                raise ReconError('original_setup.windows: set supported disc options only in recon.local.toml')
            for key, value in windows.items():
                expect(value, bool if key == 'special_forces' else str, 'original_setup.windows.'+key)
        from .extract import validate_sources
        validate_sources(self.data.get('sources', {}))
        for name, program in self.data.get('programs', {}).items():
            if not name or Path(name).name != name or name in ('.', '..'):
                raise ReconError(f'programs.{name}: unsafe program name')
            expect(program, dict, 'programs.' + name)
            if set(program) - {'root', 'file', 'step'}:
                raise ReconError(f'programs.{name}: unknown key')
            if 'step' in program and (type(program['step']) is not int or program['step'] < 1):
                raise ReconError(f'programs.{name}.step: expected positive integer')
            for key in ('root', 'file'):
                if key not in program:
                    raise ReconError(f'programs.{name}.{key}: missing')
                expect(program[key], str, f'programs.{name}.{key}')
            if program['root'] == 'editor' and not editor_target(program['file']):
                raise ReconError(f'programs.{name}: invalid editor target')
        from .workers import validate as validate_workers, worker_interpreter, require_transport, session_folder
        worker_interpreter(self)
        validate_workers(self.data.get('models', {}), self.data.get('tiers', {}), self.local)
        session_folder(self.root, self.local)
        for tier in self.data.get('tiers', {}).values():
            for name in (*tier['models'], *tier.get('sessions', ())):
                require_transport(self, name)
        if 'jobs_per_pass' in run:
            expect(run['jobs_per_pass'], int, 'run.jobs_per_pass')
            # Wider passes exist for the batches which a tier sends. The first entry of a tier decides about them.
            upper = 768 if any(self.data['models'][tier['models'][0]].get('batch')
                              for tier in self.data.get('tiers', {}).values()) else 24
            if not 1 <= run['jobs_per_pass'] <= upper:
                raise ReconError(f'run.jobs_per_pass: expected 1..{upper}')
        from .inventory import validate as validate_inventory
        validate_inventory(self.data.get('inventory', {}))
        from .inventory import name_key
        configured_files = set()
        for name, program in self.data.get('programs', {}).items():
            key = (program['root'], name_key(self.data.get('inventory', {}), program['root'], program['file']))
            if key in configured_files:
                raise ReconError(f'programs.{name}: duplicate configured filename')
            configured_files.add(key)
        testing = self.data.get('testing', {})
        if 'executor' in testing:
            expect(testing['executor'], str, 'testing.executor')
        if 'enabled' in testing:
            expect(testing['enabled'], bool, 'testing.enabled')
        for key in ('sleep',):
            if key in testing and (type(testing[key]) not in (float, int) or testing[key] < 0):
                raise ReconError(f'testing.{key}: expected nonnegative number')
        for key in ('failures', 'jobs'):
            if key in testing:
                expect(testing[key], int, 'testing.' + key)
                if testing[key] < 0:
                    raise ReconError(f'testing.{key}: must be nonnegative')
        for key in ('record',):
            if key in testing:
                expect(testing[key], str, 'testing.' + key)
        for key in ('gate', 'dependencies'):
            if key in testing:
                expect(testing[key], bool, 'testing.' + key)

    def program_order(self):
        programs = self.data.get('programs', {})
        return sorted(programs, key=lambda name: ('step' not in programs[name], programs[name].get('step', 0)))

    def program_groups(self):
        groups = {}
        for name in self.program_order():
            step = self.data['programs'][name].get('step', 'calibration')
            groups.setdefault(str(step), []).append(name)
        return groups

    def path(self, value):
        return (self.root / value).resolve()

    @property
    def reference(self):
        return self.path(self.data['reference']['path'])

    def original_folder(self, root):
        folder = self.data.get('originals', {}).get(root)
        if not folder and root in ORIGINAL_CACHES:
            cache = self.root/ORIGINAL_CACHES[root]
            if cache.is_dir() or cache.is_symlink():
                if cache.resolve() != cache or not cache.is_dir():
                    raise ReconError('unsafe original cache for '+root)
                return cache
        if root == 'editor':
            folder = folder or self.data.get('sources', {}).get('editor', {}).get('output')
            if not folder:
                return None
            path = self.root / folder
            if not path.exists() and not path.is_symlink():
                return None
            return path
        if not folder and root == 'windows':
            folder = self.data.get('sources', {}).get('patch150', {}).get('output')
            if folder and not self.path(folder).is_dir():
                raise ReconError('originals.windows: extracted programs missing; run recon extract patch150')
        return self.path(folder) if folder else None

    def original(self, name):
        programs = self.data.get('programs', {})
        if name not in programs:
            raise ReconError(f'programs.{name}: unknown program')
        program = programs[name]
        folder = self.original_folder(program['root'])
        if program['root'] == 'editor':
            from .extract import directory, hash_output, read_lock
            path = program['file']
            if folder is None:
                raise ReconError('editor programs missing; run recon extract editor')
            lock = read_lock(self.root/'targets/sources/editor.lock')
            if not editor_target(path) or path not in lock:
                raise ReconError(f'programs.{name}: unknown editor target')
            try:
                with directory(folder) as fd:
                    actual = hash_output(fd, path)
            except OSError as error:
                raise ReconError(f'programs.{name}: cannot read editor target; run recon extract editor') from error
            if not actual or (actual[0], actual[2]) != lock[path]:
                raise ReconError(f'programs.{name}: missing or changed editor target; run recon extract editor')
            return folder / path
        if not folder:
            if program['root'] == 'windows':
                raise ReconError('originals.windows: extracted programs missing; run recon extract patch150')
            raise ReconError(f"originals.{program['root']}: missing path for {name}")
        result = folder / program['file']
        if program['root'] in self.data.get('inventory', {}).get('case_insensitive_roots', []):
            matches = sorted(p for p in folder.iterdir() if p.is_file() and
                             p.name.casefold() == program['file'].casefold())
            if len(matches) > 1:
                raise ReconError(f'programs.{name}: case-folded filename collision')
            if matches:
                result = matches[0]
        if not result.is_file():
            raise ReconError(f'programs.{name}: missing input {result}')
        return result
