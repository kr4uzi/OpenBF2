"""Recheck partial owners when a later class extends their identifier registry."""
from collections import Counter
from copy import deepcopy
from pathlib import Path
import re

from . import auto_headers, auto_owners as owners, comparison, stream_tree
from .config import ReconError


REGISTRY = 'src/'+stream_tree.IDS


def affected(baseline, live, changes, owner, accepted, details, staged_names):
    """Only permit narrow declaration additions produced by the ordinary header merge."""
    if (owner.path in baseline or REGISTRY not in baseline or REGISTRY not in live
            or changes.keys() & live.keys() != {REGISTRY}
            or any(Path(p).name in staged_names for p in changes if p != REGISTRY)
            or any(p != REGISTRY and Path(p).name.casefold() == 'ids.h' for p in live.keys() | changes.keys())):
        return set()
    prior = {key for key in accepted if REGISTRY in details[key]['headers'] or REGISTRY in details[key]['reused']}
    if not prior or any(accepted[k].path in baseline for k in prior):
        return set()
    try:
        before = auto_headers._constants(auto_headers._clean(baseline[REGISTRY]))
        staged = auto_headers._constants(auto_headers._clean(live[REGISTRY]))
        text = auto_headers._clean(changes[REGISTRY])
        merged = auto_headers._constants(text)
        if (not before or not staged or not merged or not before.items() < staged.items() < merged.items()
                or auto_headers._reconcile(live[REGISTRY], text) != changes[REGISTRY]):
            return set()
    except (ReconError, UnicodeError, ValueError):
        return set()
    additions = merged.keys()-before.keys()
    counts = Counter(name for _, name in merged)
    if len(additions) > 32 or any(
            scope[:2] != ('dice', 'hfe') or counts[name] != 1 or not re.fullmatch(r'(?:CID|IID)_\w+', name, re.ASCII)
            or merged[scope, name] != ('unsigned int', None, 'extern const unsigned int '+name+';')
            for scope, name in additions):
        return set()
    return prior


def preserved(config, image, live, desc, accepted, profile, details, affected):
    """Repeat each earlier consumer once with the final header before independent production replay."""
    for key in sorted(affected):
        owner, detail = accepted[key], details[key]
        selected = detail['trials'][detail['selected_trial']]
        dependencies = {owner.path, *detail['headers'], *detail['reused']}
        owner.verify()
        try:
            trial, _, complete = owners.trial(config, image, owner, live, deepcopy(desc), profile, dependencies)
        except owners.DependencyMismatch:
            owner.verify()
            return False
        except comparison.CompileError as error:
            if not (str(error).startswith(key+' compiler exit 1 ') and ': error:' in str(error)):
                raise
            owner.verify()
            return False
        owner.verify()
        # A partial classification already requires an exact content and binding
        # check for every credited method. Keep the original trial as evidence.
        if (complete or trial.get('partial') != desc['units'][key]['partial'] or trial['regressions']
                or any(trial[k] != selected[k] for k in ('object_sha256', 'uses_runtime', 'weak_differences',
                                                         'new_matches'))):
            return False
    return True
