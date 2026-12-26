"""Choose work from frozen queues. Scheduling hints never change comparison evidence."""
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import closing
from copy import copy
from dataclasses import dataclass
import math
import threading

from . import (auto, auto_blockers, auto_evidence, auto_plan, auto_published, auto_reconcile,
               auto_retries, build, comparison, disasm, loop)
from .config import ReconError
from .output import status as log
from .util import digest


INTERRUPTED = {'active', 'pending', 'pending_type', 'paused'}
HEAVY_DEPENDENCIES = 8


def dependency_cost(source, files, live):
    """Estimate a draft's cost from distinct includes before compiler evidence exists."""
    names = files.keys()-{source}
    return sum(files[p] != live.get(p) for p in names), len(names)


def observed_headers(policy, source, files):
    """Count only actual compiler inputs that would change the live header set."""
    observed = getattr(policy, 'observed_headers', {})
    return sum(files[p] != policy.live.get(p) and files[p] == observed.get(p)
               for p in files.keys()-{source})


def call_cost(db, item):
    """A local estimate of call complexity. Unknown listings are never treated as leaves."""
    matches = []
    for key, in db.execute('SELECT id FROM functions WHERE address=? AND coverage=1', (item['address'],)):
        row = disasm.read_function(db, key)
        if (item['symbol'] == f"{row['symbol_table']}:{row['symbol_index']}"
                and item['unit'] == f"{row['unit_table']}:{row['unit_index']}"
                and (item['size'], item['prototype']) == (row['size'], row['prototype'])
                and not row['listing']['inside_instruction_jumps']):
            listing = row['listing']
            indirect = sum(ins['mnemonic'] in ('call', 'calll') and ins['operands'].startswith('*')
                           for ins in listing['instructions'])
            matches.append(len(set(listing['callees'])-{row['name']}) + indirect)
    return matches[0] if len(matches) == 1 else None


class Policy:
    """One pass uses a fixed production tree. Re-evaluate the queue after every checkpoint."""
    def __init__(self, config, profile, *, production=False, owners=None, drafts=None):
        self.config = config
        self.profile = profile
        self.owners = None if owners is None else frozenset(owners)
        self.covered = auto_published.covered(config, profile)
        self.live = comparison.source_inputs(config.root)
        self.calls = {}
        self.graph = {}
        self.random_seed = None
        self.observed_headers = {}
        self.evidence = auto_evidence.current(config, profile)
        self.providers = {}
        self.scope = None
        self.partial = {}
        if production:
            from . import auto_coverage, auto_promote
            self.providers = auto_coverage.providers(config)
            self.scope = auto_promote._registered(config, scheduling_drafts=drafts)
            self.sources = {p: (config.root/p).read_bytes() for p in self.live}
            mapping = build.description_path(config, auto_plan.PROGRAM)
            records = build.validate_description(auto.read(mapping))['units'] if mapping.exists() else {}
            # A staged source can still require a provider, local type repair
            # or more bodies, even with no open slots listed in the mapping.
            # Only the current production receipt establishes covered symbols.
            self.partial = {k: r for k, r in records.items() if 'partial' in r}
            self.mapped = {k: r for k, r in records.items() if k not in self.partial}

    def index(self, items):
        missing = [i for i in items if i['symbol'] not in self.calls]
        if missing:
            db = disasm.open_index(self.config, auto_plan.PROGRAM, expected_sha=self.profile['program_sha256'])
            if db is not None:
                with closing(db):
                    for item in missing:
                        self.calls[item['symbol']] = call_cost(db, item)

    def owner(self, view, plan, key, row):
        source = plan['units'][key]
        if self.scope is not None:
            if key in plan.get('experiments', {}):
                return {}, 'experimental compiler settings'
            if self.scope.get(key) != source:
                return {}, 'outside registered production paths'
            if key in self.partial and self.partial[key]['source'] != source:
                return {}, 'partial source differs from the registered path'
        deps = {v['path'].removeprefix('/checkout/'): v['sha256']
                for v in row.get('dependencies', {}).values() if v != 'kit'}
        if source not in deps:
            return {}, 'missing compiler dependencies' if self.scope is not None else None
        unresolved, total = dependency_cost(source, deps, self.live)
        cost = dict(unresolved=unresolved, headers=total)
        if self.scope is not None and key not in self.mapped:
            # Use the same structural check as promotion. Compatibility still
            # needs the independent production build and comparison.
            root = auto_plan.folder(view)
            files = {p: build.tree_path(root/'current', p).read_bytes() for p in deps}
            try:
                files, extra, overlay = auto_reconcile.prepare(
                    source, files, self.sources, config=view,
                    dedicated='-DDEDICATED=1' in self.profile['spec']['options'])
            except ReconError as error:
                return cost, 'header prerequisites: '+str(error)
            cost = dict(unresolved=len(overlay['changes'])+len(overlay['conflicts']),
                        headers=len(files)-1+len(extra))
            if overlay['conflicts']:
                return cost, 'header conflicts: '+', '.join(sorted(overlay['conflicts']))
        if self.observed_headers:
            cost['compiled_headers'] = observed_headers(self, source, deps)
        return cost, None


def gap_rank(work):
    """Unknown counts sort after a measured gap, including a measured zero."""
    gaps = work.get('unit_gaps')
    return gaps is None, gaps or 0


def graph_rank(graph):
    """Prefer well observed, low fan-out work, then the most reused entry."""
    if not graph:
        return (True,)
    return (False, graph['truncated'], graph['unresolved'], graph['indirect'],
            graph['callees'], not graph['ghidra'], -graph['callers'])


def independent(policy, sid, notes=()):
    """Require a complete graph with no open sites or unverified neighbours."""
    graph = getattr(policy, 'graph', {}).get(sid)
    if not graph or graph['truncated'] or graph['unresolved'] or graph['indirect']:
        return False
    direct = getattr(policy, 'direct', {}).get(sid)
    # The graph count also includes import targets without a local symbol.
    if direct is None or len(direct) != graph['callees']:
        return False
    provided = {note['symbol'] for note in notes}
    return all(s in policy.covered or s in provided for s in direct)


def _draw(seed, *key):
    """Stable exponential draw. Multiplying by cost gives inverse-cost selection odds."""
    bits = int(digest([seed, *key])[:13], 16)
    return -math.log((bits+1)/(2**52+1))


def _pending(policy, item, notes):
    """Count outstanding callees and open sites, ignoring the number of callers."""
    sid = item['symbol']
    graph = policy.graph.get(sid)
    direct = getattr(policy, 'direct', {}).get(sid)
    pending = None
    if graph and not graph['truncated'] and direct is not None:
        provided = {n['symbol'] for n in notes}
        known = sum(s in policy.covered or s in provided for s in direct)
        pending = graph['callees']-known + max(graph['unresolved'], graph['indirect'])
    return pending


def _sampled_production(policy):
    return (getattr(policy, 'random_seed', None) is not None and getattr(policy, 'scope', None) is not None
            and policy.owners is None and not getattr(policy.config, 'publication_pilot', False))


def _family(policy, item, pending):
    """Compare only costly ordinary methods. Discard just the declaring class."""
    if pending is None or pending < HEAVY_DEPENDENCIES or item.get('retry') or not _sampled_production(policy):
        return
    from . import auto_slots, type_reconcile
    prototype = item.get('prototype')
    match = auto_slots._PROTOTYPE.fullmatch(prototype.strip()) if isinstance(prototype, str) else None
    if not match:
        return
    name, arguments, const = match.groups()
    owner, _, method = name.rpartition('::')
    namespace, _, cls = owner.rpartition('::')
    if not namespace or method == cls or method.startswith('__'):
        return
    params = type_reconcile._params(arguments, name, set())
    if params is not None:
        return digest([namespace, method, params, bool(const)])


def family_history(policy, queues):
    """Refresh reversible hints from measured failures in distinct, registered owners."""
    if not _sampled_production(policy):
        return
    parked = defaultdict(set)
    for q in queues:
        if q.interrupted or q.replay or not q.state.get('snapshot'):
            continue
        for item in q.plan['pilot']+q.plan['remainder']:
            key, sid = item['unit'], item['symbol']
            job = q.state['finished'].get(sid, {})
            best = job.get('best') or {}
            if (job.get('status') != 'parked' or q.rows[sid]['state'] != 'different'
                    or sid in policy.covered or policy.scope.get(key) != q.plan['units'][key]
                    or best.get('state') != 'different' or type(best.get('percentage')) not in (int, float)
                    or not 0 <= best['percentage'] < 100
                    or not any(r.get('comparisons') for r in job.get('runs', ()))):
                continue
            notes = getattr(q.view, 'exact_callees', {}).get(sid, ())
            if family := _family(policy, item, _pending(policy, item, notes)):
                parked[family].add(key)
    counts = {key: len(owners) for key, owners in parked.items() if len(owners) >= 2}
    if counts == getattr(policy, 'stalled_families', {}):
        return
    policy.stalled_families = counts
    for q in queues:
        for row in q.ready:
            if family := row.get('sample', {}).get('family'):
                row['sample']['parked_owners'] = counts.get(family, 0)
        q.ready.sort(key=rank)


def sample_body(policy, item, notes=()):
    sid = item['symbol']
    pending = _pending(policy, item, notes)
    group = 2 if pending is None else int(pending > 0)
    weight = item.get('yield_estimate', {}).get('weight', 1)
    cost = (1+(pending or 0)) * (1+item['size']/512) / weight
    sample = dict(group=group, pending=pending, cost=cost,
                  body=cost*_draw(policy.random_seed, 'body', item['unit'], sid))
    if family := _family(policy, item, pending):
        sample.update(family=family, parked_owners=getattr(policy, 'stalled_families', {}).get(family, 0))
    return sample


def sample_files(policy, rows, hints, finished):
    """Each file gets one draw per dependency group, regardless of its size."""
    groups = defaultdict(list)
    for row in rows:
        sample = row['sample'] = sample_body(policy, row, hints.get(row['symbol'], ()))
        groups[row['unit'], bool(row.get('parked_siblings')), sample['group']].append(row)
    for (key, _, _), items in groups.items():
        # A successful isolated compile lowers risk, but reconciliation and
        # the shared source build are still required for every changed file.
        cost = min(i['sample']['cost']*(1+(i['unresolved'] or 0)
                   - 0.5*min(i.get('compiled_headers', 0), i['unresolved'] or 0)) for i in items)
        draw = cost*_draw(policy.random_seed, 'file', key, finished.get(key, 0))
        for item in items:
            item['sample']['file'] = draw


def provider_yield(policy, unit):
    """Potential queue bytes per remaining weak dependency, never production credit."""
    return getattr(policy, 'weak_yields', {}).get(unit, 0)


def rank(row):
    # A close measurement never takes a fallback slot ahead of ordinary work.
    fallback = bool(row.get('parked_siblings'))
    ordinary = not row.get('near_match_attempts')
    demand = row.get('needed_by') or ()
    issue = (-row.get('issue_bytes', 0), -row.get('issue_impact', 0))
    provider = (not demand, -row.get('weak_yield', 0), -len(demand))
    predecessor = -row.get('predecessor_bytes', 0)
    if sample := row.get('sample'):
        return (bool(sample.get('parked_owners')), fallback, sample['group'], ordinary,
                *issue, *provider, predecessor, sample['file'],
                row['unit'], sample['body'], row['symbol'])
    missing, calls = row['unresolved'], row['calls']
    evidence = (-auto_evidence.LEVELS.get(row.get('correspondence'), 0), not row.get('type_evidence'))
    headers = (missing is None, missing, row['headers'])
    # For blocked files prefer a corroborated or already close body. The
    # baseline percentage is a ranking hint only, never acceptance evidence.
    priority = (evidence, -row['baseline_percentage'], headers) if fallback else (headers, evidence)
    # Keep mapped and measured last-body opportunities ahead of ordinary
    # work. Among independent bodies prefer the cheapest headers first.
    finish = row.get('unit_gaps') == 0 and row.get('remaining', 0) <= 1
    dependency = ((0,) if finish else (1, headers) if row.get('independent') else (2,))
    return (fallback, ordinary, *issue, *provider, not row.get('retry'),
            () if fallback else dependency, predecessor, -row.get('yield_estimate', {}).get('weight', 1),
            row.get('remaining', 0),
            row.get('unverified', 0), gap_rank(row), priority, -row.get('type_consumers', 0),
            graph_rank(row.get('graph')), calls is None, calls, row['size'], row['symbol'])


def draft_priority(plan, key, policy):
    # Prefer measured functions at equal header cost. Discovery has already
    # ordered the remaining ties by source size and file identity.
    missing, headers = dependency_cost(plan['units'][key], plan['files'], policy.live)
    level = auto_evidence.draft_support(policy.config, policy.evidence, plan)['correspondence']
    remaining = len(plan.get('remainder', ())) if getattr(policy, 'scope', None) is not None else 0
    graph = getattr(policy, 'graph', {})
    items = plan.get('remainder', ())
    if getattr(policy, 'random_seed', None) is not None:
        compiled = observed_headers(policy, plan['units'][key], plan['files'])
        rows = [dict(i, unresolved=missing, compiled_headers=compiled,
                     needed_by=getattr(policy, 'providers', {}).get(key)) for i in items]
        sample_files(policy, rows, {}, {})
        return (2, *min(map(rank, rows), default=(False, False, 3, True, 0)))
    hardest = max((graph.get(i['symbol']) for i in items), key=graph_rank, default=None)
    return (2, *rank(dict(needed_by=getattr(policy, 'providers', {}).get(key),
                          independent=bool(items) and all(independent(policy, i['symbol']) for i in items),
                          remaining=remaining, graph=hardest,
                          unresolved=missing, headers=headers, correspondence=level,
                          calls=None, size=float('inf'), symbol=key))[:-1])


def completion(rows, mapped=False, hint=None):
    """Count unfinished mapped bodies and other checks on the same queue object."""
    if mapped:
        return dict(remaining=0, unverified=0, unit_gaps=0)
    states = Counter(row['state'] for row in rows)
    remaining = len(rows)-states['exact']
    gaps = None
    keys = ('different', 'missing', 'extra', 'unverified')
    counts = hint.get('counts') if isinstance(hint, dict) else None
    if (rows and isinstance(counts, dict) and hint.get('object_sha256')
            and all(r.get('object_sha256') == hint['object_sha256'] for r in rows)
            and all(type(counts.get(k)) is int and counts[k] >= 0 for k in keys)):
        gaps = max(0, sum(counts[k] for k in keys)-remaining)
    return dict(remaining=remaining, unverified=states['unverified'], unit_gaps=gaps)


def rank_types(queues):
    """Use matching dependency hashes across queues, including finished consumers."""
    from . import auto_type_plan
    items = [i for q in queues for i in q.plan['pilot']+q.plan['remainder']]
    counts = auto_type_plan.rank(dict(pilot=[], remainder=items),
                                 {k: v for q in queues for k, v in q.rows.items()})
    for queue in queues:
        queue.type_consumers = counts
        for row in queue.ready:
            row['type_consumers'] = counts.get(row['symbol'], 0)
        queue.ready.sort(key=rank)


def compiler_only(plan):
    return bool(plan.get('provisional_owner') or plan.get('console_family'))


def hold_repairs(queues, trials):
    """Keep fresh reservations off private edits and their readers until the next production check."""
    accepted = [t for t in trials if t['status'] == 'accepted']
    if not accepted:
        return False
    owners = {t['unit'] for t in accepted}
    owners.update(key for t in accepted for key in t.get('owners', ()))
    paths = {path for t in accepted for path in t.get('headers', ())}
    symbols = {sid for t in accepted for sid in t.get('members', ())}
    for q in queues:
        paths.update(path for key, path in q.plan['units'].items() if key in owners)
        symbols.update(i['symbol'] for i in q.plan['pilot'] + q.plan['remainder'] if i['unit'] in owners)
    for q in queues:
        # A queue has a single snapshot and writer, even for a multi-file continuation.
        # Hold the queue through refreshes by the issue board and callee hint updates.
        direct = getattr(q.policy, 'direct', {})
        if (not owners.isdisjoint(q.plan['units']) or not paths.isdisjoint(q.state['files'])
                or not symbols.isdisjoint(q.rows)
                or any(not symbols.isdisjoint(direct.get(sid, ())) for sid in q.rows)):
            q.settling = True
            q.refresh()
    return True


@dataclass
class Queue:
    view: object
    plan: dict
    state: dict
    policy: Policy
    dispatched: int = 0
    settling: bool = False

    def __post_init__(self):
        self.root = auto_plan.folder(self.view)
        self.base = auto.read(self.root/'baseline.json')
        if (self.plan['profile'] != self.policy.profile or self.base['plan'] != digest(self.plan)
                or self.state['baseline'] != digest(self.base)):
            raise ReconError('inconsistent scheduling inputs')
        self.worked = set()
        self.retained = set()
        self.guided = {}
        self.refresh()

    def refresh(self):
        state, plan = self.state, self.plan
        self.rows = auto.latest(self.root, self.base, state)
        from . import auto_emission
        held = auto_emission.held(self)
        batch = state.get('batch')
        self.replay = batch['symbols'] if batch and batch['phase'] not in state.get('checked', []) else []
        self.interrupted = bool(INTERRUPTED.intersection(state))
        reserved = batch.get('guided', {}) if self.replay else {}
        if reserved and (len(self.replay) != 1 or set(reserved) != set(self.replay)):
            raise ReconError('invalid saved instruction retry')
        if compiler_only(plan) and (self.replay or self.interrupted):
            raise ReconError('unexpected worker history in local compiler trial')
        self.blockers, self.retries, self.runnable_retries = {}, {}, set()
        active = {state[k].get('symbol') for k in ('active', 'paused', 'pending') if k in state}
        self.deferred, self.ready = {}, []
        pending = []
        for item in plan['pilot']+plan['remainder']:
            sid = item['symbol']
            row = self.rows[sid]
            job = state['finished'].get(sid)
            if row['state'] == 'exact':
                continue
            if compiler_only(plan):
                self.deferred[sid] = ('generated console bindings require local comparison' if plan.get('console_family')
                                      else 'provisional file boundary requires local comparison')
                continue
            if sid not in active and self.policy.covered.get(sid) == item['unit']:
                self.deferred[sid] = 'verified in production'
                continue
            if sid in held and sid not in active and sid not in self.replay:
                self.deferred[sid] = auto_emission.HELD
                if job:
                    self.blockers[sid] = dict(auto_blockers.classify(row=row, report=job), unit=item['unit'])
                continue
            if row['state'] != 'different' or job:
                blocker = auto_blockers.classify(row=row, report=job)
                self.blockers[sid] = dict(blocker, unit=item['unit'])
                why = auto_blockers.retry(self.view, plan, item, row, state, self.policy.evidence)
                if not why and sid in self.retained and sid not in state.get('retried', {}):
                    from . import auto_retained
                    if auto_retained.eligible(self, item):
                        why = auto_retained.REASON
                if sid in reserved or (not why and sid in self.guided):
                    from . import auto_guided
                    if sid not in state.get('retried', {}):
                        saved = reserved.get(sid, self.guided.get(sid))
                        if auto_guided.eligible(self, item) and saved == auto_guided.stamp(self, sid):
                            why = auto_guided.REASON
                        elif sid in reserved:
                            raise ReconError('changed saved instruction retry')
                if not why:
                    continue
                self.retries[sid] = why
            pending.append(item)
        assignments = getattr(self.view, 'issue_owners', {})
        for sid in self.blockers:
            if sid in assignments and assignments[sid] != sid and sid not in active and sid not in self.replay:
                self.deferred[sid] = 'shared blocker assigned to '+assignments[sid]
        self.holds = defaultdict(list)
        progress = {}
        if self.policy.scope is not None:
            grouped = defaultdict(list)
            for item in plan['pilot']+plan['remainder']:
                key, sid = item['unit'], item['symbol']
                if self.policy.covered.get(sid) == key:
                    continue
                grouped[key].append(self.rows[sid])
                if sid in held:
                    continue
                if (key not in self.policy.mapped and self.rows[sid]['state'] != 'exact'
                        and state['finished'].get(sid, {}).get('status') == 'parked'):
                    self.holds[key].append(sid)
            progress = {k: completion(rows, k in self.policy.mapped, state.get('unit_counts', {}).get(k))
                        for k, rows in grouped.items()}
        owners = {}
        for item in pending:
            key, sid = item['unit'], item['symbol']
            if plan.get('destructor_family'):
                self.deferred[sid] = 'compiler variants require full source comparison'
                continue
            fresh = sid not in active and sid not in self.replay
            if fresh and self.settling:
                self.deferred[sid] = 'waiting for production comparison of local repair'
                continue
            if fresh and self.policy.owners is not None and key not in self.policy.owners:
                self.deferred[sid] = 'outside selected owners'
                continue
            # Give a blocked file one fresh sibling per pass. A second
            # unresolved parked body stops the fallback across passes until
            # a repair succeeds. A saved batch or earned retry is independent.
            fallback = fresh and key in self.holds and sid not in self.retries
            refill = fallback and sid in getattr(self.policy, 'refill', ())
            if fallback and (key in self.worked or len(self.holds[key]) >= 2 and not refill):
                self.deferred[sid] = 'waiting for parked functions '+', '.join(self.holds[key])
                continue
            if key not in owners:
                owners[key] = self.policy.owner(self.view, plan, key, self.rows[sid])
            cost, reason = owners[key]
            if reason and sid not in active:
                self.deferred[sid] = reason
                self.blockers[sid] = dict(auto_blockers.classify(reason), unit=key)
                continue
            # Resolve independent gates even while an issue belongs to a peer.
            # Otherwise a blocked owner can suppress the only runnable retry.
            if sid in self.retries:
                self.runnable_retries.add(sid)
            if sid in self.deferred:
                continue
            support = auto_evidence.strength(self.view, self.policy.evidence, item)
            attempts = getattr(self.policy, 'near_match_attempts', 0)
            if fresh and attempts and loop.near_match(self.rows[sid]):
                support['near_match_attempts'] = attempts
            if sid in self.guided and self.retries.get(sid):
                support['guided'] = self.guided[sid]
            if fallback:
                support = dict(support, parked_siblings=self.holds[key],
                               baseline_percentage=self.rows[sid].get('percentage', 0))
            if refill:
                support['refill'] = True
            if fresh and (history := getattr(self.policy, 'yields', None)):
                support['yield_estimate'] = history.estimate(item['size'], sid in self.retries,
                                                             self.rows[sid].get('percentage', 0))
            if 'compiled_headers' in cost:
                support['compiled_headers'] = cost['compiled_headers']
            if self.policy.providers.get(key) and (score := provider_yield(self.policy, key)):
                support['weak_yield'] = score
            self.ready.append(dict(item, source=plan['units'][key], unresolved=cost.get('unresolved'),
                                   headers=cost.get('headers'), needed_by=self.policy.providers.get(key, []),
                                   retry=self.retries.get(sid), **progress.get(key, {}), **support))
        self.policy.index(self.ready)
        from . import auto_predecessors
        predecessors = auto_predecessors.demand(self) if self.ready else {}
        for item in self.ready:
            if size := predecessors.get(item['symbol']):
                item['predecessor_bytes'] = size
            impact = getattr(self.view, 'issue_priority', {}).get(item['symbol'])
            if impact:
                item['issue_impact'] = impact
            if unlocked := getattr(self.view, 'issue_bytes', {}).get(item['symbol']):
                item['issue_bytes'] = unlocked
            if item['symbol'] in self.policy.graph:
                item['graph'] = self.policy.graph[item['symbol']]
                notes = getattr(self.view, 'exact_callees', {}).get(item['symbol'], ())
                item['independent'] = independent(self.policy, item['symbol'], notes)
            item['calls'] = self.policy.calls.get(item['symbol'])
            item['type_consumers'] = getattr(self, 'type_consumers', {}).get(item['symbol'], 0)
        if getattr(self.policy, 'random_seed', None) is not None:
            finished = Counter(i['unit'] for i in plan['pilot']+plan['remainder']
                               if i['symbol'] in state['finished'])
            sample_files(self.policy, self.ready, getattr(self.view, 'exact_callees', {}), finished)
        self.ready.sort(key=rank)

    def priority(self):
        if self.interrupted:
            return (0,)
        if self.replay:
            return (1,)
        return (2, *rank(self.ready[0]))

    def eligible(self):
        return self.interrupted or bool(self.replay or self.ready)


def _select(available, remaining, resume_only):
    """A saved batch or interruption always takes precedence, by itself."""
    first = available[0]
    width = getattr(first.view, 'parallel_jobs', 1)
    if first.interrupted or first.replay or resume_only or width <= 1:
        return [first]
    if not first.ready[0].get('parked_siblings'):
        # Re-evaluate ordinary work before using any remaining parallel slots.
        available = [q for q in available if not q.ready[0].get('parked_siblings')]
    # Avoid parallel guesses on the same expensive signature. Once several
    # owners stalled, explore a single body only after other offers run out.
    if first.ready[0].get('sample', {}).get('parked_owners'):
        return [first]
    selected, families = [], set()
    for q in available:
        sample = q.ready[0].get('sample', {})
        family = sample.get('family')
        if sample.get('parked_owners') or family and family in families:
            continue
        selected.append(q)
        if family:
            families.add(family)
        if len(selected) == width or len(selected) == remaining:
            break
    roots, owners, symbols = set(), set(), set()
    for q in selected:
        # Never race two writers for a queue, compilation unit or function.
        if q.root in roots or owners.intersection(q.plan['units']) or symbols.intersection(q.rows):
            raise ReconError('overlapping automatic queues')
        roots.add(q.root)
        owners.update(q.plan['units'])
        symbols.update(q.rows)
    return selected


def _process(work, image, cancelled=None):
    q, rows, group, limit = work
    view = q.view
    dependencies = {}
    if not q.interrupted and not q.replay and _sampled_production(q.policy):
        selected = {i['symbol'] for i in group[1]} - q.retries.keys() - q.state.get('retried', {}).keys()
        for row in q.ready:
            pending = row.get('sample', {}).get('pending')
            if (row['symbol'] in selected and not row.get('retry') and pending is not None
                    and pending >= HEAVY_DEPENDENCIES):
                dependencies[row['symbol']] = pending
    prompt_facts = {}
    if q.plan['profile'].get('program') == auto_plan.PROGRAM:
        notes = getattr(view, 'exact_callees', {})
        for item in group[1]:
            sid = item['symbol']
            graph = q.policy.graph.get(sid) or {}
            prompt_facts[sid] = dict(
                fresh=not (q.interrupted or q.replay or sid in q.retries or sid in q.state.get('retried', {})
                           or q.policy.owners is not None),
                open_dependencies=_pending(q.policy, item, notes.get(sid, ())),
                indirect=graph.get('indirect'))
    if cancelled is not None or dependencies or prompt_facts:
        view = copy(view)
    if prompt_facts:
        view.automatic_prompt_facts = prompt_facts
    if dependencies:
        view.automatic_dependencies = dependencies
    if cancelled is not None:
        view.automatic_cancelled = cancelled
    before = auto_retries.completed(q.state)
    try:
        result = auto.process(view, q.plan, image, rows, q.state, [group], limit,
                              deferred=q.deferred, retries=q.retries)
    except BaseException:
        if cancelled is not None:
            cancelled.set()
        raise
    completed = auto_retries.completed(q.state)-before
    if completed:
        q.worked.update(item['unit'] for item in group[1] if item['symbol'] in q.state['finished'])
    q.dispatched += completed
    return completed, result.get('stopped')


def _run_batch(batch, image):
    if len(batch) == 1:
        return [_process(batch[0], image)]
    cancelled = threading.Event()
    with ThreadPoolExecutor(max_workers=len(batch)) as pool:
        try:
            futures = [pool.submit(_process, work, image, cancelled) for work in batch]
            return [future.result() for future in futures]
        except BaseException:
            # Signal handlers run on the coordinator thread. Let workers save
            # received answers and drain before releasing the coordinator lock.
            cancelled.set()
            raise


def dispatch(queues, image, limit, *, resume_only=False):
    """One writer per isolated queue. Ranking and production stay on the coordinator."""
    from . import auto_emission, auto_extend, auto_refill
    if (queues and not resume_only and not hasattr(queues[0].policy, 'emission_budget')
            and (getattr(queues[0].policy, 'refill_offers', None)
                 or any(auto_emission.enabled(queues[0].view, k) for k in ('repair', 'positions')))):
        queues[0].policy.emission_budget = auto_emission._budget(queues[0].policy, 8)
    count = 0
    while limit is None or count < limit:
        if queues:
            family_history(queues[0].policy, queues)
        available = sorted((q for q in queues if q.eligible()), key=Queue.priority)
        if not available:
            # Only replace an exhausted wave that spent no paid slot.
            if queues and not count and not resume_only and auto_refill.replace(queues, image):
                continue
            break
        remaining = None if limit is None else limit-count
        capacity = getattr(available[0].view, 'automatic_remaining', None)
        if capacity and not (available[0].interrupted or available[0].replay):
            unused = capacity()
            if unused <= 0:
                break
            remaining = unused if remaining is None else min(remaining, unused)
        selected = _select(available, remaining, resume_only)
        first = selected[0]
        exploring = (not first.interrupted and not first.replay
                     and first.ready[0].get('sample', {}).get('parked_owners'))
        if not resume_only and auto_emission.settle(queues, selected, image):
            if getattr(getattr(queues[0].policy, 'recompilations', None), 'pending', False):
                break
            continue
        replays = getattr(queues[0].policy, 'recompilations', None)
        if (not resume_only and not first.interrupted and not first.replay and getattr(replays, 'deferred', None)
                and any(q.ready[0]['symbol'] in replays.deferred.get(q.root, {}).values() for q in selected)):
            # An independently earned retry can become ready after refill. Its
            # local comparison still has priority over the paid reservation.
            replays.flush(selected, image)
            if replays.pending:
                break
            auto_refill.bind(queues[0].policy, queues)
            if board := getattr(queues[0].policy, 'board', None):
                board.refresh()
            continue
        if any(auto.paused(q.view) for q in selected):
            return count, 'pause file'
        batch = []
        for q in selected:
            rows, q.state = auto.initialize(q.view, q.plan)
            q.refresh()
            if q.interrupted and not q.replay:
                raise ReconError('interrupted job without a saved batch')
            if resume_only and not q.replay:
                return count, None
            if not q.eligible():
                continue
            if len(selected) > 1 and (q.replay or q.interrupted):
                raise ReconError('queue changed during automatic selection')
            # Refresh production holds after each new function. A previously
            # saved batch keeps its original replay and reservation rules.
            bound = 1 if len(selected) > 1 or (q.policy.scope is not None and not q.replay) else remaining
            size = len(q.ready) if bound is None else bound
            if not q.replay and size > 1:
                others = [other for other in available if other is not q and other.ready]
                if others:
                    threshold = min(rank(other.ready[0]) for other in others)
                    size = min(size, sum(rank(i) < threshold for i in q.ready))
            groups = auto_extend.batches(q.root, q.plan, q.base, q.state,
                                         size=max(1, min(3, size)), ready=q.ready)
            group = next(groups)
            if not q.replay and q.ready and (sample := q.ready[0].get('sample')):
                log('Sampled', group[1][0]['symbol'], 'seed', q.policy.random_seed,
                    'open dependencies', sample['pending'], flush=True)
            batch.append((q, rows, group, bound))
        if not batch:
            continue
        from . import rea_queue
        rea_queue.before_workers(batch)
        if any(auto.paused(q.view) for q in selected):
            return count, 'pause file'
        if not resume_only and getattr(replays, 'capture', None):
            replays.capture(batch)
        results = _run_batch(batch, image)
        count += sum(n for n, _ in results)
        stopped = next((why for _, why in results if why), None)
        if stopped or resume_only:
            return count, stopped
        for q, *_ in batch:
            q.refresh()
        if (board := getattr(queues[0].policy, 'board', None)) is not None:
            board.after_batch(batch, image)
        if (replays := getattr(queues[0].policy, 'recompilations', None)) is not None:
            # A local declaration repair or an integrated sibling can invalidate
            # a parked comparison between two paid batches in the same pass.
            previous = len(replays.trials)
            replays.run([q for q, *_ in batch], image)
            if any(t['status'] == 'accepted' for t in replays.trials[previous:]):
                auto_refill.bind(queues[0].policy, queues)
                if board:
                    board.refresh()
            if replays.pending:
                break
        if exploring:
            break
    return count, None
