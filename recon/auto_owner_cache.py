"""Private owner rejections. Never supply a verdict, source, or object to the matcher."""
from functools import lru_cache
from hashlib import sha256
from typing import NamedTuple

from . import auto, auto_owner_slice, auto_serialization, auto_weak_inline, headers
from .util import digest, file_hash


_ORDERED_HEADERS = '854df07793c95f2a7705304f3d234b1528a534658ab345fbe9bdaabcfc68a871'
_SORTED_HEADERS = '00930e71b8ca9dcb8aefa169a6f4206821455bc0c783a6d5ecfe1260fbff1c64'


@lru_cache(maxsize=256)
def _constants(data):
    from . import auto_headers
    return auto_headers._constants(auto_headers._clean(data)) is not None


def order_rules(owner, live, rules):
    """Keep earlier rejection keys only where a constant merge cannot change the proposal."""
    from .config import ReconError
    if len(rules) < 2 or rules[1] != _ORDERED_HEADERS:
        return rules
    try:
        for value in owner.dependencies.values():
            if value == 'kit':
                continue
            path = value['path'].removeprefix('/checkout/')
            if path not in live or not path.endswith('.h') or live[path] == value['sha256']:
                continue
            data = headers._path(owner.view.root, path).read_bytes()
            if sha256(data).hexdigest() != live[path] or _constants(data):
                return rules
    except (OSError, KeyError, TypeError, AttributeError, RecursionError, ValueError, ReconError):
        return rules
    return [rules[0], _SORTED_HEADERS, *rules[2:]]


class Key(NamedTuple):
    checkpoint: object
    pins: dict
    stamp: str


def inputs(owner, live, runtime, pins, rules, limit):
    """Project a frozen queue onto the inputs used by this owner's build and comparison."""
    plan = owner.plan
    desc = plan['description']
    mapping = desc['units'][owner.key]
    deps = owner.dependencies
    # The rows include the compiler's dependency hashes and symbol facts. A
    # queue can be replanned without changing any of this unit's actual work.
    files = owner.state['files']
    local = {d['path']: files.get(d['path'].removeprefix('/checkout/'))
             for d in deps.values() if d != 'kit'}
    names = {path.rsplit('/', 1)[-1].casefold() for path in deps}
    # A new project header can shadow either a kit or a project include.
    names.add(owner.path[:-4].rsplit('/', 1)[-1].casefold()+'.h')
    shadows = {name: pin for name, pin in live.items() if name.rsplit('/', 1)[-1].casefold() in names}
    checkpoint = dict(version=2, source=owner.path, profile=plan['profile'],
                      mapping=mapping, options=desc['option_sets'][mapping['option_set']],
                      runtime=desc['units'].get(runtime), family=plan.get('destructor_family'),
                      items=owner.items, results=digest(owner.rows), files=local, shadows=shadows)
    # Both repairs are already available on the first attempt. Deriving
    # these pins from a newly written failure made it invalidate itself.
    pins = dict(pins, weak_inline=file_hash(auto_weak_inline.__file__),
                weak_members=file_hash(auto_owner_slice.__file__))
    return Key(checkpoint, pins, digest([owner.key, checkpoint, pins, rules, limit]))


# The paired edits to the owner guard and reconciliation change only the
# diagnostic stream declaration. Only these versions are interchangeable
# for a file with no way to acquire that declaration.
_STREAM_GUARD = '0d249e3b890368a6788b1a4bf5fb8ea5eee0556f5fb91629c394d58abbcdfa99'
_PLAIN_GUARD = '9a23fa29289e6d15d51d724bf96451623cc14d96b4f6f1ce164a2362ed00e712'
_STREAM_OVERLAY = 'f54ce14c024a8bf545f55ef222bd06e39b400b0a0c7b9065ad3f38df10fb0846'
_PLAIN_OVERLAY = '513baa2137da5a03f31f593dca9ffa783552eef48d14ef61f9300fef73e3148c'


def unaffected(owner, current, rules, limit):
    """Find a private rejection with the same applicable rules and inputs.

    This is only a lookup alias. A changed provider or live dependency
    still reopens the trial, with the current key used for new records.
    """
    if (not rules or rules[0] != _STREAM_GUARD or owner.plan.get('destructor_family')
            or owner.path in auto_serialization.PAIRS or 'diagnostic_header' in current.pins
            or auto_serialization.DEBUG in current.pins):
        return
    # A serializer can introduce Debug.h without a private include.
    # Treat a same-name shadow or alias as a possible consumer too.
    def diagnostic(paths):
        return any(name.rsplit('/', 1)[-1].casefold() == 'debug.h' for name in paths)

    if (diagnostic(owner.dependencies) or diagnostic(current.checkpoint['files'])
            or diagnostic(current.checkpoint['shadows'])):
        return
    pins = current.pins.copy()
    if 'reconciliation' in pins:
        if pins['reconciliation'] != _STREAM_OVERLAY:
            return
        pins['reconciliation'] = _PLAIN_OVERLAY
    stamp = digest([owner.key, current.checkpoint, pins, [_PLAIN_GUARD, *rules[1:]], limit])
    path = headers._path(owner.view.root, 'state/owners/blocked/'+stamp+'.json')
    if not path.is_file() or path.stat().st_size > 256*1024:
        return
    try:
        detail = auto.read(path)
        # Reconciliation can add or reuse headers outside the private set.
        if (detail['status'] != 'blocked' or detail['source'] != owner.path
                or not isinstance(detail['observed_inputs'], dict) or diagnostic(detail['observed_inputs'])
                or any(not isinstance(detail.get(k, []), list) or diagnostic(detail.get(k, []))
                       for k in ('headers', 'reused'))):
            return
    except (OSError, KeyError, ValueError, TypeError, AttributeError, RecursionError):
        return
    return Key(current.checkpoint, pins, stamp)


def prior_repair(owner, stamp, kind, rule):
    """A legacy trial can already have exercised the repair that its failure enables."""
    path = headers._path(owner.view.root, 'state/owners/blocked/'+stamp+'.json')
    if rule != _RECORDED[kind] or not path.is_file() or path.stat().st_size > 256*1024:
        return False
    detail = auto.read(path)
    return (isinstance(detail, dict) and detail.get('source') == owner.path and detail.get('status') == 'blocked'
            and isinstance(detail.get('trials'), list)
            and any(isinstance(t, dict) and t.get('kind') == kind for t in detail['trials']))


# Only the proposal versions which produced these legacy diagnostics may
# suppress a retry. A changed implementation always gets its own attempt.
_RECORDED = {'binding': '901ec8b3ff980236fc7d72165c926f2b792e1ead56bff9ad3bb8a8371be8f50f',
             'weak-members': '9428144c4f0368da6b80db8eaa2d7e29856ad6ac8d9d3787d0f892af7f7e323b'}
