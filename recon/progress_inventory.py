"""Public dashboard denominators from the checked inventory and identification reports."""
import json
import re
import tomllib

from . import editor_units
from .config import ReconError, editor_target
from .extract import read_lock
from .inventory import name_key, read_reference


# A platform is part of the identity. The same filename occurs on both Linux targets.
_PLATFORMS = {
    'linux_ia32': ('Linux IA-32', 'ELF', 32, 3),
    'linux_amd64': ('Linux AMD64', 'ELF', 64, 62),
    'windows': ('Windows IA-32', 'PE', 32, 332),
    'editor': ('Windows IA-32 editor', 'PE', 32, 332),
}


def _identify(root, row, machine):
    """Use only the aggregate counts from a matching full ELF symbol table."""
    if row['format'] == 'PE':
        if 'editor_path' in row:
            return 'Editor coverage requires verified function boundaries and PE unit matching.'
        return 'Windows coverage requires verified retail function boundaries and PE unit matching.'
    if row['bits'] == 64:
        blocker = 'The function matcher does not support ELF64.'
    elif row['kind'] == 'library':
        blocker = 'The function matcher does not support position-independent relocations.'
    else:
        blocker = None

    path = root / 'targets' / row['program'] / 'identify.json'
    try:
        info = json.loads(path.read_bytes())
    except FileNotFoundError:
        return blocker or 'No identification report for this binary.'
    except (OSError, ValueError, RecursionError):
        return 'Unreadable identification report.'
    identity = ('program', 'sha256', 'format', 'bits', 'size')
    if (not isinstance(info, dict) or any(info.get(key) != row[key] for key in identity)
            or info.get('machine') != machine):
        return 'Identification report does not match the inventory.'
    if info.get('symbol_source') != 'symtab':
        return 'No full ELF symbol table in the identification report.'
    # Each STT_FILE entry starts its own scope, even when filenames repeat.
    # Only export the count. Neither a function match nor a build is required.
    scopes = info.get('file_records_by_extension')
    if scopes is not None:
        if not isinstance(scopes, dict) or any(type(n) is not int or n <= 0 for n in scopes.values()):
            raise ReconError('Invalid ELF file record counts')
        row['file_records'] = sum(scopes.values()) or None
    # This counts non-empty functions once per start, then unions byte ranges.
    # Neither the raw symbol count nor executable section sizes are substitutes.
    counts = dict(functions=info.get('unique_sized_function_addresses'),
                  unique_code_bytes=info.get('unique_code_bytes'),
                  function_symbols_total=info.get('function_symbols_total'))
    if (any(type(n) is not int or n <= 0 for n in counts.values())
            or counts['functions'] > counts['function_symbols_total']
            or not counts['functions'] <= counts['unique_code_bytes'] <= row['code_section_bytes']):
        return 'Missing or inconsistent ELF function totals.'
    row.update(counts)
    return blocker


def _metadata(entry):
    """Publish only scalar measurements, never compiler evidence or free-form text."""
    platform, fmt, bits, machine = _PLATFORMS[entry['root']]
    try:
        sizes = {k: int(entry[k]) for k in ('size', 'code_sections', 'code_section_bytes')}
        objects = int(entry['c_cpp_objects']) if fmt == 'PE' and entry['c_cpp_objects'] else None
    except ValueError:
        raise ReconError('Invalid inventory sizes') from None
    if (entry['format'] != fmt or entry['bits'] != str(bits) or (objects is not None and objects < 0)
            or entry['kind'] not in ('library', 'program')
            or not re.fullmatch('[0-9a-f]{64}', entry['sha256'])
            or not 0 < sizes['code_sections'] <= sizes['code_section_bytes'] <= sizes['size']):
        raise ReconError('Inconsistent reconstruction inventory metadata')
    return dict(platform=platform, format=fmt, bits=bits, kind=entry['kind'], c_cpp_objects=objects,
                sha256=entry['sha256'], **sizes), machine


def inventory(config):
    """Return one row per reconstruction binary, ordered by step and program id.

    Read the repository mapping directly. Local overrides, installation paths and
    the availability of private originals must have no effect on this report.
    """
    try:
        settings = tomllib.loads((config.root / 'recon.toml').read_text(encoding='utf-8'))
        reference = read_reference(config)
    except (OSError, ValueError, ReconError):
        raise ReconError('Cannot read the reconstruction inventory or program mapping') from None
    if reference is None:
        raise ReconError('Missing targets/inventory.csv')

    def key(entry):
        root = entry['root']
        return root, name_key(settings.get('inventory', {}), root, entry['file'])

    editor = editor_units.read(config)
    editor_lock = None
    by_file = {}
    for entry in reference:
        if key(entry) in by_file:
            raise ReconError('Duplicate inventory filename')
        by_file[key(entry)] = entry
    rows = []
    for program, spec in settings.get('programs', {}).items():
        if 'step' not in spec:
            continue
        valid_name = (editor_target(spec['file']) if spec['root'] == 'editor'
                      else re.fullmatch(r'[\w][\w .-]*', spec['file']))
        if (not re.fullmatch(r'[a-zA-Z0-9][a-zA-Z0-9_.-]*', program)
                or not valid_name
                or spec['root'] not in _PLATFORMS
                or type(spec['step']) is not int or spec['step'] < 1):
            raise ReconError('Invalid reconstruction program mapping')
        entry = by_file.pop(key(spec), None)
        if entry is None or entry['class'] != 'reconstruct':
            raise ReconError('Reconstruction program missing from the checked inventory')
        metadata, machine = _metadata(entry)
        row = dict(program=program, label=spec['file'], step=spec['step'], file_records=None, **metadata,
                   functions=None, unique_code_bytes=None, function_symbols_total=None)
        if spec['root'] == 'editor':
            if editor_lock is None:
                editor_lock = read_lock(config.root/'targets/sources/editor.lock')
            if editor_lock.get(spec['file']) != (row['size'], row['sha256']):
                raise ReconError('Editor inventory differs from the checked extraction')
            row['editor_path'] = spec['file']
            row['label'] = spec['file'].rsplit('/', 1)[-1]
        if program in editor:
            pair = editor[program]
            row['reference'] = dict(paths=pair['editor']['paths'],
                                    retail_paths=pair['retail']['paths'] if pair['retail'] else None,
                                    shared_paths=pair['shared_paths'], unresolved=pair['unresolved_objects'])
        row['blocker'] = _identify(config.root, row, machine)
        rows.append(row)
    if any(entry['class'] == 'reconstruct' for entry in by_file.values()):
        raise ReconError('Inventory contains a reconstruction target without a configured step')
    return sorted(rows, key=lambda item: (item['step'], item['program']))
