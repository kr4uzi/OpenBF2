"""One generated console module per original file, with every binding the generator supports."""
from match import Unusable

from . import auto_console, auto_console_inventory, auto_plan, bulk, type_inventory
from pathlib import Path
from .config import ReconError
from .util import atomic_json, digest, file_hash


def _rules():
    return {p.name: file_hash(p) for p in sorted(Path(__file__).parent.glob('auto_console*.py'))}


def modules(config, image):
    """{file record: (source name, text)}. The generator reads the original, so the result is reused."""
    stamp = digest([_rules(), file_hash(__file__), config.data['reference']['commit'],
                    file_hash(config.original(auto_plan.PROGRAM))])
    path = bulk.folder(config)/'console.json'
    saved = bulk.read(path, {})
    if saved.get('stamp') == stamp:
        return {k: tuple(v) for k, v in saved['modules'].items()}
    result = {}
    for key, owner in sorted(auto_console_inventory.inventory(config, image).items()):
        selected = auto_console.eligible(owner)
        if not selected:
            continue
        origin = auto_console._SOURCES[owner['anchor']]
        _, headers = type_inventory.headers(config, sources=[origin, 'Core/ModuleRegistry.cpp'])
        try:
            data, _ = auto_console.expand(config, image, owner, selected, headers, bound=len(selected))
        except (ValueError, KeyError, ReconError, Unusable):
            # A changed reference can lack a declaration. The other modules do not depend on it.
            continue
        result[key] = origin.rpartition('/')[0]+'/'+owner['file'], data.decode()
    atomic_json(path, dict(stamp=stamp, modules=result))
    return result
