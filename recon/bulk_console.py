"""One generated console module per original file, with every binding the generator supports."""
from match import Unusable

from . import auto_console, auto_console_inventory, auto_plan, bulk, bulk_names, type_inventory
from pathlib import Path, PurePosixPath
from .config import ReconError
from .util import atomic_json, digest, file_hash


def _rules():
    """The generator and the helpers through which it reads the reference and the listing."""
    folder = Path(__file__).parent
    helpers = [folder/n for n in ('bulk_convert.py', 'comparison.py', 'disasm.py', 'source.py', 'type_inventory.py')]
    return {p.name: file_hash(p) for p in sorted([*folder.glob('auto_console*.py'), *helpers])}


def _named(owner, path, suffixes):
    """Accept a module file whose anonymous namespace repeats its path and the original characters.

    The path is the reference source of the file record. Other files mix bindings with ordinary source,
    which the generator does not reproduce.
    """
    label = bulk_names.label(path)
    if (owner['anchor'] is None and owner['file'].startswith('Module') and PurePosixPath(path).name == owner['file']
            and owner['anonymous'] == '_GLOBAL__N_'+label+suffixes.get(label, '')):
        return dict(owner, deterministic=True, source=path)
    return owner


def modules(config, image, sources, cached=False):
    """{file record: (source name, text)}. The generator reads the original, so the result is reused.

    The sources give the reference source of each file record. The anonymous namespace of a module without
    other definitions takes its name from that path. cached: generate nothing, and return None unless the saved
    modules are current.
    """
    stamp = digest([_rules(), file_hash(__file__), file_hash(bulk_names.__file__), sorted(sources.items()),
                    config.data['reference']['commit'],
                    file_hash(config.original(auto_plan.PROGRAM))])
    path = bulk.folder(config)/'console.json'
    saved = bulk.read(path, {})
    stamp = _stamp(config, stamp, saved.get('stamp'))
    if saved.get('stamp') == stamp:
        return {k: tuple(v) for k, v in saved['modules'].items()}
    if cached:
        return None
    suffixes = bulk_names.suffixes(image)
    result = {}
    for key, owner in sorted(auto_console_inventory.inventory(config, image).items()):
        owner = _named(owner, sources.get(key, ''), suffixes)
        selected = auto_console.eligible(owner)
        if not selected:
            continue
        origin = owner.get('source') or auto_console._SOURCES[owner['anchor']]
        _, headers = type_inventory.headers(config, sources=[origin, 'Core/ModuleRegistry.cpp'])
        try:
            data, _ = auto_console.expand(config, image, owner, selected, headers, bound=len(selected))
        except (ValueError, KeyError, ReconError, Unusable):
            # A changed reference can lack a declaration. The other modules do not depend on it.
            continue
        result[key] = str(PurePosixPath(origin).with_name(owner['file'])), data.decode()
    atomic_json(path, dict(stamp=stamp, modules=result))
    return result


def _stamp(config, stamp, saved):
    """The stamp of the other inputs with the judge and the indexed disassembly.

    The layout of the judge assigns the classes and the listing gives their fields. Without the listing the
    inventory cannot run, so the stored modules of the same other inputs stay in use.
    """
    from . import build, disasm
    stamp = digest([stamp, build.judge_hash()])
    listing = disasm.index_path(config, auto_plan.PROGRAM)
    if listing.is_file():
        return [stamp, file_hash(listing)]
    return saved if isinstance(saved, list) and saved[:1] == [stamp] else [stamp, None]
