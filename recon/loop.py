"""One original symbol, a bounded sequence of existing adapters, one integration owner."""
from copy import copy
from hashlib import sha256
import json
import re
import time
import uuid

from . import assessment, auto_experiment, build, chat, journal, packets, type_retry, usage, worker_context, workers
from .comparison import CompileError, Unit
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest, file_hash


_REPEATS = 5


def _attempts(metadata):
    """Use attempt numbers, preserving gaps and failed requests as breaks."""
    tier = metadata['tier']
    if any(r['status'] != 'completed' or r.get('header_requests') for r in metadata['runs']):
        return [(tier, None)]
    function, = metadata['functions']
    results = metadata['results']
    return [(tier, results.get(f'{function}/{n}', {}).get('evidence'))
            for n in range(1, len(results)+1)] or [(tier, None)]


class Comparison:
    """Keep large judge reports and source snapshots outside the writable job."""
    stall_reason = 'unchanged object and comparison across worker tiers'
    open_dependencies = None
    instruction_guide = None

    def __init__(self, unit, baseline, function):
        self.unit, self.baseline, self.function = unit, baseline, function
        self.retry = None
        self.prior_attempts = None
        self.context = digest([unit.identity, unit.inputs, baseline])
        self.base = unit.config.root/'state/comparisons'/self.context
        atomic_json(self.base/'baseline.json', dict(identity=unit.identity, profile=unit.profile,
                                                    inputs=unit.inputs, baseline=baseline))

    def repeated(self, metadata, *, earlier_tier=False):
        """Stop spending only on a repeated body and its unchanged judge report."""
        if metadata['task']['context'] != self.context:
            return False
        *previous, (_, last) = _attempts(metadata)
        if earlier_tier:
            previous = self.prior_attempts or []
        if (not isinstance(last, dict) or last.get('context') != self.context
                or last.get('state') not in ('different', 'unverified', 'compile_failed', 'refused')
                or not isinstance(last.get('candidate'), str)
                or not re.fullmatch('[0-9a-f]{64}', last['candidate'])):
            return False
        fields = ('context', 'candidate', 'report', 'state')
        if not any(isinstance(row, dict) and all(row.get(k) == last.get(k) for k in fields)
                   for _, row in previous):
            return False
        try:
            report = json.loads((self.base/last['candidate']/'comparison.json').read_bytes())
            return digest(report) == last['report'] and report['state'] == last['state']
        except (OSError, KeyError, TypeError, ValueError):
            return False

    def stagnation(self, metadata):
        """Scheduling signal only. Stop a costly repeat before another paid request."""
        if self.prior_attempts is None or metadata['task']['context'] != self.context:
            return None
        current = _attempts(metadata)
        if chat.automatic(metadata) and hasattr(self.unit, 'measured_objects'):
            from . import auto_outcomes
            if equivalent := auto_outcomes.repeated(self, self.prior_attempts + current):
                self.stall_reason = auto_outcomes.REASON
                return equivalent
        heavy = self.open_dependencies is not None and chat.automatic(metadata)
        count = 2 if heavy else _REPEATS
        tail = (self.prior_attempts + current)[-count:]
        tiers = list(dict.fromkeys(t for t, _ in tail))
        if len(tail) < count or not heavy and (len(tiers) < 2 or len(current) < 2):
            return None
        # The full checked report includes the object digest, diagnostics,
        # dependencies and all verified facts. Only the source spelling may
        # differ. Never use rounded scores or truncated worker feedback.
        first = None
        for _, evidence in tail:
            if (not isinstance(evidence, dict) or evidence.get('context') != self.context
                    or evidence.get('state') not in ('different', 'unverified')
                    or heavy and evidence['state'] != 'different'
                    or not isinstance(evidence.get('candidate'), str)
                    or not re.fullmatch('[0-9a-f]{64}', evidence['candidate'])):
                return None
            try:
                row = json.loads((self.base/evidence['candidate']/'comparison.json').read_bytes())
                if (digest(row) != evidence['report'] or not row['diagnostics']
                        or row['state'] != evidence['state'] or row['percentage'] != evidence['percentage']
                        or not re.fullmatch('[0-9a-f]{64}', row['object_sha256'])):
                    return None
                path = '/checkout/'+self.unit.source
                if row['dependencies'].pop(path) != dict(path=path, sha256=row.pop('source_sha256')):
                    return None
            except (OSError, KeyError, AttributeError, TypeError, ValueError):
                return None
            if first is not None and first != row:
                return None
            first = row
        signal = dict(attempts=len(tail), tiers=tiers, object_sha256=first['object_sha256'],
                      candidates=len({e['candidate'] for _, e in tail}))
        if heavy:
            signal['open_dependencies'] = self.open_dependencies
        return signal

    def __call__(self, function, path):
        if function != self.function:
            raise ReconError('unexpected comparison function')
        return self.evaluate(path.read_bytes())

    def evaluate(self, content, request=''):
        key = sha256(content).hexdigest()
        note = ''
        folder = self.base/key
        atomic_bytes(folder/'body', content)
        evidence = dict(context=self.context, candidate=key)
        try:
            from . import auto_source_quality
            auto_source_quality.check(content.decode())
            source = self.unit.body(content)
        except (ReconError, UnicodeError) as error:
            measured = dict(state='refused', percentage=0.0, diagnostics=str(error))
        else:
            prior = [self.baseline]
            try:
                measured = self.unit.measure({self.unit.source: source})
                # Feedback about a repeat belongs to this attempt. Including it
                # in the shared report would invalidate the first attempt's hash.
                note = measured.pop('worker_note', '')
            except CompileError as error:
                measured = dict(state='compile_failed', percentage=0.0, diagnostics=str(error))
            if self.retry:
                revised = self.retry.evaluate(key, source, measured, request)
                if revised is not None:
                    atomic_json(folder/'before_type.json', measured)
                    if measured['state'] != 'compile_failed':
                        prior.append(measured)
                    measured = revised
                    evidence['type_retry'] = self.retry.record['validation']
            if measured['state'] != 'compile_failed':
                lost = [fact for before in prior for fact in assessment.regressions(before, measured)]
                if lost:
                    measured['regressions'] = lost
                    if measured['state'] == 'exact':
                        measured['state'] = 'unverified'
                    measured['diagnostics'] += '\nLost verified facts: '+', '.join(lost[:4])
            if 'type_retry' in evidence:
                self.retry.finish(measured)
        atomic_json(folder/'comparison.json', measured)
        evidence.update(state=measured['state'], percentage=measured['percentage'],
                        report=digest(measured), diagnostics=(measured['diagnostics']+('\n'+note if note else ''))[:4096])
        if self.instruction_guide:
            self.instruction_guide.observe(evidence, measured)
        return evidence


def tier_packet(config, unit, session, path, tier, packet):
    """Freeze each tier's optional observations before publishing its job."""
    if not hasattr(unit, 'analysis_context'):
        return packet
    # Preserve the legacy medium_analysis and shared analysis decisions,
    # including empty strings. Custom tiers get the small budget independently.
    expert = tier in ('large', 'design')
    key = 'analysis' if expert else tier+'_analysis'
    if key not in session:
        code_limit = 32768 if expert else 8192 if tier == 'medium' else 4096
        available = config.data['chat']['packet_bytes'] - len(packet.encode())
        # Allow compact type and reference observations plus section framing.
        limit = min(available, code_limit + 4096 + 600)
        section = unit.analysis_context(code_limit=code_limit, limit=limit) if limit > 0 else ''
        session[key] = section if len(section.encode()) <= limit else ''
        atomic_json(path, session)
    return packet+session[key]


def _least(config, name):
    """What the key of an entry must still fund, see workers.takes: the bound of the smallest request which the
    entry sends where its requests hold one, as in chat._run_chat (an automatic entry on a key with a daily limit),
    else 0, the check of a request which holds none. Like the hold it is at the normal prices, also for an entry with
    a reduced-price tier."""
    settings = config.data['models'][name]
    if (name not in getattr(config, 'automatic_models', ()) or not _http_chat(config, name)
            or not settings.get('max_output_tokens')
            or settings.get('key') not in config.data.get('spending', {}).get('daily_limits', {})):
        return 0
    try:
        return usage.request_bound(
            dict(settings, max_output_tokens=min(chat.AUTO_OUTPUT_LIMIT, settings['max_output_tokens'])), '')
    except ReconError:
        # Prices without a positive estimate. The request refuses itself, as it does without this choice.
        return 0


def _usable(config, name):
    """Whether the settings of an entry let it send, as preflight checks them."""
    try:
        usage.require_budget(config, name)
    except ReconError:
        return False
    return workers.check(config, name)[name]['exists']


def _member(config, tier, model, *, http=False, refused=(), taken=()):
    """The entry of the tier which takes the request of a job without requests, or None if none does.

    model, the entry which the pair prefers, while it takes a request now and its key can fund one (workers.takes),
    else the first other entry of the tier, in its order, which can and whose settings let it send. An entry fits the
    place: it has the kind of model, or it is an HTTP chat entry where the place needs one. The entries in refused,
    which refused a request of this visit, and in taken, the entries of the other pairs of the route, are left out.
    """
    models = config.data['models']
    fitting = [n for n in config.data['tiers'][tier]['models'] if n not in refused and (
        _http_chat(config, n) if http else models[n]['kind'] == models[model]['kind'])]
    if model in fitting and workers.takes(config, model, _least(config, model)):
        return model
    return next((n for n in fitting if n != model and n not in taken and workers.takes(config, n, _least(config, n))
                 and _usable(config, n)), None)


def _taken(session, tier):
    """The entries of the other pairs of the route, so that the route escalates to distinct entries."""
    return () if tier == 'design' else {m for t, m in session['route'] if t != tier}


def _first(config, session, tier, model):
    """The first entry of the tier which fits the place of model, the entry of the pair without this choice."""
    models = config.data['models']
    return next((n for n in config.data['tiers'][tier]['models'] if (
        _http_chat(config, n) if 'instruction_retry' in session else models[n]['kind'] == models[model]['kind'])), model)


def _other(config, session, tier, model, refused, taken=()):
    """Another entry of the tier which takes a request now, after model refused one before sending it, see _member.
    None for an entry which refused before in this visit or left its tier, in a cancelled round and for a stopping
    coordinator."""
    if model in refused or model not in config.data['tiers'].get(tier, {}).get('models', ()) or chat.stopped(config):
        return None
    return _member(config, tier, model, http='instruction_retry' in session, refused={*refused, model}, taken=taken)


def _back(config, session, tier, model, refused):
    """Whether a stand-in which refused the request of a job without requests, while no other entry takes one,
    returns its pair to the first entry of the tier, whose refusal then stops the visit as without this choice."""
    return (model not in refused and model != _first(config, session, tier, model)
            and model in config.data['tiers'].get(tier, {}).get('models', ()) and not chat.stopped(config))


def _settle(config, session, path, key, tier, model, refused):
    """The entry of a pair of the route on this visit.

    A job which has sent a request keeps its entry to its end. Otherwise the pair takes the first entry of its tier
    which takes the request (see _member), the design pair the entry which it holds while that one does. If none
    does, the first entry of the tier which fits the place, as without this choice. The session keeps the entry; a
    job of a former entry, without a request, stays as it is and is taken up again when the pair returns to it. An
    entry which left its tier, a cancelled round and a stopping coordinator keep the entry.
    """
    handle = digest([key, tier, model])
    folder = workers.job_path(config, config.root/'state/jobs'/handle)
    if (session.get('initializing') == handle or session['jobs'].get(tier, handle) != handle
            or model not in config.data['tiers'].get(tier, {}).get('models', ()) or chat.stopped(config)):
        return model
    if workers.manifest_path(folder).exists():
        metadata = workers.read_job(folder)
        if metadata['runs'] or 'chat_pending' in metadata or 'agent_pending' in metadata:
            return model
    first = _first(config, session, tier, model)
    chosen = _member(config, tier, model if tier == 'design' else first, http='instruction_retry' in session,
                     refused=refused, taken=_taken(session, tier)) or first
    if chosen != model:
        if tier == 'design':
            session['design'] = chosen
        else:
            next(pair for pair in session['route'] if pair[0] == tier)[1] = chosen
        session['jobs'].pop(tier, None)
        atomic_json(path, session)
    return chosen


def routes(config, size, both):
    tiers = config.data.get('tiers', {})
    first = workers.tier_for(config, size)
    result, seen = [], set()
    for tier in list(tiers)[list(tiers).index(first):]:
        if tier == 'design':
            continue
        for model in tiers[tier]['models']:
            if model not in seen:
                result.append([tier, model])
                seen.add(model)
            # Tier members are alternatives. Escalate to a distinct next tier.
            break
    if both:
        kinds = {}
        for pair in result:
            kinds.setdefault(config.data['models'][pair[1]]['kind'], pair)
        if set(kinds) != {'command', 'chat'}:
            raise ReconError('--both requires a chat and an agent tier for this size')
        return [kinds['chat'], kinds['command']]
    return result


def preflight(config, route):
    for tier, model in route:
        usage.require_budget(config, model)
        row = workers.check(config, model)[model]
        if not row['exists']:
            raise ReconError(row.get('error', 'command unavailable for '+tier))


def recover_agent(config, folder, metadata, compare):
    """A submitted body can outlive the CLI process. Finish it locally first."""
    workers.clean_job_temporaries(folder, metadata)
    workers.recover_results(folder, metadata)
    workers.flush_rows(config, folder, metadata)
    limits = {k: config.data['run'][k] for k in ('tmp_entries', 'tmp_depth')}
    candidates = workers.inspect_job(folder, metadata, metadata['attempts'], **limits)
    record = metadata['runs'][-1]
    with workers.compare_area(config) as area:
        for function, number, path in candidates:
            if f'{function}/{number}' in metadata['results']:
                continue
            pending = metadata.get('agent_pending')
            if pending and f'{function}/{number}' != pending['key']:
                continue
            if (path.parent/'result.txt').exists():
                raise ReconError('worker supplied its own result')
            if number != 1+len(metadata['results']):
                raise ReconError('worker attempts must be sequential')
            content = workers.job_read(folder, path, workers.MAX_CANDIDATE_BYTES)
            workers.evaluate(config, folder, metadata, record['model'], function, number, content,
                             compare, record['seconds'], area)
    if metadata.get('agent_pending'):
        raise ReconError('missing pending agent submission')
    if record['status'] == 'running':
        record.update(status='interrupted', kind='agent', tokens=None, delivery_uncertain=True,
                      functions=metadata['functions'])
        metadata['status'] = 'interrupted'
    record['exact_functions'] = int(workers.measured_receipt(metadata)['ok'])
    workers.save_job(folder, metadata)
    usage.record_usage(config, folder, metadata)


def submissions(folder, metadata, compare):
    workers.recover_results(folder, metadata)
    for key, row in metadata['results'].items():
        evidence = row.get('evidence')
        if not evidence:
            continue
        body = workers.job_read(folder, folder/'try'/key/'candidate.cpp', workers.MAX_CANDIDATE_BYTES)
        if sha256(body).hexdigest() != row['sha256'] or evidence['candidate'] != row['sha256']:
            raise ReconError('changed candidate after comparison')
        report = compare.base/evidence['candidate']/'comparison.json'
        recheck = (compare.retry and compare.retry.record and compare.retry.item is None and
                   compare.retry.record['candidate'] == evidence['candidate'])
        if (recheck or evidence['context'] != compare.context or not report.is_file() or
                digest(json.loads(report.read_bytes())) != evidence['report']):
            # Old results are historical usage. Always judge the body again on new inputs.
            evidence = compare.evaluate(body)
        yield evidence


def header_request(folder, metadata, function, agent):
    request = ''
    for run in metadata['runs']:
        request = run.get('header_requests', {}).get(function, request)
    if agent and (folder/'answer.md').exists():
        answer = workers.job_read(folder, folder/'answer.md', workers.MAX_CANDIDATE_BYTES)
        if answer.startswith(b'HEADER REQUEST'):
            request = answer[:8192].decode(errors='replace')
    return request


def ranking(result):
    return ({'exact': 3, 'different': 2, 'unverified': 1}.get(result['state'], 0),
            result['percentage'])


def retained(compare, measured, seed=None):
    """Prefer the existing source on ties, excluding edits that lost unit facts."""
    baseline = compare.baseline
    best = dict(context=compare.context, candidate=sha256(compare.unit.body()).hexdigest(),
                state=baseline['state'], percentage=baseline['percentage'], report=digest(baseline))
    selected = 'source'
    for evidence in [seed, *measured]:
        if not evidence or ranking(evidence) <= ranking(best):
            continue
        filename = 'reference.json' if evidence is seed else 'comparison.json'
        detail = json.loads((compare.base/evidence['candidate']/filename).read_bytes())
        if digest(detail) != evidence['report']:
            raise ReconError('changed candidate comparison')
        if not detail.get('regressions'):
            best, selected = evidence, 'reference' if evidence is seed else 'worker'
    return selected, best


def handoff(compare, best, request):
    text = ''
    if best:
        body = (compare.base/best['candidate']/'body').read_bytes()
        if sha256(body).hexdigest() != best['candidate']:
            raise ReconError('changed best candidate')
        text = ('Best earlier submission\n'+packets.fenced(body.decode(errors='replace'), 'cpp')
                +str(best['percentage'])+'% '+best['state']+'\n'+best['diagnostics'])
        if guide := getattr(compare, 'instruction_guide', None):
            text += guide.feedback(best)
    if request:
        text += '\nHeader request for review\n'+packets.fenced(request)
    return text


def report_for(folder, metadata, measured):
    runs = metadata['runs']
    def known(key):
        values = [r[key] for r in runs if r.get(key) is not None]
        return sum(values) if values else None
    return dict(job=folder.name, tier=metadata['tier'], model=metadata['task']['model'],
                runs=len(runs), attempts=len(metadata['results']), comparisons=len(measured),
                exact=int(any(e['state'] == 'exact' for e in measured)), seconds=known('seconds'),
                tokens=known('tokens'), cost=known('cost'),
                unknown_cost_runs=sum(r.get('cost') is None for r in runs),
                unknown_token_runs=sum(r.get('tokens') is None for r in runs),
                status=metadata['status'], transports=[r['status'] for r in runs],
                evidence=[{k: v for k, v in e.items() if k != 'diagnostics'} for e in measured])


def single_owner(unit):
    from .headers import refuse_pending_header
    if (unit.config.root/'state/journal.json').exists():
        raise ReconError('unfinished integration journal')
    refuse_pending_header(unit.config.root)
    for path in (unit.config.root/'state/loops').glob('*.json'):
        pending = json.loads(path.read_bytes()).get('pending')
        if pending and pending['identity']['source'] == unit.source and (
                pending['identity']['symbol'] != unit.task['symbol'] or
                pending['identity']['program'] != unit.program):
            raise ReconError('another function in this source has a pending integration')
    if any((unit.config.root/unit.source).samefile(unit.config.root/p) for p in unit.profile.get('pins', {})):
        raise ReconError('cannot edit a pinned calibration source')
    journal.refuse_dirty(unit.config.root)
    owners = []
    for path in (unit.config.root/'targets').glob('*/build.json'):
        desc = build.validate_description(json.loads(path.read_bytes()))
        for key, record in desc['units'].items():
            source = unit.config.root/record['source']
            if record['source'] and source.exists() and source.samefile(unit.config.root/unit.source):
                owners.append((path.parent.name, key))
    if owners != [(unit.program, unit.unit)]:
        raise ReconError('shared translation unit requires comparison on all its targets')


def publish(unit, path, session, candidate, evidence):
    """A durable intent covers both sides of the atomic source replacement."""
    from .auto_promote import preserve_joint
    unit.check_inputs()
    baseline = unit.measure()
    unit.check_baseline(baseline)
    after = unit.measure({unit.source: candidate})
    if (after['state'] != 'exact' or digest(after) != evidence['report'] or
            assessment.regressions(baseline, after)):
        raise ReconError('candidate did not pass the fresh unit regression gate')
    preserve_joint(unit, {unit.source: candidate}, {unit.unit: after['object_sha256']})
    pending = dict(identity=unit.identity, profile=unit.profile, candidate=evidence['candidate'],
                   before=baseline['source_sha256'], after=after, baseline=digest(baseline['facts']))
    session['pending'] = pending
    atomic_json(path, session)
    single_owner(unit)
    unit.check_inputs()
    journal.generated(unit.config.root, unit.source, candidate)
    finish(unit, path, session)


def finish(unit, path, session):
    pending = session['pending']
    if file_hash(unit.config.root/unit.source) != pending['after']['source_sha256']:
        raise ReconError('source changed before receipt')
    receipt = 'results/functions/'+path.name
    if session.get('automatic'):
        from . import auto_commit
        auto_commit.accepted(unit.config.root, receipt, pending)
    else:
        journal.generated_json(unit.config.root, receipt, pending)
    session.pop('pending')
    session['integrated'] = pending['after']['source_sha256']
    atomic_json(path, session)


def solve(config, task, *, pilot=False, both=False):
    """Caller holds run_lock. A second invocation resumes the same bounded jobs."""
    if both and not pilot:
        raise ReconError('--both requires --pilot')
    if not isinstance(task, dict) or set(task)-{'profile', 'experiment', 'unit', 'symbol', 'declarations',
                                              'pseudocode', 'type_plan'}:
        raise ReconError('unknown worker task fields')
    approval = type_retry.approved(config, task, pilot)
    unit = Unit(config, task, pilot=pilot)
    return _solve(config, task, unit, pilot, both, approval)


def session_key(program_sha256, symbol, pilot, *, queue=None):
    key = digest([program_sha256, symbol, pilot])
    return digest([queue, key]) if queue else key


def near_match(row):
    """Use only a current body comparison, never a parked result or an unresolved proof."""
    score = row.get('percentage')
    return row.get('state') == 'different' and type(score) in (int, float) and 80 <= score <= 100


def _near_config(config, session):
    """A per-session attempt limit must never leak to another parallel job."""
    attempts = session['near_match_attempts']
    tiers = config.data['tiers']
    if (type(attempts) is not int or not 1 <= attempts <= 8 or 'large' not in tiers
            or len(session['route']) != 1 or session['route'][0][0] != 'large'):
        raise ReconError('invalid saved near-match route or attempt limit')
    return _attempt_limit(config, 'large', attempts)


def _attempt_limit(config, tier, attempts):
    tiers = config.data['tiers']
    view = copy(config)
    view.data = dict(config.data, tiers={**tiers, tier: dict(tiers[tier], attempts=attempts)})
    return view


def _http_chat(config, model):
    settings = config.data['models'][model]
    return settings['kind'] == 'chat' and settings.get('transport', 'http') == 'http'


def _instruction_route(config, size, near):
    tiers = config.data['tiers']
    order = ['large', *(name for name in tiers if name != 'large')] if near else tiers
    for tier in order:
        if tier != 'design' and size <= tiers[tier].get('max_code_bytes', 0xffffffff):
            for model in tiers[tier]['models']:
                if _http_chat(config, model):
                    return [[tier, model]]
    return []


def _instruction_config(config, session):
    route = session['route']
    attempts = session.get('instruction_attempts')
    if (len(route) != 1 or route[0][0] == 'design' or not _http_chat(config, route[0][1])
            or type(attempts) is not int or not 1 <= attempts <= 2 or 'near_match_attempts' in session
            or session.get('automatic_chat') != 1):
        raise ReconError('invalid saved instruction retry')
    return _attempt_limit(config, route[0][0], attempts)


def _seed_percentage(compare, seed):
    if seed and seed['state'] == 'different':
        result = json.loads((compare.base/seed['candidate']/'reference.json').read_bytes())
        if digest(result) != seed['report']:
            raise ReconError('changed instruction retry seed')
        if not result.get('regressions'):
            return float(result['percentage'])
    return 0.0


def _solve(config, task, unit, pilot, both, approval, *, queue=None):
    if queue and not pilot:
        raise ReconError('an isolated queue can only run pilot comparisons')
    if approval:
        unit.identity['type_plan'] = task['type_plan']
    unit.body()
    if not pilot:
        single_owner(unit)
    baseline = unit.measure()
    if baseline['unit_state'] == 'unusable':
        raise ReconError('unusable baseline: '+baseline['diagnostics'])
    if not pilot:
        unit.check_baseline(baseline)
    key = session_key(unit.profile['program_sha256'], task['symbol'], pilot, queue=queue)
    path = config.root/'state/loops'/(key+'.json')
    report = dict(program=unit.program, symbol=task['symbol'], profile=unit.profile['status'],
                  pilot=pilot, runs=[], baseline=baseline['state'], baseline_percentage=baseline['percentage'])
    session = json.loads(path.read_bytes()) if path.exists() else None
    if session and session.get('pending'):
        pending = session['pending']
        if unit.inputs[unit.source] == pending['after']['source_sha256']:
            if unit.identity != pending['identity'] or baseline != pending['after']:
                raise ReconError('changed evidence after source publication')
            unit.check_inputs()
            finish(unit, path, session)
        elif unit.inputs[unit.source] != pending['before']:
            raise ReconError('foreign source edit during pending integration')
        else:
            # The guarded write never happened. Retain the consumed jobs, but
            # require a fresh comparison before recording another intent.
            unit.check_inputs()
            session.pop('pending')
            atomic_json(path, session)
    if session and not session['route'] and not session['jobs'] and session.get('reference'):
        # A local-only comparison has no paid attempts to resume.
        session = None
    if baseline['state'] == 'exact':
        unit.check_inputs()
        return dict(report, status='exact', action='verified current source')
    function, packet = unit.packet()
    if approval:
        packet += ('\nFor a missing declaration, submit a body first. Use the header request format '
                   'with this JSON object and a specific reason.\n'+packets.fenced(
                       json.dumps(dict(type=approval[1], reason='missing declaration')), 'json'))
    compare = Comparison(unit, baseline, function)
    listing = worker_context.listing(compare)
    automatic_worker = queue and not both and not approval and getattr(unit, 'automatic_worker', False)
    guided = getattr(unit, 'instruction_retry', False)
    if guided and (not automatic_worker or unit.program != auto_experiment.PROGRAM):
        raise ReconError('instruction retry outside automatic Linux work')
    if session and guided != ('instruction_retry' in session):
        raise ReconError('changed instruction retry mode')
    if automatic_worker:
        from . import auto_instruction_feedback
        compare.instruction_guide = auto_instruction_feedback.start(compare, listing)
        if compare.instruction_guide or (session or {}).get('instruction_feedback'):
            report['instruction_feedback'] = True
    # Resume the original bounded jobs even if a new reference becomes available.
    reference = (worker_context.reference(compare, listing) if not session else session.get('reference'))
    seed = (reference or {}).get('evidence')
    if seed and seed['context'] != compare.context:
        reference = seed = None
    if reference:
        report['reference'] = reference
    seeded = bool(seed and seed['state'] == 'exact')
    if not session and baseline['state'] != 'different' and not (seed and seed['state'] in ('different', 'exact')):
        unit.check_inputs()
        return dict(report, status='parked', reason=baseline['diagnostics'], best=None)
    saved_packet = (session or {}).get('packet', {})
    if guided and session and saved_packet.get('context') != compare.context:
        raise ReconError('changed instruction retry context')
    if not seeded and not guided and saved_packet.get('context') != compare.context:
        packet = worker_context.enrich(compare, packet, reference, function=listing)
    if not session:
        attempts = config.data['run'].get('near_match_attempts', 0)
        near = (not seeded and automatic_worker and getattr(config, 'publication_pilot', None) is False
                and attempts and 'large' in config.data['tiers'] and near_match(baseline))
        if guided and not seeded:
            from . import auto_guided
            route = _instruction_route(config, unit.target.size, near)
            guide = compare.instruction_guide
            advice = guide.advice(baseline) if guide else None
            if not route:
                reason = 'no HTTP chat tier for instruction retry'
            elif not auto_guided.actionable(advice):
                reason = 'no actionable instruction differences'
            else:
                packet = worker_context.enrich(compare, packet, reference, function=listing, required=advice)
                reason = 'instruction retry exceeds packet limit' if packet is None else ''
            if reason:
                unit.check_inputs()
                report['retained'], report['strongest'] = retained(compare, [], seed)
                return dict(report, status='parked', reason=reason, best=None)
        elif near:
            route = [['large', config.data['tiers']['large']['models'][0]]]
        else:
            route = [] if seeded else routes(config, unit.target.size, both)
        preflight(config, route)
        session = dict(route=route, both=both, unit=unit.unit, jobs={})
        # Freeze the request policy before dispatch. A saved session keeps
        # its original prompts and output budget even on later tiers.
        if automatic_worker:
            session['automatic_chat'] = 1
            if unit.program == auto_experiment.PROGRAM and any(
                    tier != 'design' and config.data['models'][model]['kind'] == 'chat'
                    and config.data['models'][model].get('transport', 'http') == 'http' for tier, model in route):
                session['prompt_experiment'] = auto_experiment.freeze(config, unit, task['symbol'])
            pending = getattr(config, 'automatic_dependencies', {}).get(task['symbol'])
            if pending is not None and getattr(config, 'publication_pilot', None) is False:
                session['open_dependencies'] = pending
        if report.get('instruction_feedback'):
            session['instruction_feedback'] = True
        if guided and route:
            tier = route[0][0]
            session['instruction_attempts'] = min(2, config.data['tiers'][tier]['attempts'], attempts if near else 2)
            session['instruction_retry'] = dict(baseline_percentage=float(baseline['percentage']),
                                                seed_percentage=_seed_percentage(compare, seed),
                                                alignment=advice.score)
        elif near:
            session['near_match_attempts'] = attempts
        if reference:
            session['reference'] = reference
        if approval:
            session['type_plan'] = task['type_plan']
        if route:
            # Freeze optional hints across retries and escalation, including
            # any excerpts from the read-only reference checkout.
            chat.bounded_text(packet, config.data['chat']['packet_bytes'], 'packet')
            stamp = sha256(packet.encode()).hexdigest()
            atomic_bytes(compare.base/(key+'.md'), packet.encode())
            session['packet'] = dict(context=compare.context, sha256=stamp)
            atomic_json(path, session)
    elif session['both'] != both or unit.unit != session['unit']:
        raise ReconError('existing bounded task has a different mode or unit')
    if 'prompt_experiment' in session:
        if not automatic_worker or session.get('automatic_chat') != 1:
            raise ReconError('prompt experiment outside automatic work')
        auto_experiment.validate(session['prompt_experiment'], unit, task['symbol'])
    if 'open_dependencies' in session:
        from .auto_schedule import HEAVY_DEPENDENCIES
        pending = session['open_dependencies']
        if (not automatic_worker or session.get('automatic_chat') != 1
                or type(pending) is not int or pending < HEAVY_DEPENDENCIES):
            raise ReconError('invalid automatic dependency count')
        compare.open_dependencies = pending
        compare.stall_reason = 'unchanged object and comparison with open dependencies'
    if 'instruction_retry' in session:
        config = _instruction_config(config, session)
        report['instruction_retry'] = session['instruction_retry']
    if 'near_match_attempts' in session:
        if not automatic_worker or session.get('automatic_chat') != 1:
            raise ReconError('near-match route outside automatic work')
        config = _near_config(config, session)
    if session.get('type_plan') != task.get('type_plan'):
        raise ReconError('type plan differs from the saved task')
    if approval:
        compare.retry = type_retry.Retry(unit, approval, compare.context, session, path)
    best = seed if seeded else None
    submissions_seen = []
    request = ''
    route = session['route'].copy()
    prior = []
    # Never abandon an existing job or a pending response on replay.
    saved_jobs = set(session['jobs'].values())
    if session.get('initializing'):
        saved_jobs.add(session['initializing'])
    # The entries which refused a request of this visit before sending it.
    refused = set()
    for position, (tier, model) in enumerate(route):
        if request and tier != 'design':
            continue
        if (chosen := _settle(config, session, path, key, tier, model, refused)) != model:
            # The job of the former entry has sent no request: there is nothing of it to replay.
            saved_jobs.discard(digest([key, tier, model]))
            model = chosen
        handle = digest([key, tier, model])
        folder = workers.job_path(config, config.root/'state/jobs'/handle)
        binding = dict(request=task, model=model, both=both, context=compare.context,
                       adapter=digest(config.data['models'][model]))
        settings = config.data['models'][model]
        if (session.get('automatic_chat') == 1 and settings['kind'] == 'chat'
                and settings.get('transport', 'http') == 'http'):
            binding['automatic_chat'] = 1
            if tier != 'design' and 'prompt_experiment' in session:
                binding['prompt_experiment'] = session['prompt_experiment']
        if not workers.manifest_path(folder).exists():
            if tier in session['jobs'] or (folder.exists() and session.get('initializing') != handle):
                raise ReconError('incomplete job folder, refusing to reset its budget')
            if saved_packet.get('context') == compare.context:
                stamp = saved_packet['sha256']
                content = workers.bounded_read(compare.base/(key+'.md'), config.data['chat']['packet_bytes'])
                if sha256(content).hexdigest() != stamp:
                    raise ReconError('changed saved function packet')
                packet = content.decode()
            preflight(config, [(tier, model)])
            example = best
            if compare.instruction_guide and tier != 'design':
                example = compare.instruction_guide.choose(best, submissions_seen)
            earlier = '' if both else handoff(compare, example, request)
            # An interrupt during packet construction cannot consume a request.
            # Keep the incomplete directory for inspection. Never use the job's
            # writable copy as a substitute for a dispatched engine manifest.
            if folder.exists():
                archive = config.root/'state/unstarted'
                archive.mkdir(exist_ok=True)
                folder.rename(archive/(handle+'-'+uuid.uuid4().hex))
            session['initializing'] = handle
            atomic_json(path, session)
            job_packet = tier_packet(config, unit, session, path, tier, packet)
            workers.create_job(config, tier, [function], identifier=handle, trial=pilot, task=binding,
                               handoff=earlier, packet_text=job_packet)
        session.pop('initializing', None)
        session['jobs'][tier] = handle
        atomic_json(path, session)
        metadata = workers.read_job(folder)
        if (metadata['functions'] != [function] or metadata['task']['model'] != model or
                metadata['task'].get('prompt_experiment') != binding.get('prompt_experiment') or
                metadata['trial'] != pilot or metadata['tier'] != tier):
            raise ReconError('saved job does not match task')
        if metadata['status'] == 'escaped':
            raise ReconError('escaped worker, review required')
        saved_jobs.discard(handle)
        automatic = queue and not both and not approval and tier != 'design'
        compare.prior_attempts = prior if automatic and not saved_jobs else None
        agent = bool(metadata.get('agent_pending') or
                     (not metadata.get('chat_pending') and config.data['models'][model]['kind'] == 'command'))
        budget = waits = None
        # A completed answer on a retired route is still evidence. Finish
        # the paused claim from those results without opening another send
        # or giving the replacement model a fresh attempt allowance.
        retired = (automatic_worker and automatic and not agent and not saved_jobs
                   and metadata['status'] == 'budget' and chat.automatic(metadata)
                   and 'chat_pending' not in metadata and 'agent_pending' not in metadata
                   and metadata['runs'] and metadata['results']
                   and model not in config.data['tiers'][tier]['models']
                   and config.data['models'][model].get('transport', 'http') == 'http'
                   and all(r['status'] == 'completed' and r.get('cost') is not None
                           and not r.get('delivery_uncertain') for r in metadata['runs']))
        if retired:
            if metadata['task'] != binding or metadata['attempts'] != config.data['tiers'][tier]['attempts']:
                raise ReconError('changed paused worker binding')
            workers.inspect_job(folder, metadata, metadata['attempts'])
        elif agent and metadata['runs']:
            if metadata.get('agent_pending') or metadata['status'] == 'running':
                recover_agent(config, folder, metadata, compare)
        elif (metadata.get('chat_pending') or not metadata['runs'] or
              metadata['status'] in ('interrupted', 'running', 'budget')):
            try:
                result = workers.run(config, tier, model, folder, compare, trial=pilot)
            except ReconError as error:
                # Another request paused the entry before this job's next request. Nothing was sent.
                if str(error) != f'models.{model}: paused' or not (
                        _other(config, session, tier, model, refused)
                        or not metadata['runs'] and _back(config, session, tier, model, refused)):
                    raise
                result = dict(status='budget', reason=str(error))
            if result['status'] == 'budget':
                budget = result['reason']
            metadata = workers.read_job(folder)
        if budget and 'chat_pending' not in metadata and 'agent_pending' not in metadata:
            # The entry refused the job's next request before sending it. Each entry stands back once in a visit, so
            # a visit ends.
            other, taken = _other(config, session, tier, model, refused), _taken(session, tier)
            if not metadata['runs'] and (
                    (other not in taken or _other(config, session, tier, model, refused, taken)) if other
                    else _back(config, session, tier, model, refused)):
                # The job has sent no request. The pair takes the next entry of its tier which takes one, or, if none
                # does, its first entry, whose refusal stops the visit as without a choice, see _settle.
                refused.add(model)
                route.insert(position+1, [tier, model])
                continue
            if other:
                # The job keeps its entry and what it has left, as the refusal left it, for a later visit of the
                # session. The other entries take the requests of other jobs, so the visit goes on with the next tier.
                refused.add(model)
                waits, budget = True, None
        workers.flush_rows(config, folder, metadata)
        usage.record_usage(config, folder, metadata)
        measured = list(submissions(folder, metadata, compare))
        header = (header_request(folder, metadata, function, agent)
                  if tier != 'design' and (not both or compare.retry) else '')
        if compare.retry:
            if not compare.retry.record and type_retry.requested(header, compare.retry.owner):
                candidates = [i for i, e in enumerate(measured) if e['state'] not in ('refused', 'exact')]
                if candidates:
                    i = candidates[-1]
                    chosen = measured[i]['candidate']
                    content = (compare.base/chosen/'body').read_bytes()
                    if sha256(content).hexdigest() != chosen:
                        raise ReconError('changed type retry candidate')
                    measured[i] = compare.evaluate(content, request=header)
                else:
                    report['type_retry'] = dict(status='skipped', reason='no eligible saved candidate')
            if compare.retry.record:
                report['type_retry'] = compare.retry.record
        report['runs'].append(report_for(folder, metadata, measured))
        stop = metadata.get('reason') if chat.automatic(metadata) else None
        if stop in (chat.TRUNCATED, chat.REPEATED):
            report['runs'][-1]['reason'] = stop
        submissions_seen.extend(measured)
        for evidence in measured:
            if not best or ranking(evidence) > ranking(best):
                best = evidence
        if guided and header:
            report['header_request'] = header
        if budget:
            report.update(status='budget', reason=budget, best=best)
            report['retained'], report['strongest'] = retained(compare, submissions_seen, seed)
            atomic_json(path.with_suffix('.report.json'), report)
            return report
        if not waits:
            workers.finish_recovered(config, folder, metadata)
        if retired:
            report['reason'] = 'budget-paused route retired after saved comparisons'
            break
        if best and best['state'] == 'exact' and not both:
            break
        # A duplicate body or exhausted tier can end the chat before its
        # next-send guard runs. Check that final pair before escalating.
        if (automatic and not header and compare.open_dependencies is not None
                and (stalled := compare.stagnation(metadata))):
            report.update(reason=compare.stall_reason, stagnation=stalled)
            break
        if not saved_jobs and (stop == chat.TRUNCATED or stop == chat.REPEATED and (
                tier == route[-1][0] or compare.repeated(metadata, earlier_tier=True))):
            # A stronger tier may try a fresh expression after a repeat.
            # Stop if it repeats a body already measured by an earlier tier.
            report['reason'] = stop
            break
        if queue and not both and best:
            from .auto_blockers import data_only
            if data_only(best):
                # Preserve the comparison for a unit trial. Changing the
                # same body again cannot resolve a missing BSS binding.
                break
        if automatic and not header:
            if compare.open_dependencies is None and (
                    tier != route[-1][0] or metadata.get('reason') == compare.stall_reason):
                if stalled := compare.stagnation(metadata):
                    report.update(reason=compare.stall_reason, stagnation=stalled)
                    break
            prior.extend(_attempts(metadata))
        if not both and tier != 'design':
            request = header
            if request and not guided and 'design' in config.data['tiers']:
                if 'design' not in session:
                    session['design'] = config.data['tiers']['design']['models'][0]
                    atomic_json(path, session)
                route.append(['design', session['design']])
    unit.check_inputs()
    if compare.retry:
        if type_retry.approved(config, task, pilot) != approval:
            raise ReconError('type plan changed before acceptance')
        if compare.retry.item:
            compare.retry.checked_ledger(compare.retry.record['validation'])
    report.update(status='parked', best=best)
    report['retained'], report['strongest'] = retained(compare, submissions_seen, seed)
    if request:
        report['header_request'] = request
    if best and best['state'] == 'exact':
        body = (compare.base/best['candidate']/'body').read_bytes()
        if sha256(body).hexdigest() != best['candidate']:
            raise ReconError('changed accepted candidate')
        if pilot:
            fresh = compare.evaluate(body)
            if fresh != best:
                raise ReconError('pilot evidence changed before acceptance')
            report.update(status='exact', action='pilot only')
        else:
            publish(unit, path, session, unit.body(body), best)
            report.update(status='exact', action='source and receipt ready for review')
    atomic_json(path.with_suffix('.report.json'), report)
    return report
