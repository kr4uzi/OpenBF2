"""Build one body in its original source position, isolated from the live checkout."""
from hashlib import sha256
import json
from pathlib import Path
import re
import tempfile
from types import SimpleNamespace

from match import ELF

from . import assessment, build, disasm, packets, profiles
from .config import ReconError
from .source import MASK, masked
from .util import atomic_json, file_hash


_RUNTIME_UNIT = '33:34'
# BoneManager, CollisionMeshTemplate and Mat3 also reference the linked
# handle. The matcher still has to verify the provider and each relocation.
_EXTRA_RUNTIME_UNITS = frozenset(('33:3176', '33:3739', '33:3809'))


def _runtime(config, original, profile, unit, desc):
    """Limit the provider to file records with observed handle references."""
    row = desc['units'].get(_RUNTIME_UNIT)
    from . import stream_units
    registered = desc['units'].get(unit, {}).get('runtime')
    if registered is not None and (registered != _RUNTIME_UNIT or not row or row['kind'] != 'library'
                                   or profile['program'] != stream_units.PROGRAM):
        raise ReconError('unrecognized startup provider')
    if not row or row['kind'] != 'library':
        return None
    if (profile['program'] != stream_units.PROGRAM
            or not registered and unit not in stream_units.TARGETS and unit not in _EXTRA_RUNTIME_UNITS):
        return None

    def spec(record):
        name = record.get('option_set', desc['defaults'].get(build.language(record['name'])))
        return desc['option_sets'].get(name, {})

    kit = stream_units.KIT
    if 'runtime_spec' in profile and (profile['status'] != 'candidate' or unit not in _EXTRA_RUNTIME_UNITS):
        raise ReconError('separate runtime settings require a candidate unit experiment')
    try:
        if (row['name'] != 'crtstuff.c' or row['source'] or row.get('member')
                or row.get('input') != stream_units.runtime_input(config)
                or spec(row) != profile.get('runtime_spec', profile['spec'])
                or profile['kit'] != kit or spec(desc['units'][unit]) != profile['spec']):
            raise ReconError('inconsistent stream runtime or profile mapping')
        index, obj = stream_units.runtime_object(config, original)
        record = original.file_record(index)
        if (build.record_key(record) != _RUNTIME_UNIT or record.name != row['name']
                or sha256(obj.data).hexdigest() != stream_units.CRT_SHA):
            raise ReconError('unexpected stream runtime record or digest')
    except (OSError, ValueError, KeyError) as error:
        raise ReconError('stream runtime unavailable: '+str(error)) from error
    return index, obj


class CompileError(ReconError):
    """The submitted translation unit failed to compile."""


def style(text, *, header=False):
    # No line splicing, trigraphs, digraphs or token pasting across this boundary.
    text = text.replace('\r\n', '\n')
    if (re.search(r'[\x00-\x08\x0b-\x1f]|\\[ \t]*\n|\?\?[=/(\x27)<!>\-]', text)
            or '/* recon:' in text or '/* end:' in text):
        raise ReconError('unsupported line splice, trigraph or reserved source marker')
    code = masked(text)
    if re.search(r'\b(?:_*asm_*|__attribute__?|__declspec|_Pragma|__pragma|__builtin_\w+|'
                 r'__GNUC__|__clang__|_MSC_VER)\b|%:|<%|%>|##|/\*|["\x27]', code):
        raise ReconError('unsupported directive, assembly, compiler extension or unterminated literal')
    if header:
        # The owner can submit ordinary guarded headers. Do not allow replacement macros.
        code = re.sub(r'(?m)^[ \t]*#[ \t]*include[ \t]+(?:<[^>\n]+>)?[ \t]*$', '', code)
        guard = re.fullmatch(r'\s*#\s*ifndef[ \t]+([A-Za-z]\w*)\s*\n\s*#\s*define[ \t]+\1[ \t]*\n'
                             r'(.*)\n\s*#\s*endif\s*', code, re.S)
        if guard:
            code = guard[2]
    if '#' in code:
        raise ReconError('preprocessor changes require separate review')


def body_bytes(data):
    text = data.decode('utf-8').strip(' \t\r\n')
    style(text)
    code = masked(text)
    if not code.startswith('{') or not code.endswith('}'):
        raise ReconError('submit just one function body including braces')
    depth = 0
    for index, char in enumerate(code):
        depth += (char == '{') - (char == '}')
        if depth <= 0 and index != len(code)-1:
            raise ReconError('extra text outside function body')
    if depth:
        raise ReconError('unbalanced function body')
    return text.encode()


def source_inputs(root):
    files = {}
    for folder in ('src', 'include', 'third_party'):
        base = root/folder
        if base.is_symlink():
            raise ReconError('linked source directory')
        for path in base.rglob('*'):
            if path.is_symlink() or not (path.is_file() or path.is_dir()):
                raise ReconError('only regular files and directories in source snapshot')
            if path.is_file():
                files[path.relative_to(root).as_posix()] = file_hash(path)
    return files


class Unit:
    @property
    def source_root(self):
        return self.config.root

    def description_path(self):
        return build.description_path(self.config, self.program)

    def __init__(self, config, task, *, pilot=False):
        self.config, self.task, self.pilot = config, task, pilot
        if not isinstance(task, dict) or not all(isinstance(task.get(k), str) and task[k].strip()
                for k in ('profile', 'experiment', 'unit', 'symbol')):
            raise ReconError('task requires profile, experiment, unit and symbol strings')
        self.unit = task['unit']
        self.profile = self.select()
        self.program = self.profile['program']
        if not pilot and self.profile['status'] != 'validated':
            raise ReconError('validated profile required for production')
        self.original = ELF.read(config.original(self.program))
        if sha256(self.original.data).hexdigest() != self.profile['program_sha256']:
            raise ReconError('original changed after selecting profile')
        self.target = assessment.resolve(self.original, self.unit, task['symbol'])
        self.description = self.description_path()
        contents = self.description.read_bytes()
        self.description_hash = sha256(contents).hexdigest()
        desc = build.validate_description(json.loads(contents))
        self.record = desc['units'].get(self.unit, {})
        self.source = self.record.get('source', '')
        override = self.profile.get('override')
        if (self.record.get('kind') != 'source' or not self.source.startswith('src/') or
                self.record['name'] != self.profile['unit_name'] or
                Path(self.source).name != self.record['name'] or
                build.language(self.source) != self.profile['language'] or
                override and override['source'] != self.source):
            raise ReconError('missing or inconsistent source, file record or profile scope')
        build.tree_path(self.source_root, self.source)
        self.inputs = source_inputs(self.source_root)
        if self.source not in self.inputs:
            raise ReconError('missing translation unit '+self.source)
        self.identity = dict(program=self.program, program_sha256=self.profile['program_sha256'],
                             unit=self.unit, symbol=task['symbol'], name=self.target.name,
                             profile=self.profile['fingerprint'], source=self.source,
                             description=self.description_hash, judge=build.judge_hash(),
                             assessment=file_hash(assessment.__file__), comparison=file_hash(__file__))
        self.runtime = _runtime(config, self.original, self.profile, self.unit, desc)
        if self.runtime:
            self.identity['runtime'] = dict(unit=_RUNTIME_UNIT, object_sha256=sha256(self.runtime[1].data).hexdigest())

    def select(self):
        from . import auto_profiles, ownership_profile
        path = self.config.path(self.task['profile'])
        for study in (ownership_profile, auto_profiles):
            if path == self.config.root/study.PATH:
                return study.select(self.config, self.task['experiment'], self.unit, pilot=self.pilot)
        return profiles.select(self.config, path, self.task['experiment'], self.unit, pilot=self.pilot)

    def check_inputs(self):
        if (self.inputs != source_inputs(self.source_root) or file_hash(self.description) != self.description_hash
                or file_hash(self.config.original(self.program)) != self.profile['program_sha256']
                or self.identity['judge'] != build.judge_hash() or self.select() != self.profile):
            raise ReconError('stale comparison inputs, re-run against the current baseline')

    def check_baseline(self, baseline):
        """Detect drift since earlier integrations, even after disposable state loss."""
        from .headers import accepted_units

        def check(path, identity, after):
            if (identity['program'], identity['unit']) == (self.program, self.unit):
                if (identity['program_sha256'] != self.identity['program_sha256'] or
                        assessment.regressions(after, baseline)):
                    raise ReconError('baseline lost verified facts from '+path.name)

        for path in (self.config.root/'results/functions').glob('*.json'):
            saved = json.loads(path.read_bytes())
            check(path, saved['identity'], saved['after'])
        for path, row in accepted_units(self.config.root):
            check(path, row, row['after'])

    def body(self, candidate=None):
        slots = self.record.get('bodies', {})
        slot = slots.get(self.task['symbol']) if isinstance(slots, dict) else None
        if (not isinstance(slot, str) or not re.fullmatch(r'[A-Za-z_]\w{0,127}', slot) or
                list(slots.values()).count(slot) != 1):
            raise ReconError('build.json requires a unique body slot for the original symbol')
        data = (self.source_root/self.source).read_bytes()
        if sha256(data).hexdigest() != self.inputs[self.source]:
            raise ReconError('translation unit changed')
        start, end = (f'/* {tag}:{slot} */'.encode() for tag in ('recon', 'end'))
        if data.count(start) != 1 or data.count(end) != 1 or data.index(start) >= data.index(end):
            raise ReconError('missing, repeated or unordered body markers')
        comments = {m.group() for m in MASK.finditer(data.decode('utf-8')) if m.group().startswith('/*')}
        if start.decode() not in comments or end.decode() not in comments:
            raise ReconError('body markers must be standalone block comments')
        prefix, _, rest = data.partition(start)
        old, _, suffix = rest.partition(end)
        body_bytes(old)
        if candidate is None:
            return old.strip()
        return prefix+start+b' '+body_bytes(candidate)+b' '+end+suffix

    def packet(self):
        source = packets.Source(self.config, self.program, expected_sha=self.profile['program_sha256'])
        try:
            if source.db is None:
                raise ReconError('missing listing, run recon disasm '+self.program)
            row = source.db.execute(
                'SELECT id FROM functions WHERE name=? AND address=?', (self.target.name, self.target.value))
            matches = [f for r in row if (f := disasm.read_function(source.db, r[0]))
                       and (f['symbol_table'], f['symbol_index']) == (self.target.table, self.target.index)]
            if len(matches) != 1 or not matches[0]['coverage']:
                raise ReconError('no unique complete listing for the pinned function')
            function = matches[0]
            hint = source.hint(self.target.name)
            packet = packets.render(self.config, function, hint)
            if packet['exceeds_bound']:
                raise ReconError('packet shortened, increase the packet limit before dispatch')
            text = packet['text']
            for key in ('declarations', 'pseudocode'):
                value = self.task.get(key, '')
                if not isinstance(value, str):
                    raise ReconError(key+' must be text')
                if value:
                    text += '## '+key.capitalize()+'\n'+packets.fenced(value, 'cpp')
            if hint and function['size'] <= 16:
                text += '## Unverified reference hint\n'+packets.fenced(hint, 'cpp')
            return function['id'], text
        finally:
            source.close()

    def measure(self, replacements=None):
        replacements = replacements or {}
        config = self.config
        desc = dict(version=1, defaults={}, option_sets={'selected': self.profile['spec']},
                    units={self.unit: dict(self.record, option_set='selected')})
        cache = config.root/'cache/comparison'/self.program
        cache.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=cache) as folder:
            work = Path(folder)
            tree = work/'tree'
            for name in self.inputs.keys() | replacements.keys():
                path = build.tree_path(tree, name)
                path.parent.mkdir(parents=True, exist_ok=True)
                data = replacements.get(name)
                if data is None:
                    data = (self.source_root/name).read_bytes()
                    if sha256(data).hexdigest() != self.inputs[name]:
                        raise ReconError('input changed during snapshot: '+name)
                with path.open('xb') as stream:
                    stream.write(data)
            atomic_json(work/'build.json', desc)
            isolated = SimpleNamespace(root=tree, original=config.original, kit_config=config)
            manifest = build.build(isolated, self.program, units=[self.unit], description=work/'build.json',
                                   manifest=work/'manifest.json', cache=cache/'objects')
            row, = manifest['units']
            if manifest['program_sha256'] != self.profile['program_sha256']:
                raise ReconError('original changed during build')
            if row['identity'] != dict(self.profile['identity'], options=self.profile['spec']):
                raise ReconError('toolchain identity differs from profile: '+row.get('reason', 'changed kit'))
            if row['status'] not in ('built', 'cached'):
                reason = row.get('reason', row['status'])
                if not reason.startswith(('compiler exit ', 'dependency scan exit ')):
                    raise ReconError('build unavailable: '+reason)
                with Path(row['log']).open('rb') as stream:
                    raise CompileError(reason+'\n'+stream.read(4096).decode(errors='replace'))
            obj = ELF.read(row['object'])
            if sha256(obj.data).hexdigest() != row['sha256']:
                raise ReconError('changed comparison object')
            result = assessment.assess(self.original, obj, self.unit, self.task['symbol'], self.target.name,
                                       runtime=self.runtime)
            result.update(dependencies=row['dependencies'], object_sha256=row['sha256'],
                          source_sha256=file_hash(tree/self.source))
            return result
