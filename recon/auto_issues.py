"""Coordinate shared blockers from measured queue records under the run lock."""
from collections import Counter, defaultdict
import re

from . import auto, auto_blockers, auto_evidence, auto_issue_keys, auto_issue_notes, auto_retries, build, calibration
from .config import ReconError
from .util import atomic_json, digest, file_hash


PATH = auto_evidence.FOLDER+'/blockers.json'


def _snapshot(q, stamp):
    if not isinstance(stamp, str) or not re.fullmatch(r'[0-9a-f]{64}', stamp):
        return None
    path = build.tree_path(q.root/'checks', stamp+'.json')
    if path.resolve() != path or not path.is_file():
        return None
    saved = auto.read(path)
    if digest(saved) == stamp and saved.get('plan') == digest(q.plan):
        return saved['results']


def _finding(q, item, trial, issue, header, before):
    """A request or a matching function alone cannot establish a shared header."""
    sid = item['symbol']
    if (not header or q.interrupted or q.replay or q.rows[sid]['state'] != 'exact'
            or trial.get('status') != 'accepted' or trial.get('state') != 'exact'
            or trial.get('symbol') != sid or header not in trial.get('headers', [])):
        return
    path = '/checkout/'+header
    old = before['dependencies'][path]['sha256']
    new = q.state['files'].get(header)
    candidate = dict(issue=issue, provider=sid, unit=item['unit'], header=header, sha256=new,
                     previous_sha256=old)
    if old == new or not auto_issue_notes.verified([candidate], before):
        return
    prior = _snapshot(q, trial.get('before_snapshot'))
    if not prior or prior[sid]['dependencies'].get(path) != dict(path=path, sha256=old):
        return
    receipt = _snapshot(q, trial.get('snapshot'))
    if not receipt or receipt[sid]['state'] != 'exact' or item['unit'] not in trial['owners']:
        return
    measured = {i['symbol']: receipt[i['symbol']] for i in q.plan['pilot']+q.plan['remainder']
                if i['unit'] in trial['owners']}
    if digest(measured) != trial.get('measured'):
        return
    pin = dict(path=path, sha256=new)
    if any(row['dependencies'].get(path) != pin for row in (receipt[sid], q.rows[sid])):
        return
    source = build.tree_path(q.root/'current', header)
    if source.resolve() == source and source.is_file() and file_hash(source) == new:
        return candidate


def _entries(q, policy):
    trials = defaultdict(list)
    for trial in q.state.get('type_trials', {}).values():
        trials[trial['symbol']].append(trial)
    for item in q.plan['pilot']+q.plan['remainder']:
        sid = item['symbol']
        report = q.state['finished'].get(sid, {})
        for retry in auto_retries.history(q.state, sid):
            if report.get('status') == 'parked' and report.get('header_request'):
                break
            previous = retry.get('report', {})
            if previous.get('status') == 'parked':
                report = previous
        blocker = q.blockers.get(sid)
        if not blocker and report.get('status') != 'parked':
            continue
        row = q.rows[sid]
        closed = row['state'] == 'exact' or policy.covered.get(sid) == item['unit']
        if closed and report.get('status') != 'parked':
            continue
        kind = (auto_blockers.classify(row=row, report=report)['kind']
                if report.get('status') == 'parked' else blocker['kind'])
        # Use the inputs the request actually saw, even after a subsequent repair.
        candidates = [row]
        for trial in trials[sid]:
            if trial.get('status') == 'accepted' and trial.get('before_snapshot'):
                old = _snapshot(q, trial['before_snapshot'])
                if old:
                    candidates.append(old[sid])
        candidates.append(q.base['results'][sid])
        for before in candidates:
            key, label, header = auto_issue_keys.identify(item, before, report, kind)
            if header:
                break
        issue = digest([policy.profile, kind, key])
        proofs = []
        if closed and header:
            for trial in trials[sid]:
                try:
                    proof = _finding(q, item, trial, issue, header, before)
                except (OSError, KeyError, TypeError, ValueError, ReconError):
                    continue
                if proof:
                    proofs.append(proof)
        member = dict(symbol=sid, unit=item['unit'], source=q.plan['units'][item['unit']],
                      state='verified' if closed else 'waiting', trials=len(trials[sid]))
        if header:
            member['header_sha256'] = next(dep['sha256'] for dep in before['dependencies'].values()
                                            if dep != 'kit' and dep['path'].removeprefix('/checkout/') == header)
        yield issue, label, kind, header, member, proofs


class Board:
    """Only queue checkpoints are authoritative. Saved summaries never grant work or credit."""

    def __init__(self, policy, queues):
        self.policy = policy
        self.queues = queues
        self.refresh()

    def refresh(self):
        groups = {}
        spans = {}
        lookup = self.lookup = {}
        for q in self.queues:
            for item in q.plan['pilot']+q.plan['remainder']:
                address, size = item.get('address'), item.get('size')
                if (type(address) is int and address >= 0 and type(size) is int and size > 0
                        and item['symbol'] not in self.policy.covered):
                    spans[item['symbol']] = (address, size)
            for key, label, kind, header, member, proofs in _entries(q, self.policy):
                sid = member['symbol']
                if sid in lookup:
                    raise ReconError('duplicate symbol in blocker ledger')
                lookup[sid] = q
                issue = groups.setdefault(key, dict(id=key, kind=kind, label=label, header=header,
                                                    next=auto_blockers.ACTIONS[kind], members=[], findings=[]))
                issue['members'].append(member)
                issue['findings'].extend(proofs)
        owners, priorities, notes, self.knowledge = {}, {}, {}, []
        for issue in groups.values():
            members = issue['members']
            members.sort(key=lambda m: m['symbol'])
            waiting = [m for m in members if m['state'] == 'waiting']
            issue['impact'] = len(waiting)
            # Original ranges overlap for aliases. Sum each byte only once per dependency.
            issue['blocked_bytes'] = calibration.unique_bytes(
                spans[m['symbol']] for m in waiting if m['symbol'] in spans)
            issue['owner'] = None
            issue['status'] = 'open' if waiting else 'closed'
            findings = issue['findings']
            findings.sort(key=lambda note: note['provider'])
            # Conflicting verified versions cannot notify another queue.
            if len({p['sha256'] for p in findings}) > 1:
                issue['status'] = 'conflict'
            elif findings:
                self.knowledge.append(findings[0])
                if waiting:
                    issue['status'] = 'rechecking'
                for m in waiting:
                    sid = m['symbol']
                    available = auto_issue_notes.verified(findings, lookup[sid].rows[sid])
                    if available:
                        notes[sid] = available[:1]
                        m['notification'] = available[0]['provider']
                        priorities[sid] = len(waiting)
            if not waiting:
                continue

            def order(m):
                sid = m['symbol']
                q = lookup[sid]
                eligible = self.policy.scope is None or m['unit'] in self.policy.scope
                return (sid not in q.replay, not eligible, sid not in q.runnable_retries,
                        sid in q.state.get('retried', {}), m['trials'], sid)

            chosen = issue['owner'] = min(waiting, key=order)['symbol']
            if len(waiting) > 1 and issue['status'] != 'rechecking':
                priorities[chosen] = len(waiting)
                owners.update((m['symbol'], chosen) for m in waiting)
        self.issues = sorted(groups.values(), key=lambda g: (-g['blocked_bytes'], -g['impact'], g['id']))
        self.byte_priorities = {m['symbol']: g['blocked_bytes'] for g in self.issues
                                for m in g['members'] if m['symbol'] in priorities}
        self.notes = notes
        self.owners = owners
        self.priorities = priorities
        self._bind()

    def _bind(self):
        for q in self.queues:
            view = q.view
            changes = dict(issue_owners=self.owners, issue_priority=self.priorities,
                           issue_bytes=self.byte_priorities, issue_notes=self.notes)
            changed = any(getattr(view, k, {}).get(sid) != v.get(sid) for k, v in changes.items()
                          for sid in q.rows)
            for name, value in changes.items():
                setattr(view, name, value)
            view.issue_skipped = set()
            view.issue_knowledge = self.knowledge
            if changed:
                q.refresh()

    def summary(self, owner_issues=None):
        from . import auto_owner_issues
        result = dict(issues=len(self.issues), shared=sum(len(g['members']) > 1 for g in self.issues),
                      waiting=sum(g['impact'] for g in self.issues), notified=len(self.notes),
                      status=dict(Counter(g['status'] for g in self.issues)))
        if owner_issues is None:
            owner_issues = auto_owner_issues.collect(self.policy, self.queues)
        if owner_issues:
            units = {m['unit'] for group in owner_issues for m in group['members']}
            result.update(owner_issues=len(owner_issues), affected_units=len(units),
                          shared_owner_issues=sum(g['impact'] > 1 for g in owner_issues))
        return result

    def save(self):
        from . import auto_issue_tasks, auto_owner_issues
        config = self.policy.config
        owner_issues = auto_owner_issues.collect(self.policy, self.queues)
        doc = dict(version=1, profile=digest(self.policy.profile), program=self.policy.profile['program'],
                   program_sha256=self.policy.profile['program_sha256'], summary=self.summary(owner_issues),
                   checkpoints={q.root.name: q.state.get('snapshot') for q in self.queues},
                   issues=self.issues, owner_issues=owner_issues)
        tasks = [task for task, *_ in auto_issue_tasks.tasks(self, report_skips=True)]
        if tasks:
            doc['repair_tasks'] = tasks
            doc['summary']['repair_tasks'] = dict(Counter(t['status'] for t in tasks))
        atomic_json(auto_evidence._path(config, PATH), dict(doc, checksum=digest(doc)))
        return dict(path=PATH, summary=doc['summary'], shared=[g for g in self.issues if len(g['members']) > 1],
                    owner_issues=owner_issues)

    def handoff(self, exhausted, remaining):
        """Lend an exhausted local repair turn to a waiting queue in this pass only."""
        owners = {self.owners[s] for s in exhausted if self.owners.get(s) == s}
        for owner in sorted(owners):
            members = [s for s, assigned in self.owners.items() if assigned == owner]
            choices = [sid for sid in members if getattr(self.lookup[sid].view, 'pool_unit', None) in remaining
                       and self.lookup[sid].rows[sid]['state'] == 'different']
            if choices:
                chosen = min(choices, key=lambda sid: (remaining.index(self.lookup[sid].view.pool_unit), sid))
                self.priorities[chosen] = self.priorities.pop(owner)
                if owner in self.byte_priorities:
                    self.byte_priorities[chosen] = self.byte_priorities.pop(owner)
                self.owners.update(dict.fromkeys(members, chosen))

    def replay(self, q, image):
        from . import auto_issue_replay
        for item in q.plan['pilot']+q.plan['remainder']:
            for note in self.notes.get(item['symbol'], []):
                trial = auto_issue_replay.replay(q, item, note, self.lookup[note['provider']], image)
                if trial:
                    return trial

    def escalate(self, image, limit):
        """Check repeated declaration blockers before reserving further worker jobs."""
        from . import auto_issue_tasks
        trials = auto_issue_tasks.run(self, image, limit)
        service = getattr(self.policy.config, 'class_service', None)
        if service and len(trials) < limit and image is not None:
            extra = auto_issue_tasks.declarations(self, image, service.proposals(), limit-len(trials))
            if extra:
                self.refresh()
                trials.extend(extra)
        return trials

    def after_batch(self, batch, image):
        """Combine parallel worker reports before spending a local trial on a parked batch."""
        from . import auto_repair
        self.refresh()
        for q, _, (_, group), _ in batch:
            if not any(q.state['finished'].get(i['symbol'], {}).get('status') == 'parked' for i in group):
                continue
            if auto.paused(q.view):
                break
            if not self.replay(q, image):
                _, trials = auto_repair.repair(q.view, q.plan, image, q.state, q.rows, 1)
                if not trials:
                    continue
                q.refresh()
            self.refresh()
