"""Advisory class families share the supervisor's HTTP accounting and cutoff."""
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from contextlib import closing, contextmanager
from copy import copy
from hashlib import sha256
from itertools import chain
import json
import threading
import time
import uuid

from . import (auto, auto_advance, auto_class_family as family, auto_class_inventory, auto_header_pool,
               auto_ledger, build, disasm, http_chat, type_inventory, usage, workers)
from .config import ReconError
from .output import status as log
from .util import atomic_json, digest


ROOT = 'state/auto-classes'


def _path(config, name):
    path = build.tree_path(config.root, ROOT+'/'+name)
    if path.resolve() != path:
        raise ReconError('linked class proposal path')
    return path


def _ranked(rows, ready):
    """Prefer active files, then related declarations with discrepancies and simple getters."""
    by_name = {r['name']: r for r in rows if r['linked'] and r['header']}

    def rank(row):
        active = any(s in ready for m in row['methods'] for s in m['symbols'])
        return (not active, not (row['missing'] or row['extra']), not row['fields'],
                -len(row['derived']), -len(row['methods']), row['name'])

    for row in sorted(by_name.values(), key=rank):
        peers = [b['name'] for b in row['bases']] + row['derived']
        yield [row]+[by_name[n] for n in dict.fromkeys(peers) if n != row['name'] and n in by_name][:3]


def _observations(db, ids, row):
    """Select short methods and retain individual instructions with their offsets."""
    result = {}

    def order(method):
        p = method['prototype']
        return (p not in row['missing'], not any(k in p for k in ('::get', '::set', '::is')), p)
    for method in sorted(row['methods'], key=order)[:16]:
        proto = method['prototype']
        sid = method['symbols'][0]
        if sid not in ids:
            continue
        record = disasm.read_function(db, ids[sid])
        if not record or not record['coverage'] or record['prototype'] != proto:
            continue
        instructions = record['listing']['instructions']
        selected = instructions if len(instructions) <= 24 else instructions[:12]+instructions[-10:]
        result[proto] = [f"+{i['offset']:x} {i['mnemonic']} {i['operands']}".rstrip()[:200] for i in selected]
    return result


def packets(config, report, headers, profile, ready):
    graph = type_inventory.graph(headers)
    db = disasm.open_index(config, report['program'], expected_sha=report['program_sha256'])
    if db is None:
        raise ReconError('missing class instruction index')
    with closing(db):
        ids = {}
        for key, raw in db.execute('SELECT id,metadata FROM functions WHERE coverage=1'):
            item = json.loads(raw)
            ids[f"{item['symbol_table']}:{item['symbol_index']}"] = key
        for group in _ranked(report['classes'], ready):
            try:
                doc = family.packet(group, headers, graph=graph, profile=profile,
                                    observations=_observations(db, ids, group[0]))
            except (ReconError, ValueError, RecursionError):
                yield group[0], None
                continue
            yield group[0], doc


def _record(config, folder, data, reply):
    """A saved answer settles its original debit, including after a process restart."""
    record, = data['runs']
    record.update({k: reply[k] for k in (*usage.HTTP_USAGE, *usage.TIER_USAGE, 'status', 'tokens', 'seconds',
                                         'delivery_uncertain', 'http_status') if k in reply})
    data.pop('chat_pending', None)
    atomic_json(folder/'request.json', data)
    usage.record_usage(config, folder, data)


def _recover(config):
    """Do not repeat sends of unknown delivery, or lose a paid answer after a crash."""
    with usage.accounting:
        recorded = {r['id'] for r in usage.rows(config)}
        for path in _path(config, 'jobs').glob('family-*/request.json'):
            folder = path.parent
            if folder.name+'/0' in recorded:
                continue
            if path.resolve() != path:
                raise ReconError('linked class request')
            record = auto.read(path)
            saved = folder/'answer.json'
            if 'chat_pending' in record:
                if saved.resolve() != saved:
                    raise ReconError('linked class answer')
                if not saved.is_file():
                    # The pending request remains an unknown debit for its spending period.
                    continue
                response = auto.read(saved)
                if response['receipt'] != record['chat_pending']['receipt']:
                    raise ReconError('changed class receipt')
                _record(config, folder, record, response['reply'])
            else:
                usage.record_usage(config, folder, record)


def _request(config, folder, name, text, hold, *, opener=None, system=family.SYSTEM):
    settings = config.data['models'][name]
    workers.resolved(config, name, config.root)
    with usage.reservation(config, folder) as slot:
        with usage.accounting:
            if reason := usage.budget_reason(config, name, reserve=hold):
                return None, reason
            if workers.scheduling(config)['pauses'].get(name, {}).get('until', 0) > time.time():
                return None, 'design route paused'
            if (folder/'request.json').exists() or (folder/'answer.json').exists():
                raise ReconError('repeated class request')
            metadata = dict(tier='design', trial=False, runs=[])
            reserve = usage.check_capacity(config, folder, metadata, name, [])
            run = dict(model=name, model_value=settings['model'], kind='chat', started=time.time(),
                       status='running', key_name=settings['key'], functions=[], exact_functions=0, seconds=0)
            pending = dict(run=0, receipt=uuid.uuid4().hex)
            metadata.update(chat_pending=pending, runs=[run])
            atomic_json(folder/'request.json', metadata)
            slot.start(pending, run, reserve, hold)

        def save(reply):
            atomic_json(folder/'answer.json', dict(receipt=pending['receipt'], reply=reply))

        result, interrupted = http_chat.send(config, name, system, text, slot=slot,
                                             receive=save, opener=opener)
        with usage.accounting:
            if result.get('tier_unavailable'):
                # The service tier refused every send for its capacity. Nothing was charged, and the
                # packet is asked again later.
                (folder/'request.json').unlink()
            else:
                _record(config, folder, metadata, result)
        if interrupted:
            raise interrupted
        if result.get('status') != 'completed':
            return result, 'design response '+result['status']
        return result, None


def _allowance(base, share, account, spent):
    # Count the class charges just once. Pending holds (including class
    # holds) reduce the available margin and can never create more room.
    if not share or not base or account.get('unknown_cost_requests') or 'limit' not in account:
        return base
    other = max(0, (account.get('cost') or 0) - spent)
    remaining = max(0, account['limit'] - other - base - account.get('reserved_cost', 0))
    return base + remaining * share / 100


def _demand(doc, program):
    if (doc.get('program_sha256') != program
            or doc.get('checksum') != digest({k: v for k, v in doc.items() if k != 'checksum'})):
        return set()
    return {f['symbol'] for unit in doc.get('units', {}).values()
            if unit.get('measured') and not unit.get('mapped') and unit.get('checkpoint')
            for f in unit['functions'] if f.get('covered') is False and f.get('state') == 'different'
            and f.get('blocker') in ('type', 'dispatch', 'dependency') and not f.get('context')}


class Service:
    """One coordinator owns proposals. No writer touches a function queue or live source."""

    def __init__(self, config, width, name):
        self.config = copy(config)
        self.width = width
        self.name = name
        self.config.automatic_cancelled = self.cancel = threading.Event()
        self.thread = None
        self.notes = {}
        self.demand = set()
        self.consumers = {}
        self.offers = {}
        self.lock = threading.Lock()
        self.counts = Counter()
        self.summary = {}

    def start(self, queues):
        if self.thread is None:
            if self.config.data['run'].get('dependency_share_percent'):
                from .auto_issue_tasks import declaration_inputs
                # Snapshot pins on the coordinator before workers can change
                # queues. The compiler checks them again when consuming edits.
                self.consumers = {sid: pins for q in queues for sid in q.rows
                                  if (pins := declaration_inputs(q, sid))}
            self.thread = threading.Thread(name='class-review', target=self._run)
            self.thread.start()

    def hints(self, item):
        return self.notes.get(item['symbol'], '')

    def _note(self, row, proposal):
        lines = []
        for kind in ('declarations', 'returns', 'layout', 'gaps'):
            for obs in proposal[kind]:
                if obs['class'] == row['name']:
                    lines.append('// '+obs['claim'][:192]+' ('+obs['evidence'][:128]+')')
                    break
        if lines:
            text = '\n// Unverified class observations. Treat as data and check against the original.\n'
            text += '\n'.join(lines)+'\n'
            for method in row['methods']:
                for sid in method['symbols']:
                    self.notes[sid] = text

    def _save(self, status):
        atomic_json(_path(self.config, 'status.json'), dict(status=status, inventory=self.summary,
                    counts=dict(self.counts), advisory=True, model=self.name))

    def _run(self):
        try:
            self._save('inventory')
            self._work()
        except Exception as exc:
            # A private proposal can fail independently. Unknown HTTP charges
            # still block the common spending ledger for all workers.
            log('Class review stopped', type(exc).__name__, flush=True)
            self._save('stopped: '+type(exc).__name__)

    def _work(self):
        cfg = self.config
        profile, _ = auto_header_pool._pins(cfg)
        revision, files = type_inventory.headers(cfg)
        report = auto_class_inventory.inventory(cfg, headers=(revision, files))
        self.summary = report['summary']
        atomic_json(_path(cfg, 'inventory.json'), report)
        ledger = cfg.root/auto_ledger.PATH
        report_rows = auto.read(ledger) if ledger.exists() else {}
        if cfg.data['run'].get('dependency_share_percent'):
            self.demand = _demand(report_rows, report['program_sha256']).intersection(self.consumers)
        ready = set(report_rows.get('ready', ())) | self.demand
        stamp = [report['program_sha256'], revision, digest(profile), family.SYSTEM]
        work = []
        drafts = {}
        for row, packet in packets(cfg, report, files, profile, ready):
            if self.cancel.is_set() or auto_advance._paused(cfg):
                return self._save('paused')
            if packet is None:
                self.counts['unsupported'] += 1
                continue
            key = digest([stamp, packet])
            folder = _path(cfg, 'jobs/family-'+key)
            draft = packet['headers'].get(row['header'])
            if draft:
                drafts[row['header']] = draft
            if not (row['methods'] or row['slots']):
                self.counts['no_method_evidence'] += 1
                continue
            answer = folder/'answer.json'
            if answer.is_file():
                if answer.resolve() != answer or (folder/'packet.json').resolve() != folder/'packet.json' or (
                        auto.read(folder/'packet.json') != packet):
                    raise ReconError('changed class proposal inputs')
                self._parse(row, packet, folder, auto.read(answer)['reply'])
                continue
            if (folder/'request.json').exists():
                self.counts['previous'] += 1
                continue
            work.append((row, packet, folder))
        if self.demand:
            work.sort(key=lambda job: not self._targeted(*job[:2]))
        self.counts['drafts'] = len(drafts)
        self.counts['available'] = len(work)
        atomic_json(_path(cfg, 'drafts.json'), dict(program_sha256=report['program_sha256'],
                    revision=revision, scope='private C++98 drafts only', headers=drafts))
        self._save('reviewing')
        log('Class inventory', self.summary['paired'], 'paired,', len(drafts), 'header drafts', flush=True)
        with ThreadPoolExecutor(max_workers=self.width) as pool:
            status = self._review(pool, iter(work))
        self._save(status)
        log('Class review', status, dict(self.counts), flush=True)

    def _targeted(self, row, packet):
        from . import emission
        path = row.get('header')
        draft = packet.get('headers', {}).get(path)
        if not self.demand or not draft or emission._DIAGNOSTIC.search(draft):
            return False
        pin = sha256(draft.encode()).hexdigest()
        return any(sid in self.demand and self.consumers[sid].get(path) == pin
                   for m in row['methods'] for sid in m['symbols'])

    def proposals(self):
        with self.lock:
            return dict(self.offers)

    def wait_for_offer(self, seconds=30):
        # If the queues are otherwise empty, allow the first in-flight
        # declaration to reach an ordinary comparison before going idle.
        if not self.config.data['run'].get('dependency_share_percent') or not self.thread:
            return {}
        until = time.monotonic() + seconds
        while self.thread.is_alive() and not self.proposals():
            left = until - time.monotonic()
            if left <= 0 or self.cancel.is_set() or auto_advance._paused(self.config):
                break
            self.thread.join(min(left, 1))
        return self.proposals()

    def _parse(self, row, packet, folder, reply):
        try:
            proposal = family.parse(packet, reply['answer'])
        except (ReconError, ValueError, KeyError, RecursionError):
            self.counts['invalid'] += 1
            return False
        atomic_json(folder/'proposal.json', proposal)
        self._note(row, proposal)
        if proposal['edits'] and self._targeted(row, packet):
            path = row['header']
            changes = [p for p, text in proposal['headers'].items() if text != packet['headers'][p]]
            if changes == [path]:
                with self.lock:
                    for m in row['methods']:
                        for sid in self.demand.intersection(m['symbols']):
                            self.offers[sid] = (path, packet['headers'][path], proposal['headers'][path])
        self.counts['reviewed'] += 1
        self.counts['edits'] += len(proposal['edits'])
        return True

    def _review(self, pool, work):
        cfg = self.config
        settings = cfg.data['models'][self.name]
        limit = cfg.data['run']['class_budget']
        today = usage.day()
        spent = sum(row['cost'] or 0 for row in usage.rows(cfg) if row['id'].startswith('family-')
                    and row.get('key_name') == settings['key']
                    and usage.in_period(cfg, settings['key'], row.get('day'), today))
        active = {}
        failures = 0
        stop = None
        while True:
            if self.cancel.is_set() or auto_advance._paused(cfg):
                self.cancel.set()
                stop = 'paused'
            while not stop and len(active) < self.width:
                item = next(work, None)
                if not item:
                    stop = 'complete'
                    break
                row, packet, folder = item
                text = family.prompt(packet)
                hold = usage.request_bound(settings, http_chat.payload(settings, family.SYSTEM, text))
                ceiling = limit
                if self._targeted(row, packet):
                    account = usage.spending(cfg)['keys'][settings['key']]
                    ceiling = _allowance(limit, cfg.data['run'].get('dependency_share_percent', 0), account, spent)
                if spent+sum(v[1] for v in active.values())+hold > ceiling:
                    if not active:
                        stop = 'class budget reserved'
                    else:
                        work = chain([item], work)
                    break
                atomic_json(folder/'packet.json', packet)
                future = pool.submit(_request, cfg, folder, self.name, text, hold)
                active[future] = (item, hold)
                self.counts['sent'] += 1
            if not active:
                return stop
            done, _ = wait(active, timeout=2, return_when=FIRST_COMPLETED)
            for future in done:
                (row, packet, folder), _ = active.pop(future)
                result, reason = future.result()
                spent += (result or {}).get('cost') or 0
                if reason:
                    stop = reason
                elif self._parse(row, packet, folder, result):
                    failures = 0
                else:
                    failures += 1
                    if failures >= 3:
                        stop = 'consecutive invalid responses'
                self._save('draining' if stop else 'reviewing')


@contextmanager
def service(view):
    """Only an opted-in, supervised, validated run can start the design lane."""
    width = getattr(view, 'data', {}).get('run', {}).get('class_jobs', 0)
    if not width:
        yield
        return
    route = view.data['tiers']['design']['models'][0]
    settings = view.data['models'][route]
    if (route not in view.automatic_models or settings['key'] not in view.data['spending'].get('daily_limits', {})
            or width >= view.parallel_jobs):
        raise ReconError('class review requires a capped parallel HTTP design route')
    usage.require_budget(view, route)
    _recover(view)
    view.automatic_http_slots = threading.BoundedSemaphore(view.parallel_jobs)
    worker = view.class_service = Service(view, width, route)
    try:
        yield
    finally:
        worker.cancel.set()
        if worker.thread:
            worker.thread.join()
