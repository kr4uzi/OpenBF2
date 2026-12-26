"""Run bounded function jobs against a frozen source population in private state."""
from collections import Counter
from hashlib import sha256
import json
import os
from pathlib import Path

from . import assessment, auto_camera, auto_checks, auto_plan, auto_retries, auto_slots, build, comparison, loop, rea, workers
from .config import ReconError
from .output import status as log
from .util import atomic_bytes, atomic_json, digest, file_hash


def read(path):
    return json.loads(path.read_bytes())


class Candidate(comparison.Unit):
    automatic_worker = True

    def __init__(self, config, plan, item, original):
        self.plan = plan
        self.item = item
        self.before = original
        self.misses = {}
        source = self.source_root_for(config)/plan['units'][item['unit']]
        marker = plan['description']['units'][item['unit']]['bodies'][item['symbol']]
        header = source.with_suffix('.h')
        declaration = auto_slots.declarations(source.read_text(), marker, header.read_text() if header.exists() else '')
        task = dict(profile=auto_plan.STUDY, experiment=auto_plan.EXPERIMENT, unit=item['unit'],
                    symbol=item['symbol'], declarations=declaration)
        super().__init__(config, task, pilot=True)
        if self.runtime is None and 'runtime' in original and getattr(config, 'pool_unit', None):
            self.runtime = auto_plan.pool_runtime(config, plan, self.original, self.unit)
            proof = auto_plan.stream_units.runtime_proof(self.original, self.runtime, original)
            self.identity['runtime'] = dict(unit=auto_plan.stream_stage.RUNTIME, object_sha256=proof['object_sha256'])
        headers = ((name, build.tree_path(self.source_root, name).read_text())
                   for name in sorted(self.inputs) if name.endswith('.h')
                   and '/checkout/'+name in original['dependencies'])
        body = self.body()
        sid = item['symbol']
        if sid in plan.get('seeds', {}):
            key = plan['seeds'][sid]
            earlier = build.tree_path(auto_plan.folder(config)/'seeds', key).read_bytes()
            if sha256(earlier).hexdigest() != key:
                raise ReconError('changed retained body '+sid)
            self.prior_body = (dict(prior=plan['parent'], sha256=key), earlier)
            body += b'\n'+earlier
        self.task['declarations'] += auto_slots.dependency_hints(body.decode(), headers, declaration)
        if sid in plan.get('hints', {}):
            self.task['declarations'] += '// '+plan['hints'][sid]+'\n'
        self.task['declarations'] += (
            '// Use the declared types and ordinary C++98 expressions. Avoid raw offset or vtable calls.\n'
            '// Request missing declarations. Do not invent unreachable debug code or padding.\n'
            '// Prefer typed accessors. Do not add unused buffers or volatile casts to force stack layout.\n')
        if self.description_hash != digest(plan['description']):
            raise ReconError('changed queue build description')

    def class_examples(self):
        from . import auto_class_examples
        return auto_class_examples.context(self)

    def cross_context(self):
        from . import auto_evidence, auto_header_pool, auto_issue_notes, auto_refill, auto_type_plan
        links = auto_evidence.worker_links(self.config, self.profile, self.item, self.source, self.body())
        hints = auto_type_plan.hints(self.config, self.plan, self.item, self.before, image=self.original)
        notes = auto_issue_notes.hints(self.config, self.item, self.before)
        support = auto_refill.hints(self.config, self.item)
        if service := getattr(self.config, 'class_service', None):
            support += service.hints(self.item)
        sizes = ''
        if 'profile' in self.plan and 'prototype' in self.item:
            sizes = auto_header_pool.hints(self.config, self.plan['profile'], self.item,
                                           self.before.get('dependencies', {}))
        return links + ('\n'+hints if hints else '') + ('\n'+notes if notes else '') + support + sizes

    def analysis_context(self, *, code_limit, limit):
        return rea.worker_section(self.config, self.profile, self.item,
                                  code_limit=code_limit, limit=limit)

    @staticmethod
    def source_root_for(config):
        return auto_plan.folder(config)/'current'

    @property
    def source_root(self):
        return self.source_root_for(self.config)

    def description_path(self):
        return self.source_root/'targets'/self.program/'build.json'

    def select(self):
        if read(auto_plan.folder(self.config)/'plan.json') != self.plan:
            raise ReconError('changed automatic plan')
        profile = dict(self.plan['profile'], unit_name=Path(self.plan['units'][self.unit]).name)
        experiment = self.plan.get('experiments', {}).get(self.unit)
        if experiment:
            profile.update(runtime_spec=profile['spec'], spec=experiment,
                           fingerprint=digest([profile['fingerprint'], self.unit, experiment]))
        return profile

    def measure(self, replacements=None):
        if not replacements:
            if self.before['source_sha256'] != self.inputs[self.source]:
                self.before = super().measure()
            return self.before.copy()
        if set(replacements) != {self.source}:
            return super().measure(replacements)
        key = sha256(replacements[self.source]).hexdigest()
        if key == self.before['source_sha256'] or key in self.misses:
            self.check_inputs()
            result = self.misses.get(key, self.before).copy()
            result['worker_note'] = 'Identical source already measured. Try a different expression or request a declaration.'
            return result
        measured = super().measure(replacements)
        # Every potential acceptance must still rebuild, including the final replay.
        if measured['state'] != 'exact':
            self.misses[key] = measured.copy()
        return measured


def recover(root, plan, state):
    """Resolve a crash on either side of an atomic replacement without another model call."""
    if 'pending_type' in state:
        from . import auto_repair
        auto_repair.recover(root, plan, state)
    pending = state.get('pending')
    if not pending:
        return
    name = pending['source']
    target = build.tree_path(root/'current', name)
    if name not in plan['units'].values() or target.resolve() != target:
        raise ReconError('invalid pending source')
    if file_hash(target) == state['files'][name]:
        content = (root/'next.cpp').read_bytes()
        if sha256(content).hexdigest() != pending['after']:
            raise ReconError('damaged pending body')
        atomic_bytes(target, content)
    if file_hash(target) != pending['after']:
        raise ReconError('source changed during isolated integration')
    state['files'][name] = pending['after']
    if 'snapshot' in pending:
        state['snapshot'] = pending['snapshot']
        if 'assertions' in pending:
            state['assertions'] = pending['assertions']
    else:
        state['finished'][pending['symbol']] = pending['report']
        state.pop('active', None)
        state.pop('paused', None)
    del state['pending']
    atomic_json(root/'run.json', state)
    (root/'next.cpp').unlink(missing_ok=True)


def integrate(unit, state, report):
    best = report['best']
    root = auto_plan.folder(unit.config)
    folder = unit.config.root/'state/comparisons'/best['context']/best['candidate']
    body = (folder/'body').read_bytes()
    after = read(folder/'comparison.json')
    if (sha256(body).hexdigest() != best['candidate'] or digest(after) != best['report']
            or after['state'] != 'exact' or report['status'] != 'exact'
            or after.get('regressions') or assessment.regressions(unit.before, after)):
        raise ReconError('isolated acceptance evidence changed')
    content = unit.body(body)
    if sha256(content).hexdigest() != after['source_sha256']:
        raise ReconError('different source from the fresh comparison')
    unit.check_inputs()
    atomic_bytes(root/'next.cpp', content)
    state['pending'] = dict(source=unit.source, symbol=unit.task['symbol'], after=after['source_sha256'],
                            report=report)
    atomic_json(root/'run.json', state)
    recover(root, unit.plan, state)


def initialize(config, plan):
    root = auto_plan.folder(config)
    path = root/'run.json'
    base = read(root/'baseline.json')
    if base['plan'] != digest(plan):
        raise ReconError('queue baseline belongs to another plan')
    if (root/'current').resolve() != root/'current':
        raise ReconError('linked automatic working folder')
    if not path.exists():
        tree = root/'current'
        if any(plan['files'].get(name) != value for name, value in comparison.source_inputs(tree).items()):
            raise ReconError('unexpected initial source tree')
        for name in plan['files']:
            atomic_bytes(tree/name, (root/'baseline'/name).read_bytes())
        atomic_json(tree/'targets'/auto_plan.PROGRAM/'build.json', plan['description'])
        atomic_json(path, dict(baseline=digest(base), files=plan['files'], finished={}))
    state = read(path)
    if state['baseline'] != digest(base):
        raise ReconError('changed queue baseline')
    recover(root, plan, state)
    if comparison.source_inputs(root/'current') != state['files']:
        raise ReconError('unexpected isolated source edit')
    return latest(root, base, state), state


def latest(root, base, state):
    if not state.get('snapshot'):
        return base['results']
    snapshot = read(build.tree_path(root/'checks', state['snapshot']+'.json'))
    if digest(snapshot) != state['snapshot'] or snapshot['plan'] != base['plan']:
        raise ReconError('changed queue checkpoint')
    return snapshot['results']


def preserved(old, new, finished):
    if old.keys() != new.keys():
        raise ReconError('changed function population')
    for sid, before in old.items():
        after = new[sid]
        earned = before['state'] == 'exact' or finished.get(sid, {}).get('status') == 'exact'
        if assessment.regressions(before, after) or earned and after['state'] != 'exact':
            raise ReconError('queue replay lost verified evidence at '+sid)


def checkpoint(config, plan, image, state, old, *, batch=None):
    root = auto_plan.folder(config)
    tree = root/'current'
    if comparison.source_inputs(tree) != state['files']:
        raise ReconError('changed source before checkpoint')
    changes = {}
    if 'snapshot' not in state and 'parent' not in plan:
        source = plan['units'][auto_camera.UNIT]
        changes[source] = auto_camera.candidate(config, (tree/source).read_text()).encode()
    selected = plan['pilot']+plan['remainder']
    if batch is not None:
        # Continuation jobs may edit only marked bodies. Recheck every function
        # of the dispatched owners and any other owner with a changed source.
        owners = {i['unit'] for i in batch}
        owners.update(i['unit'] for i in selected
                      if state['files'][plan['units'][i['unit']]] != old[i['symbol']]['source_sha256'])
        selected = [i for i in selected if i['unit'] in owners]
    counts = {}
    measured = auto_plan.measure(config, plan, image, tree, selected, assisted=True, replacements=changes,
                                 unit_counts=counts)
    if measured.keys() != {i['symbol'] for i in selected}:
        raise ReconError('incomplete checkpoint population')
    rows = old | measured
    preserved(old, rows, state['finished'])
    if comparison.source_inputs(tree) != state['files']:
        raise ReconError('changed source at checkpoint')
    record = dict(plan=digest(plan), results=rows)
    if counts:
        state.setdefault('unit_counts', {}).update(counts)
    key = digest(record)
    atomic_json(root/'checks'/(key+'.json'), record)
    if changes:
        content = changes[source]
        atomic_bytes(root/'next.cpp', content)
        state['pending'] = dict(source=source, after=sha256(content).hexdigest(), snapshot=key)
        atomic_json(root/'run.json', state)
        recover(root, plan, state)
    else:
        state['snapshot'] = key
        atomic_json(root/'run.json', state)
    return rows


def check_assertions(config, plan, image, state, old):
    """Run once per queue, including when previous worker attempts have been exhausted."""
    unit = auto_checks.UNIT
    if unit not in plan['units'] or 'assertions' in state:
        return old
    root = auto_plan.folder(config)
    tree = root/'current'
    name = plan['units'][unit]
    if comparison.source_inputs(tree) != state['files']:
        raise ReconError('unexpected input before assertion comparison')
    text, symbols = auto_checks.propose(plan, old, (tree/name).read_text())
    if not symbols:
        return old
    content = text.encode()
    owners = [r for r in plan['pilot']+plan['remainder'] if r['unit'] == unit]

    def measure():
        return auto_plan.measure(config, plan, image, tree, owners, assisted=True, replacements={name: content})

    trial = measure()
    previous = {i['symbol']: old[i['symbol']] for i in owners}
    if any(trial[sid]['state'] != 'exact' for sid in symbols):
        atomic_json(root/'assertion-misses.json', trial)
        state['assertions'] = []
        atomic_json(root/'run.json', state)
        return old
    preserved(previous, trial, state['finished'])
    if measure() != trial or comparison.source_inputs(tree) != state['files']:
        raise ReconError('changed assertion replay')
    results = old | trial
    record = dict(plan=digest(plan), results=results)
    key = digest(record)
    atomic_json(root/'checks'/(key+'.json'), record)
    atomic_bytes(root/'next.cpp', content)
    state['pending'] = dict(source=name, after=sha256(content).hexdigest(), snapshot=key, assertions=symbols)
    atomic_json(root/'run.json', state)
    recover(root, plan, state)
    log('Verified release checks', *symbols, flush=True)
    return results


def dispatch(config, plan, state, item, before):
    from . import auto_interfaces
    queue = state.get('active', {}).get('queue') or digest(plan)
    if (item['symbol'] == auto_interfaces.CALLER and getattr(config, 'extended_queue', False)
            and auto_interfaces.ADAPTER in state['files']):
        from . import auto_interface_worker
        report = auto_interface_worker.run(config, plan, state, item, before, queue)
    else:
        unit = Candidate(config, plan, item, before)
        if unit.inputs != state['files']:
            raise ReconError('changed inputs between queue jobs')
        from . import auto_guided, auto_retained
        retry = state.get('retried', {}).get(item['symbol'], {})
        if retry.get('reason') == auto_retained.REASON:
            auto_retained.seed(unit, state, retry['report'])
        elif retry.get('reason') == auto_guided.REASON:
            auto_guided.seed(unit, retry['report'])
        elif retry:
            from . import auto_recompile
            auto_recompile.seed(unit, state)
        if getattr(config, 'publication_pilot', None) is False:
            from . import auto_outcomes, auto_permute
            unit.measured_objects = {}
            for record in auto_retries.history(state, item['symbol']):
                unit.measured_objects.update(auto_outcomes.prior(unit, record['report']))
            auto_permute.seed(unit, state)
        report = loop._solve(config, unit.task, unit, pilot=True, both=False, approval=None, queue=queue)
        if report['status'] == 'exact' and report.get('best'):
            integrate(unit, state, report)
    if report['status'] == 'parked' and 'parent' in plan:
        from . import auto_blockers, auto_evidence
        report['worker_inputs'] = auto_blockers.evidence(
            config, plan, item, before, auto_evidence.current(config, plan['profile']))
    return report


def run(config, *, limit=None, pilot=False, verify=False):
    root = auto_plan.folder(config)
    if not (root/'baseline.json').exists():
        auto_plan.prepare(config)
    plan, image = auto_plan.freeze(config)
    baseline, state = initialize(config, plan)
    if verify or 'snapshot' not in state:
        log('Rechecking all function owners against the original', flush=True)
        baseline = checkpoint(config, plan, image, state, baseline)
    baseline = check_assertions(config, plan, image, state, baseline)
    if verify:
        return status(config)
    phases = ['pilot'] if pilot else ['pilot', 'remainder']
    groups = ((phase, sorted(plan[phase], key=lambda i: i['size'])) for phase in phases)
    return process(config, plan, image, baseline, state, groups, limit)


def paused(config):
    folders = [auto_plan.folder(config), config.root/'state/auto']
    if getattr(config, 'pool_unit', None) is not None:
        folders.extend([config.root/'state/auto-next', config.root/'state/auto-pool'])
        if folders[0].name != config.pool_unit:
            folders.append(folders[0].with_name(config.pool_unit))
        if getattr(config, 'declaration_retry', None):
            from . import auto_include_retry
            folders.append(folders[0].with_name(config.pool_unit+auto_include_retry.SUFFIX))
        if getattr(config, 'source_retry', None):
            from . import auto_declaration_retry, auto_header_retry, auto_include_retry
            folders.extend(folders[0].with_name(config.pool_unit+suffix)
                           for suffix in (auto_header_retry.SUFFIX, auto_include_retry.SUFFIX,
                                          auto_declaration_retry.SUFFIX))
        if getattr(config, 'extension_retry', None) or getattr(config, 'dependency_retry', None):
            from . import auto_migrate_catalog
            folders.extend(folders[0].with_name(config.pool_unit+suffix) for suffix in auto_migrate_catalog._RETRIES)
    return any((folder/'pause').exists() for folder in folders)


def process(config, plan, image, baseline, state, groups, limit, *, deferred=(), retries=()):
    root = auto_plan.folder(config)
    count = 0
    for phase, group in groups:
        for item in group:
            sid = item['symbol']
            if (sid in deferred or sid in state['finished'] and sid not in retries
                    or baseline[sid]['state'] != 'different'):
                continue
            if paused(config):
                return dict(status(config), stopped='pause file')
            if count == limit:
                if 'parent' in plan and any(
                        baseline[i['symbol']]['source_sha256'] != state['files'][plan['units'][i['unit']]]
                        for i in group):
                    checkpoint(config, plan, image, state, baseline, batch=group)
                return status(config)
            reserve = getattr(config, 'reserve_automatic_job', None)
            # A retry has a separate debit and attempt history. Preserve its
            # identity across interruption and budget pauses.
            retry = state.get('retried', {}).get(sid)
            if retry:
                from . import auto_efficiency
                auto_retries.validate(auto_retries.history(state, sid), sid,
                                      auto_efficiency._plan_keys(root, digest(plan)))
            if sid in retries:
                retry = auto_retries.prepare(plan, state, sid, retries[sid])
            if reserve and not (reserve(plan, sid, retry['queue']) if retry else reserve(plan, sid)):
                return dict(status(config), stopped='supervisor function limit')
            log(phase, sid, item['prototype'], flush=True)
            state['active'] = dict(pid=os.getpid(), phase=phase, symbol=sid)
            if retry:
                state['active']['queue'] = retry['queue']
                if sid in retries:
                    state.setdefault('retried', {})[sid] = retry
                    del state['finished'][sid]
            atomic_json(root/'run.json', state)
            report = dispatch(config, plan, state, item, baseline[sid])
            log(sid, report['status'], (report.get('best') or {}).get('percentage'), flush=True)
            state.pop('active', None)
            if report['status'] == 'budget':
                state['paused'] = report
                atomic_json(root/'run.json', state)
                return dict(status(config), stopped=report['reason'])
            state.pop('paused', None)
            state['finished'][sid] = report
            atomic_json(root/'run.json', state)
            count += 1
        if phase not in state.get('checked', []):
            baseline = checkpoint(config, plan, image, state, baseline,
                                  batch=group if 'parent' in plan else None)
            # Shared queues reconcile all reports together on the coordinator
            # before attempting repairs. Standalone queues can repair here.
            if ('parent' in plan and not hasattr(config, 'issue_owners')
                    and any(state['finished'].get(i['symbol'], {}).get('status') == 'parked' for i in group)):
                from . import auto_repair
                baseline, _ = auto_repair.repair(config, plan, image, state, baseline, 1)
            state.setdefault('checked', []).append(phase)
            atomic_json(root/'run.json', state)
            if phase in plan:
                log(phase, 'replayed', status(config)[phase], flush=True)
            else:
                log(phase, 'replayed', len(group), 'functions', flush=True)
    return status(config)


def summary(items, base, current, state):
    symbols = [r['symbol'] for r in items]
    done = state['finished']
    completed = [job for sid in symbols for job in auto_retries.reports(state, sid)]
    partial = state.get('paused', {})
    if partial.get('symbol') in symbols and partial['symbol'] not in done:
        completed.append(partial)
    runs = [job for report in completed for job in report['runs']]
    outcomes = Counter(done[s]['status'] for s in symbols if s in done)
    pending = [s for s in symbols if current[s]['state'] == 'different' and s not in done]
    matches = [r for r in items if current[r['symbol']]['state'] == 'exact'
               or done.get(r['symbol'], {}).get('status') == 'exact']
    totals = {}
    for field in ('tokens', 'cost'):
        known = [r[field] for r in runs if r[field] is not None]
        totals['known_'+field] = sum(known) if known else None
        key = 'unknown_'+field.rstrip('s')+'_runs'
        totals[key] = sum(r[key] for r in runs)
    return dict(size=len(symbols), baseline=dict(Counter(base[s]['state'] for s in symbols)),
                exact=len(matches), exact_bytes=sum(i['size'] for i in matches),
                bytes=sum(i['size'] for i in items), pending=len(pending),
                unverified=sum(current[s]['state'] == 'unverified' for s in symbols),
                assertion_matches=sum(s in symbols for s in state.get('assertions', [])),
                outcomes=dict(outcomes), attempts=sum(r['attempts'] for r in runs),
                tiers=dict(Counter(r['tier'] for r in runs)), **totals)


def activity(config, plan, active):
    """Report in-flight work separately from the saved outcomes and budget pause."""
    key = loop.session_key(plan['profile']['program_sha256'], active['symbol'], True,
                           queue=active.get('queue') or digest(plan))
    path = config.root/'state/loops'/(key+'.json')
    details = dict(active, jobs={})
    if not path.exists():
        return details
    for tier, handle in read(path)['jobs'].items():
        folder = workers.job_path(config, config.root/'state/jobs'/handle)
        metadata = workers.read_job(folder)
        if (metadata['task']['request']['symbol'] != active['symbol'] or metadata['tier'] != tier
                or not metadata['trial']):
            raise ReconError('inconsistent queue job')
        report = loop.report_for(folder, metadata, [])
        details['jobs'][tier] = {k: report[k] for k in ('status', 'runs', 'attempts', 'cost', 'tokens',
                                                        'unknown_cost_runs', 'unknown_token_runs')}
    return details


def status(config):
    root = auto_plan.folder(config)
    plan = read(root/'plan.json')
    base = read(root/'baseline.json')
    state = read(root/'run.json') if (root/'run.json').exists() else {'finished': {}}
    if digest(plan) != base['plan'] or 'baseline' in state and state['baseline'] != digest(base):
        raise ReconError('changed queue plan or baseline')
    current = latest(root, base, state)
    result = dict(scope='isolated', profile=plan['profile']['status'], checked=state.get('checked', []))
    if 'parent' in plan:
        result['type_trials'] = dict(Counter(t['status'] for t in state.get('type_trials', {}).values()))
        result.update(units=len(plan['units']), retained_candidates=len(plan['seeds']),
                      population=len(current), refilled=state.get('batch'))
        result['analysis_available'] = sum(
            rea.path(config, plan['profile']['program_sha256'], sid).is_file() for sid in current)
    if 'active' in state:
        result['last_dispatch'] = activity(config, plan, state['active'])
    if 'paused' in state:
        result['stopped'] = state['paused']['reason']
    for phase in ('pilot', 'remainder'):
        result[phase] = summary(plan[phase], base['results'], current, state)
    return result
