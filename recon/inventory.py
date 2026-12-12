"""Shallow, bounded original-file inventory and ordered declarative classification."""
from collections import Counter
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import stat

from .config import ReconError
from .identify import ELFFile, elf, pe
from .journal import generated

ROOTS = ('linux_ia32', 'linux_amd64', 'windows')
MAX_BINARY_SIZE = 512 * 1024 * 1024
FIELDS = ('root', 'file', 'size', 'sha256', 'format', 'bits', 'kind', 'linker_version',
          'compiler_evidence', 'code_sections', 'code_section_bytes', 'c_cpp_objects',
          'resource_only', 'class', 'reason')


def csv_bytes(fields, rows):
    output = io.StringIO(newline='')
    writer = csv.DictWriter(output, fields, lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    return output.getvalue().encode('utf-8')


def validate(settings):
    if not isinstance(settings, dict) or set(settings) - {'rules'}:
        raise ReconError('inventory: expected table with rules')
    rules = settings.get('rules', [])
    if not isinstance(rules, list):
        raise ReconError('inventory.rules: expected array of tables')
    allowed = {'class', 'reason', 'roots', 'names', 'format', 'bits', 'linker_version',
               'compiler_stamps', 'tool_id', 'build', 'min_count', 'min_fraction', 'min_code_sections'}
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
        if 'names' in rule and any(Path(v).name != v or '\\' in v or v in ('.', '..') for v in rule['names']):
            raise ReconError(f'{key}.names: expected plain filenames')
        if 'format' in rule and rule['format'] not in ('ELF', 'PE'):
            raise ReconError(f'{key}.format: expected ELF or PE')
        if 'bits' in rule and (type(rule['bits']) is not int or rule['bits'] not in (32, 64)):
            raise ReconError(f'{key}.bits: expected 32 or 64')
        if 'linker_version' in rule and (not isinstance(rule['linker_version'], str) or not rule['linker_version']):
            raise ReconError(f'{key}.linker_version: expected nonempty string')
        if ('tool_id' in rule) != ('build' in rule):
            raise ReconError(f'{key}: tool_id and build required together')
        for field in ('tool_id', 'build', 'min_count', 'min_code_sections'):
            if field in rule and (type(rule[field]) is not int or not 0 <= rule[field] <= (65535 if field in ('tool_id', 'build') else 0xffffffff)):
                raise ReconError(f'{key}.{field}: invalid nonnegative integer')
        evidence = 'compiler_stamps' in rule or 'tool_id' in rule
        if 'compiler_stamps' in rule and ('tool_id' in rule or rule.get('format') != 'ELF'):
            raise ReconError(f'{key}: stamps require ELF and exclude tool records')
        if 'tool_id' in rule and rule.get('format') != 'PE':
            raise ReconError(f'{key}: tool records require PE')
        if 'min_fraction' in rule and (type(rule['min_fraction']) not in (float, int) or
                not 0 < rule['min_fraction'] <= 1):
            raise ReconError(f'{key}.min_fraction: expected fraction in (0, 1]')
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
        raise ReconError(f'binary {path.name}: {error}') from error


def metadata(data):
    if data.startswith(b'\x7fELF'):
        result = elf(data)
        image = ELFFile(data)
        result['kind'] = 'library' if image.is_shared_library() else 'program'
        result['code_sections'] = sum(bool(s[2] & 4) and s[1] != 8 and bool(s[5]) for s in image.sections)
        result['code_section_bytes'] = sum(s[5] for s in image.sections if s[2] & 4 and s[1] != 8)
        # Check file-backed code ranges even when there are no function symbols.
        for s in image.sections:
            if s[2] & 4 and s[1] != 8:
                image.reader.take(s[4], s[5])
        return result
    return pe(data)


def classification(root, name, meta, rules):
    for rule in rules:
        if 'roots' in rule and root not in rule['roots']:
            continue
        if 'names' in rule and name not in rule['names']:
            continue
        if any(field in rule and rule[field] != meta.get(field) for field in ('format', 'bits', 'linker_version')):
            continue
        if meta['code_sections'] < rule.get('min_code_sections', 0):
            continue
        count = total = None
        if 'compiler_stamps' in rule:
            count = sum(meta['comments'].get(stamp, 0) for stamp in set(rule['compiler_stamps']))
            total = sum(meta['comments'].values())
        if 'tool_id' in rule:
            count = sum(r['count'] for r in meta['rich'] if (r['tool_id'], r['build']) == (rule['tool_id'], rule['build']))
            total = sum(r['count'] for r in meta['rich'] if r['tool_id'] == rule['tool_id'])
        if count is not None and (count < rule.get('min_count', 1) or
                not total or count / total < rule.get('min_fraction', 0)):
            continue
        return rule['class'], rule['reason']
    return 'unclassified', 'No declared rule matched.'


def scan(config):
    settings = config.data.get('inventory', {})
    validate(settings)
    rows = []
    for root in sorted(ROOTS):
        value = config.data.get('originals', {}).get(root)
        if not value:
            continue
        folder = config.path(value)
        try:
            paths = sorted(folder.iterdir(), key=lambda p: p.name)
            for path in paths:
                # These are explicitly excluded inputs, even for signature probing.
                if (path.suffix.lower() in ('.con', '.dat', '.txt', '.profile') or
                        path.name.casefold() in ('profile', '.profile', '.bash_profile', '.zprofile') or
                        not stat.S_ISREG(path.lstat().st_mode)):
                    continue
                data = read_binary(path)
                if data is None:
                    continue
                try:
                    meta = metadata(data)
                except ReconError as error:
                    raise ReconError(f'inventory: {root}/{path.name}: {error}') from error
                cls, reason = classification(root, path.name, meta, settings.get('rules', []))
                records = Counter()
                for record in meta.get('rich', []):
                    records[(record['tool_id'], record['build'])] += record['count']
                evidence = meta['comments'] if meta['format'] == 'ELF' else [
                    dict(tool_id=k[0], build=k[1], count=count) for k, count in sorted(records.items())]
                objects = sum(r['count'] for r in meta.get('rich', []) if r['tool'] in ('C compiler', 'C++ compiler'))
                rows.append(dict(root=root, file=path.name, size=len(data), sha256=hashlib.sha256(data).hexdigest(),
                    format=meta['format'], bits=meta['bits'], kind=meta['kind'], linker_version=meta.get('linker_version', ''),
                    compiler_evidence=json.dumps(evidence, sort_keys=True, separators=(',', ':'), ensure_ascii=True),
                    code_sections=meta['code_sections'], code_section_bytes=meta['code_section_bytes'],
                    c_cpp_objects=objects if meta['format'] == 'PE' else '',
                    resource_only=str(not meta['code_sections'] or not objects).lower() if meta['format'] == 'PE' else '',
                    **{'class': cls, 'reason': reason}))
        except OSError as error:
            raise ReconError(f'inventory: {root}: {error}') from error
    return rows


def inputs(config):
    return {'schema': 1, 'files': [(r['root'], r['file'], r['sha256']) for r in scan(config)],
            'rules': config.data.get('inventory', {}), 'programs': config.data.get('programs', {})}


def inventory(config, state=None):
    rows = scan(config)
    generated(config.root, 'targets/inventory.csv', csv_bytes(FIELDS, rows))
    by_file = {(r['root'], r['file']): r for r in rows}
    problems = [f"unclassified: {r['root']}/{r['file']}" for r in rows if r['class'] == 'unclassified']
    configured = set()
    for name, program in sorted(config.data.get('programs', {}).items()):
        key = (program['root'], program['file'])
        configured.add(key)
        row = by_file.get(key)
        if row is None or row['class'] not in ('reconstruct', 'calibration'):
            problems.append(f'programs.{name}: absent from inventory or class is neither reconstruct nor calibration')
    report = {'files': len(rows), 'unclassified': sum(r['class'] == 'unclassified' for r in rows),
              'unconfigured_reconstruct': [f"{r['root']}/{r['file']}" for r in rows
                                         if r['class'] == 'reconstruct' and (r['root'], r['file']) not in configured],
              'problems': problems}
    if problems:
        raise ReconError('inventory failed:\n' + '\n'.join(problems))
    return report
