"""Reconcile the direct base of template components using the linked type hierarchy."""
from functools import lru_cache
from hashlib import sha256

from match import ELF, Unusable
from . import auto_headers, auto_serialization, type_evidence
from .config import ReconError


HEADER = 'src/Game/Objects/IObjectTemplateComponent.h'
_PARENT = 'src/Core/IPersistant.h'
_ROOT = 'src/Core/IBase.h'
_COMPONENT = 'e4e1ef18aca68131987d41a70644541f98eb1e90b715d7d4d40ab826490c97aa'
_DEPENDENCIES = {_PARENT: 'ee981947be190cd8d939d9e1ac25739ebf8867b171c7ef7daeb1f664d125fd94',
                 _ROOT: '4f30bc7733d09968ccd03e02baea8ceca92ad1bb4c2985392f533ffe0061ee26'}
_TYPES = ('_ZTIN4dice3hfe5world24IObjectTemplateComponentE', '_ZTIN4dice3hfe11IPersistantE', '_ZTIN4dice3hfe5IBaseE')


def _chain(program):
    # The adjacent IObjectComponent is a separate interface with a different direct base.
    evidence = type_evidence.TypeEvidence(program)
    component, parent, root = (type_evidence.unique(evidence.objects[name], name) for name in _TYPES)
    return (all(s.binding == 2 for s in (component, parent, root))
            and (component.size, parent.size, root.size) == (12, 12, 8)
            and evidence.bases(component) == [(parent, 0, True)]
            and evidence.bases(parent) == [(root, 0, True)] and not evidence.bases(root))


@lru_cache(maxsize=1)
def _verified(data):
    # Cache only the answer for identical input bytes, never by file name or modification time.
    return sha256(data).hexdigest() == auto_serialization.PROGRAM_SHA and _chain(ELF(data))


def reconcile(config, files, live, overlay, *, dedicated):
    """Propose a header trial. All earlier production objects must still replay unchanged."""
    if (dedicated is not True or HEADER not in files or HEADER not in live or HEADER in overlay['changes']
            or not _DEPENDENCIES.keys() <= files.keys() & live.keys() & set(overlay['reused'])
            or any(sha256(live[p]).hexdigest() != h for p, h in _DEPENDENCIES.items())
            or not hasattr(config, 'original')):
        return
    try:
        # Accept the pinned older declaration even after a prior successful upgrade.
        previous = auto_headers._clean(files[HEADER]).encode()
        if sha256(previous).hexdigest() != _COMPONENT:
            return
        proposed = previous.replace(b'#include "../../Core/IBase.h"', b'#include "../../Core/IPersistant.h"')
        proposed = proposed.replace(b'IObjectTemplateComponent   : public IBase',
                                    b'IObjectTemplateComponent : public IPersistant')
        conflict = overlay['conflicts'].get(HEADER)
        if live[HEADER] == previous:
            if conflict or HEADER not in overlay['reused']:
                return
        elif (live[HEADER] != proposed or conflict != 'incompatible existing header'
              or HEADER in overlay['reused']):
            return
        if not _verified(config.original('bf2-linux-ia32').read_bytes()):
            return
        auto_headers._prepare(HEADER, proposed, live.keys() | files.keys(), files.keys(), dedicated=True, reuse=True)
    except (OSError, ValueError, LookupError, TypeError, AttributeError, Unusable, ReconError):
        return
    files[HEADER] = proposed
    if live[HEADER] == previous:
        overlay['changes'][HEADER] = proposed
        overlay['reused'].remove(HEADER)
    else:
        del overlay['conflicts'][HEADER]
        overlay['reused'].append(HEADER)
        overlay['reused'].sort()
