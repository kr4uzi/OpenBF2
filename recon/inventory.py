"""Shallow, bounded original-file inventory and checked reference classification."""
from collections import Counter
import csv
from datetime import datetime, timedelta, timezone
import hashlib
import io
import json
import os
from pathlib import Path
import stat
import struct

from .config import ReconError, editor_target
from .identify import ELFFile, elf, pe
from .journal import generated
from .state import invalidate_stage
from .util import atomic_json

LOGIC_VERSION = 4
ROOTS = ('linux_ia32', 'linux_amd64', 'windows', 'editor')
MAX_BINARY_SIZE = 512 * 1024 * 1024
TOOL_KINDS = {'c', 'cpp', 'assembler', 'linker', 'resource', 'import', 'export'}
FIELDS = ('root', 'file', 'size', 'sha256', 'format', 'bits', 'kind', 'linker_version',
          'link_time', 'compiler_evidence', 'code_sections', 'code_section_bytes', 'c_cpp_objects',
          'resource_only', 'class', 'reason')


class InventoryError(ReconError):
    def __init__(self, report):
        self.report = report
        super().__init__('inventory failed:\n' + '\n'.join(report['problems']))

    def __reduce__(self):
        return type(self), (self.report,)


def csv_bytes(fields, rows):
    output = io.StringIO(newline='')
    writer = csv.DictWriter(output, fields, lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    return output.getvalue().encode('utf-8')


def tool_ids(settings, *kinds):
    return {value for product in settings.get('pe_tools', {}).values()
            for kind in kinds for value in product.get(kind, [])}


def pairs(rule):
    if 'tool_pairs' in rule:
        return {(r['tool_id'], r['build']) for r in rule['tool_pairs']}
    return {(rule['tool_id'], rule['build'])} if 'tool_id' in rule else set()


def name_key(settings, root, name):
    return name.casefold() if root in settings.get('case_insensitive_roots', []) else name


def validate(settings):
    if not isinstance(settings, dict) or set(settings) - {'rules', 'case_insensitive_roots', 'pe_tools'}:
        raise ReconError('inventory: expected table with rules, case_insensitive_roots and pe_tools')
    roots = settings.get('case_insensitive_roots', [])
    if not isinstance(roots, list) or any(r not in ROOTS for r in roots):
        raise ReconError('inventory.case_insensitive_roots: expected known root keys')
    products = settings.get('pe_tools', {})
    if not isinstance(products, dict):
        raise ReconError('inventory.pe_tools: expected product tables')
    assigned = set()
    for product, tools in products.items():
        if not isinstance(tools, dict) or set(tools) != TOOL_KINDS:
            raise ReconError(f'inventory.pe_tools.{product}: expected lists for {sorted(TOOL_KINDS)}')
        for kind, values in tools.items():
            if (not isinstance(values, list) or any(type(v) is not int or not 0 <= v <= 65535 for v in values)
                    or len(values) != len(set(values))):
                raise ReconError(f'inventory.pe_tools.{product}.{kind}: expected unique tool ids')
            if assigned.intersection(values):
                raise ReconError('inventory.pe_tools: tool ids must have one product and kind')
            assigned.update(values)
    rules = settings.get('rules', [])
    if not isinstance(rules, list):
        raise ReconError('inventory.rules: expected array of tables')
    allowed = {'class', 'reason', 'roots', 'names', 'format', 'bits', 'linker_version',
               'compiler_stamps', 'tool_id', 'build', 'tool_pairs', 'min_count', 'min_fraction', 'min_code_sections'}
    for index, rule in enumerate(rules):
        key = f'inventory.rules[{index}]'
        if not isinstance(rule, dict) or set(rule) - allowed:
            raise ReconError(f'{key}: unknown keys or invalid rule')
        if rule.get('class') not in ('reconstruct', 'calibration', 'library'):
            raise ReconError(f'{key}.class: expected reconstruct, calibration or library')
        if not isinstance(rule.get('reason'), str) or not rule['reason'].strip():
            raise ReconError(f'{key}.reason: required nonempty text')
        for field in ('roots', 'names', 'compiler_stamps'):
            if field in rule and (not isinstance(rule[field], list) or not rule[field] or
                    any(not isinstance(v, str) or not v or '\0' in v for v in rule[field])):
                raise ReconError(f'{key}.{field}: expected nonempty string list')
        if 'roots' in rule and set(rule['roots']) - set(ROOTS):
            raise ReconError(f'{key}.roots: unknown root')
        if 'names' in rule:
            if any(Path(v).name != v or '\\' in v or v in ('.', '..') for v in rule['names']):
                raise ReconError(f'{key}.names: expected plain filenames')
            if len({v.casefold() for v in rule['names']}) != len(rule['names']):
                raise ReconError(f'{key}.names: case-folded duplicate name')
        if 'format' in rule and rule['format'] not in ('ELF', 'PE', 'other-mz'):
            raise ReconError(f'{key}.format: expected ELF, PE or other-mz')
        if 'bits' in rule and (type(rule['bits']) is not int or rule['bits'] not in (32, 64)):
            raise ReconError(f'{key}.bits: expected 32 or 64')
        if 'linker_version' in rule and (not isinstance(rule['linker_version'], str) or not rule['linker_version']):
            raise ReconError(f'{key}.linker_version: expected nonempty string')
        if ('tool_id' in rule) != ('build' in rule):
            raise ReconError(f'{key}: tool_id and build required together')
        for field in ('tool_id', 'build', 'min_count', 'min_code_sections'):
            if field in rule and (type(rule[field]) is not int or not (1 if field == 'min_count' else 0) <= rule[field] <=
                                 (65535 if field in ('tool_id', 'build') else 0xffffffff)):
                raise ReconError(f'{key}.{field}: invalid integer')
        if 'tool_pairs' in rule:
            values = rule['tool_pairs']
            if ('tool_id' in rule or not isinstance(values, list) or not values or
                    any(not isinstance(v, dict) or set(v) != {'tool_id', 'build'} or
                        any(type(n) is not int or not 0 <= n <= 65535 for n in v.values()) for v in values)):
                raise ReconError(f'{key}.tool_pairs: expected tool_id/build pairs, excluding scalar pair')
        evidence = 'compiler_stamps' in rule or bool(pairs(rule))
        if 'compiler_stamps' in rule and (pairs(rule) or rule.get('format') != 'ELF'):
            raise ReconError(f'{key}: stamps require ELF and exclude tool records')
        if pairs(rule) and rule.get('format') != 'PE':
            raise ReconError(f'{key}: tool records require PE')
        if 'min_fraction' in rule and (type(rule['min_fraction']) not in (float, int) or
                not 0 < rule['min_fraction'] <= 1):
            raise ReconError(f'{key}.min_fraction: expected fraction in (0, 1]')
        if 'min_fraction' in rule and any(t not in tool_ids(settings, 'c', 'cpp') for t, _ in pairs(rule)):
            raise ReconError(f'{key}.tool_pairs: fraction requires declared C/C++ ids')
        if ('min_count' in rule or 'min_fraction' in rule) and not evidence:
            raise ReconError(f'{key}: count and fraction require compiler evidence')


def read_binary(path):
    """Never follow links or read unbounded data; non-program files need only four bytes."""
    try:
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
        with os.fdopen(fd, 'rb') as stream:
            info = os.fstat(stream.fileno())
            if not stat.S_ISREG(info.st_mode):
                raise ReconError('binary: expected regular file')
            magic = stream.read(4)
            if not (magic.startswith(b'\x7fELF') or magic.startswith(b'MZ')):
                return None
            if info.st_size > MAX_BINARY_SIZE:
                raise ReconError('binary: exceeds 512 MiB limit')
            data = magic + stream.read(info.st_size - len(magic) + 1)
            if len(data) > MAX_BINARY_SIZE or len(data) != info.st_size:
                raise ReconError('binary: size changed or exceeds 512 MiB limit')
            return data
    except OSError as error:
        raise ReconError(f'binary {path.name!r}: {error}') from error


def metadata(data):
    if data.startswith(b'\x7fELF'):
        result = elf(data)
        image = ELFFile(data)
        result['kind'] = 'library' if image.is_shared_library() else 'program'
        result['code_sections'] = sum(bool(s[2] & 4) and s[1] != 8 and bool(s[5]) for s in image.sections)
        result['code_section_bytes'] = sum(s[5] for s in image.sections if s[2] & 4 and s[1] != 8)
        for s in image.sections:
            if s[2] & 4 and s[1] != 8:
                image.reader.take(s[4], s[5])
        return result
    peoff = struct.unpack_from('<I', data, 0x3c)[0] if len(data) >= 64 else len(data)
    if data[peoff:peoff+4] != b'PE\0\0':
        return dict(format='other-mz', bits='', kind='', code_sections=0, code_section_bytes=0)
    return pe(data)


def matching_rule(root, name, meta, settings):
    if root == 'editor' and not editor_target(name):
        return None
    for rule in settings.get('rules', []):
        if 'roots' in rule and root not in rule['roots']:
            continue
        if 'names' in rule and name_key(settings, root, name) not in {name_key(settings, root, v) for v in rule['names']}:
            continue
        if any(field in rule and rule[field] != meta.get(field) for field in ('format', 'bits', 'linker_version')):
            continue
        if meta['code_sections'] < rule.get('min_code_sections', 0):
            continue
        count = total = None
        if 'compiler_stamps' in rule:
            count = sum(meta['comments'].get(stamp, 0) for stamp in set(rule['compiler_stamps']))
            total = sum(meta['comments'].values())
        if pairs(rule):
            count = sum(r['count'] for r in meta['rich'] if (r['tool_id'], r['build']) in pairs(rule))
            total = sum(r['count'] for r in meta['rich'] if r['tool_id'] in tool_ids(settings, 'c', 'cpp'))
        if count is not None and 'min_fraction' in rule:
            assert 0 <= count <= total, 'compiler evidence fraction exceeds 1'
        if count is not None and (count < rule.get('min_count', 1) or
                ('min_fraction' in rule and (not total or count / total < rule['min_fraction']))):
            continue
        return rule
    return None


def classification(root, name, meta, rules, settings=None):
    settings = dict(settings or {}, rules=rules)
    rule = matching_rule(root, name, meta, settings)
    return (rule['class'], rule['reason']) if rule else ('unclassified', 'No declared rule matched.')


def scan(config, review=None):
    settings = config.data.get('inventory', {})
    validate(settings)
    rows = []
    source_rules = [r for r in settings.get('rules', []) if r['class'] == 'reconstruct']
    source_pairs = set().union(*(pairs(r) for r in source_rules))
    # A source build identifies the entire declared compiler product.
    for tool, build in list(source_pairs):
        for product in settings.get('pe_tools', {}).values():
            ids = set(product['c'] + product['cpp'])
            if tool in ids:
                source_pairs.update((other, build) for other in ids)
    for root in sorted(ROOTS):
        folder = config.original_folder(root)
        if folder is None:
            continue
        try:
            # Only explicitly registered, lock-verified editor outputs are targets.
            # Never walk the installer tree or count its _r reference builds.
            if root == 'editor':
                paths = [config.original(name) for name, spec in config.data.get('programs', {}).items()
                         if spec['root'] == root]
            else:
                paths = list(folder.iterdir())
            seen = {}
            for path in paths:
                try:
                    path.name.encode('utf-8')
                except UnicodeEncodeError as error:
                    raise ReconError(f'inventory: {root}: filename is not UTF-8: {ascii(path.name)}') from error
            names = [p.relative_to(folder).as_posix() for p in paths]
            for name in sorted(names, key=lambda n: (name_key(settings, root, n), n)):
                path = folder / name
                if not stat.S_ISREG(path.lstat().st_mode):
                    continue
                key = name_key(settings, root, name)
                if key in seen:
                    raise ReconError(f'inventory: {root}: case-folded filename collision: {ascii(seen[key])}, {ascii(name)}')
                seen[key] = name
                if (path.suffix.lower() in ('.con', '.dat', '.txt', '.profile') or
                        path.name.casefold() in ('profile', '.profile', '.bash_profile', '.zprofile')):
                    continue
                try:
                    data = read_binary(path)
                    if data is None:
                        continue
                    meta = metadata(data)
                except ReconError as error:
                    raise ReconError(f'inventory: {root}/{name}: {error}') from error
                rule = matching_rule(root, name, meta, settings)
                cls, reason = (rule['class'], rule['reason']) if rule else ('unclassified', 'No declared rule matched.')
                if (review is not None and cls == 'library' and 'names' not in rule and
                        (any((r['tool_id'], r['build']) in source_pairs and r['count'] for r in meta.get('rich', [])) or
                         any(matching_rule(root, name, meta, dict(settings, rules=[
                             {k: v for k, v in r.items() if k in ('class', 'reason', 'roots', 'format', 'compiler_stamps', 'min_count', 'min_fraction')}]))
                             for r in source_rules if r.get('format') == 'ELF' and meta['format'] == 'ELF'))):
                    review.append(f'{root}/{name}')
                records = Counter()
                for record in meta.get('rich', []):
                    records[(record['tool_id'], record['build'])] += record['count']
                evidence = meta['comments'] if meta['format'] == 'ELF' else [
                    dict(tool_id=k[0], build=k[1], count=count) for k, count in sorted(records.items())]
                objects = sum(r['count'] for r in meta.get('rich', []) if r['tool_id'] in tool_ids(settings, 'c', 'cpp'))
                rows.append(dict(root=root, file=name, size=len(data), sha256=hashlib.sha256(data).hexdigest(),
                    format=meta['format'], bits=meta['bits'], kind=meta['kind'], linker_version=meta.get('linker_version', ''),
                    link_time=(datetime(1970, 1, 1, tzinfo=timezone.utc) + timedelta(seconds=meta['timestamp'])).strftime('%Y-%m-%d %H:%M:%S') if meta['format'] == 'PE' else '',
                    compiler_evidence=json.dumps(evidence, sort_keys=True, separators=(',', ':'), ensure_ascii=True),
                    code_sections=meta['code_sections'], code_section_bytes=meta['code_section_bytes'],
                    c_cpp_objects=objects if meta['format'] == 'PE' else '',
                    resource_only=str(not meta['code_sections']).lower() if meta['format'] == 'PE' else '',
                    **{'class': cls, 'reason': reason}))
        except OSError as error:
            raise ReconError(f'inventory: {root}: {error}') from error
    return rows


def inputs(config):
    return {'logic_version': LOGIC_VERSION, 'files': [(r['root'], r['file'], r['sha256']) for r in scan(config)],
            'rules': config.data.get('inventory', {}), 'programs': config.data.get('programs', {}), 'program_order': config.program_order()}


def read_reference(config):
    path = config.root/'targets/inventory.csv'
    if not path.exists():
        return None
    try:
        with path.open(encoding='utf-8', newline='') as stream:
            reader = csv.reader(stream, strict=True)
            if next(reader, None) != list(FIELDS):
                raise ReconError('inventory reference: wrong header')
            rows = []
            for number, values in enumerate(reader, 2):
                if len(values) != len(FIELDS):
                    raise ReconError(f'inventory reference: row {number}: expected {len(FIELDS)} columns, got {len(values)}')
                rows.append(dict(zip(FIELDS, values)))
            return rows
    except (OSError, UnicodeError, csv.Error) as error:
        raise ReconError('inventory reference: '+str(error).replace('\n', ' ')) from error


def reference_differences(config, rows):
    reference = read_reference(config)
    if reference is None:
        return False, [], []
    settings = config.data.get('inventory', {})
    def indexed(items):
        result = {}
        for row in items:
            key = (row['root'], name_key(settings, row['root'], row['file']))
            if key in result:
                raise ReconError(f"inventory reference: duplicate file {row['root']}/{row['file']}")
            result[key] = {k: str(v) for k, v in row.items()}
        return result
    expected, actual = indexed(reference), indexed(rows)
    problems, notes = [], []
    for key in sorted(expected.keys() | actual.keys()):
        old, new = expected.get(key), actual.get(key)
        row = new or old
        label = row['root']+'/'+row['file']
        if old is None or new is None:
            message = f'{label}: {"missing" if new is None else "extra"} row: {old!r} → {new!r}'
            (notes if row['class'] == 'library' else problems).append(message)
            continue
        columns = sorted(k for k in old.keys() | new.keys() if old.get(k) != new.get(k))
        if columns:
            changes = '; '.join(f'{k}: {old.get(k)!r} → {new.get(k)!r}' for k in columns)
            message = f'{label}: different columns: {changes}'
            (notes if old['class'] == new['class'] == 'library' else problems).append(message)
    return True, problems, notes


def outputs(config):
    return ['targets/inventory.csv', 'state/inventory.json']


def inventory(config, state=None, *, update=False, remove_missing=False):
    review = []
    rows = scan(config, review)
    settings = config.data.get('inventory', {})
    reference = read_reference(config) or []
    unchecked = sorted({r['root'] for r in reference if config.original_folder(r['root']) is None})
    rows.extend(r for r in reference if r['root'] in unchecked)
    rows.sort(key=lambda r: (r['root'], name_key(settings, r['root'], r['file']), r['file']))
    by_file = {(r['root'], name_key(settings, r['root'], r['file'])): r for r in rows}
    problems = [f"unclassified: {r['root']}/{r['file']}" for r in rows if r['class'] == 'unclassified']
    configured = set()
    for name, program in sorted(config.data.get('programs', {}).items()):
        key = (program['root'], name_key(settings, program['root'], program['file']))
        configured.add(key)
        if program['root'] in unchecked or config.original_folder(program['root']) is None:
            continue
        row = by_file.get(key)
        if row is not None and row['class'] == 'reconstruct' and 'step' not in program:
            problems.append(f'programs.{name}.step: reconstruct program requires a step')
        if row is not None and row['class'] == 'calibration' and 'step' in program:
            problems.append(f'programs.{name}.step: calibration programs have no step')
        if row is None or row['class'] not in ('reconstruct', 'calibration'):
            problems.append(f'programs.{name}: absent from inventory or class is neither reconstruct nor calibration')
    exists, differences, notes = reference_differences(config, rows)
    if state is not None and not exists:
        problems.append('inventory reference does not exist; run inventory --update to create it')
    if not update:
        problems.extend('reference: '+d for d in differences)
    if update and not remove_missing:
        for row in reference:
            key = (row['root'], name_key(settings, row['root'], row['file']))
            if row['class'] in ('reconstruct', 'calibration') and key not in by_file:
                problems.append(f"{row['root']}/{row['file']}: removal requires --remove-missing")
    unconfigured = [f"{r['root']}/{r['file']}" for r in rows if r['class'] == 'reconstruct' and
                   (r['root'], name_key(settings, r['root'], r['file'])) not in configured]
    problems.extend('unconfigured_reconstruct: '+name for name in unconfigured)
    problems.extend('library_with_source_evidence (review): '+name for name in review)
    report = {'files': len(rows), 'unclassified': sum(r['class'] == 'unclassified' for r in rows),
              'unconfigured_reconstruct': unconfigured, 'not_checked_here': unchecked,
              'accepted_differences': differences + notes if update and not problems else [],
              'reference_exists': exists, 'updated': False, 'reference_differences': differences,
              'library_differences': notes, 'library_with_source_evidence': review, 'problems': problems}
    invalidate_stage(config.root, 'inventory')
    # An invalid classification never becomes the reference, even on --update.
    if update and not problems:
        generated(config.root, 'targets/inventory.csv', csv_bytes(FIELDS, rows))
        report['updated'] = True
    atomic_json(config.root/'state/inventory.json', report)
    if problems:
        raise InventoryError(report)
    return report
