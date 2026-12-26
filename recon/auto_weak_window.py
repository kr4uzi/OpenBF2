"""Coalesce consecutive local weak-member repairs before another owner build.

A previous production rejection supplies scheduling leads only. Its validity
as an owner comparison ends with the first private edit, as usual.
"""
from dataclasses import dataclass
from hashlib import sha256

from . import auto_partial, auto_ref_family
from .auto_owners import MAPPING
from .util import digest


PASSES = 2


@dataclass
class Lead:
    origin: tuple
    started: int
    snapshot: str
    inputs: str
    missing: set
    partial: dict
    local: set


@dataclass
class Window:
    run: str
    number: int
    production: str
    providers: frozenset
    leads: dict


def _inputs(owner):
    # The approved repair can only move definitions from the file into
    # its private class header. A different path must reopen the owner.
    header = auto_ref_family.class_header(owner.path, owner.state['files'])
    pair = {owner.path, header}
    files = {k: v for k, v in owner.state['files'].items() if k not in pair}
    exact = sorted(k for k, row in owner.rows.items() if row['state'] == 'exact')
    inputs = {k: v['path'] if isinstance(v, dict) and v.get('path', '').removeprefix('/checkout/') in pair
              else v for k, v in owner.dependencies.items()}
    return digest([owner.plan, header, files, exact, inputs])


def _missing(owner, lead):
    """Recognize just one verified edit since the start of this pass."""
    after = owner.state.get('snapshot')
    if not after or _inputs(owner) != lead.inputs:
        return
    if after == lead.snapshot:
        return lead.missing
    records = [t for t in owner.state.get('type_trials', {}).values()
               if t.get('before_snapshot') == lead.snapshot and t.get('snapshot') == after]
    if len(records) != 1:
        return
    trial, = records
    header = auto_ref_family.class_header(owner.path, owner.state['files'])
    if (not header or trial.get('kind') != auto_ref_family.KIND or trial.get('status') != 'accepted'
            or trial.get('owners') != [owner.key] or trial.get('headers') != [header]):
        return
    members = set(trial.get('members', ()))
    if not members or not members <= lead.local:
        return
    facts = next(iter(owner.rows.values()))['facts']
    if members <= set(auto_partial.bound(facts, None)):
        return lead.missing - members


def _present(origin):
    path, pin = origin
    try:
        return (path.resolve() == path and path.is_file() and path.stat().st_size <= 256*1024
                and sha256(path.read_bytes()).digest() == pin)
    except OSError:
        return False


def prepare(config, policy, consumers, accepted, requests):
    """Carry unresolved leads to the next pass only while all other pins agree."""
    number = getattr(config, 'attribution_pass', None)
    run = getattr(config, 'attribution_run', None)
    previous = getattr(config, '_weak_window', None)
    config._weak_window = None
    if (not number or not run or not hasattr(policy, 'live') or policy.owners is not None
            or getattr(config, 'publication_pilot', False)):
        return
    units = policy.mapped | getattr(policy, 'partial', {})
    now = Window(run, number, digest([policy.live, units]), frozenset(accepted), {})
    config._weak_window = now
    for path, missing, partial in requests:
        owner = consumers[path]
        origin = policy.weak_origins.get(path)
        if (not origin or not owner.state.get('snapshot') or owner.key in units
                or owner.plan['units'].keys() != {owner.key} or owner.plan.get('pilot')):
            continue
        now.leads[owner.key] = Lead(origin, number, owner.state['snapshot'], _inputs(owner),
                                    missing - accepted, partial, set())
    if (not previous or previous.run != run or previous.number+1 != number
            or previous.production != now.production or previous.providers != now.providers):
        return
    fresh = {path for path, _, _ in requests}
    for path, owner in consumers.items():
        prior = previous.leads.get(owner.key)
        if (path in fresh or not prior or number-prior.started > PASSES
                or owner.state.get('snapshot') == prior.snapshot or not _present(prior.origin)):
            continue
        missing = _missing(owner, prior)
        if missing and missing & prior.local:
            requests.append((path, missing, prior.partial))
            now.leads[owner.key] = Lead(prior.origin, prior.started, owner.state['snapshot'],
                                        prior.inputs, missing, prior.partial, set())


def routed(config, policy):
    window = getattr(config, '_weak_window', None)
    if window:
        for task in policy.weak_tasks:
            lead = window.leads.get(task['consumer'])
            if lead:
                if task['action'] == 'check local binding':
                    lead.local.add(task['symbol'])
                if lead.started != window.number:
                    task['carried'] = True


def _current(config):
    window = getattr(config, '_weak_window', None)
    if window and window.run == config.attribution_run and window.number == config.attribution_pass:
        return window


def remaining(config, owner):
    """Rank the latest private checkpoint, never supply publication evidence."""
    window = _current(config)
    if window and (lead := window.leads.get(owner.key)):
        missing = _missing(owner, lead)
        if missing is not None and _present(lead.origin):
            return len(missing)


def coalesce(config, ready, waiting, live, desc, requested, providers):
    """Leave a comparison slot to other files while a fresh repair can be extended."""
    window = _current(config)
    if not window or not window.leads or len(ready) < 2:
        return ready
    held = {}
    for owner, _ in ready:
        lead = window.leads.get(owner.key)
        if (not lead or requested.get(owner.key) or window.number-lead.started >= PASSES
                or owner.state.get('snapshot') == lead.snapshot):
            continue
        missing = _missing(owner, lead)
        if missing and len(missing) > 1 and missing & lead.local and _present(lead.origin):
            held[owner.key] = f'collecting local repairs for {len(missing)} outstanding weak symbols'
    # Selection includes the build description, discovery pins its unit records separately.
    production = {p: pin for p, pin in live.items() if p != MAPPING}
    if (not held or len(held) == len(ready) or window.production != digest([production, desc['units']])
            or window.providers != providers(config.root)):
        return ready
    waiting.update(held)
    return [entry for entry in ready if entry[0].key not in held]
