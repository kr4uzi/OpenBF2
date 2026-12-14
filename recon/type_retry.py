"""One coordinator-owned declaration retry for a saved pilot submission."""
from hashlib import sha256
import json
import re

from . import build, type_check, types
from .comparison import body_bytes
from .config import ReconError
from .type_signatures import qualified
from .util import atomic_json, digest


def require(ok, message):
    if not ok:
        raise ReconError('type retry: '+message)


def approved(config, task, pilot):
    if 'type_plan' not in task:
        return None
    require(pilot, 'only available with --pilot')
    ref = task['type_plan']
    require(isinstance(ref, dict) and set(ref)-{'before_sha256'} == {'path', 'sha256'} and
            all(isinstance(ref[k], str) and re.fullmatch('[0-9a-f]{64}', ref[k])
                for k in ref.keys()-{'path'}), 'expected a pinned type plan')
    path = build.tree_path(config.root, ref['path'])
    require(path.resolve() == path and path.is_file(), 'missing or linked type plan')
    data = path.read_bytes()
    require(sha256(data).hexdigest() == ref['sha256'], 'changed type plan')
    try:
        plan = json.loads(data, object_pairs_hook=types.unique)
        require(isinstance(plan, dict), 'expected plan object')
        require(isinstance(plan.get('table'), str) and plan['table'].startswith('_ZTV'),
                'expected type table')
        owner = qualified(plan['table'])
    except ValueError as error:
        raise ReconError('type retry: invalid plan') from error
    return plan, owner


def requested(text, owner):
    """A model can name only the type. It cannot choose a file, plan or declaration."""
    try:
        row = json.loads(text.removeprefix('HEADER REQUEST').strip(), object_pairs_hook=types.unique)
    except (ValueError, RecursionError):
        return False
    return (isinstance(row, dict) and set(row) == {'type', 'reason'} and row['type'] == owner
            and isinstance(row['reason'], str) and bool(row['reason'].strip()))


def missing(measurement, owner):
    if measurement['state'] != 'compile_failed':
        return False
    pattern = r'(?<![\w:])(?:'+re.escape(owner)+'|'+re.escape(owner.split('::')[-1])+r')(?!\w)'
    for line in measurement['diagnostics'].splitlines():
        if (re.search(pattern, line) and re.search(
                r'incomplete type|undefined type|forward declaration of|has no member|no member named|'
                r'does not name a type|has not been declared|undeclared|not declared', line)):
            return True
    return False


def correspond(unit, item):
    """Only the marked body may differ from the proposed translation unit.

    The generator may move definitions into the header. Applying that header
    over an unrelated implementation could duplicate or hide definitions.
    """
    doc, spec = item.doc, unit.profile['spec']
    require(doc['program'] == unit.program and doc['program_sha256'] == unit.profile['program_sha256']
            and doc['kit'] == spec['kit'] and doc['language'] == unit.profile['language'] == 'c++'
            and doc['options']+['-D'+m for m in doc['macros']] == spec['options'],
            'program or compiler settings differ from the approved snapshot')
    relative = unit.source.removeprefix('src/')
    require(doc['units'].get(unit.unit) == item.prefix+relative, 'source outside approved unit')
    target = item.proposed[relative].encode()
    slot = unit.record['bodies'][unit.task['symbol']]
    original = unit.body(b'{}')
    prefix = original.partition(f'/* recon:{slot} */'.encode())[0].rstrip()
    suffix = original.partition(f'/* end:{slot} */'.encode())[2].lstrip()
    require(target.startswith(prefix) and target.endswith(suffix),
            'source outside the body differs from the checked implementation')
    body_bytes(target[len(prefix):len(target)-len(suffix)])
    header = item.plan['header']
    expected = unit.task['type_plan'].get('before_sha256', sha256(item.sources[header].encode()).hexdigest())
    require(unit.inputs.get('src/'+header) == expected, 'header preimage differs')
    replacement = item.proposed[header].encode()
    require(sha256(replacement).hexdigest() != expected, 'no header change')
    return {'src/'+header: replacement}


class Retry:
    """The retry belongs to one candidate, even across tiers and interruptions."""

    def __init__(self, unit, approval, context, session, path):
        require(unit.pilot and unit.task['type_plan'] == session.get('type_plan'),
                'retry requires the saved pilot approval')
        self.unit, self.context = unit, context
        self.plan, self.owner = approval
        self.session, self.path = session, path
        self.item = None
        self.record = session.get('type_retry')
        if self.record:
            require(self.record['context'] == context, 'comparison inputs changed since retry')

    def save(self):
        self.session['type_retry'] = self.record
        atomic_json(self.path, self.session)

    def checked_ledger(self, evidence):
        path = build.tree_path(self.unit.config.root, evidence['ledger'])
        require(path.resolve() == path and path.is_file(), 'missing or linked type ledger')
        data = path.read_bytes()
        require(sha256(data).hexdigest() == evidence['ledger_sha256'], 'changed type ledger')
        return json.loads(data)

    def prepare(self):
        unit = self.unit
        ref = unit.task['type_plan']
        require(approved(unit.config, unit.task, unit.pilot) == (self.plan, self.owner),
                'changed type plan before retry')
        item = types.proposal(unit.config, ref['path'])
        require(item.plan == self.plan and item.interface['owner'] == self.owner and
                approved(unit.config, unit.task, unit.pilot) == (self.plan, self.owner),
                'changed proposal inputs')
        self.overlay = correspond(unit, item)
        saved = self.record.get('validation')
        if saved:
            require(saved['proposal'] == item.folder.name, 'changed proposal')
            self.checked_ledger(saved)
        result = type_check.run(item)
        require(result['status'] == 'measured' and not result['failures'] and unit.unit in result['consumed'],
                'type checks failed or unit did not consume the declaration')
        evidence = dict(proposal=item.folder.name, ledger=result['ledger'],
                        ledger_sha256=result['ledger_sha256'])
        require(not saved or saved == evidence, 'type evidence changed on recheck')
        ledger = self.checked_ledger(evidence)
        require(ledger['proposal'] == item.folder.name and ledger['plan'] == self.plan
                and ledger['original'] == unit.profile['program_sha256']
                and ledger['compiler'] == unit.profile['compiler_sha256']
                and ledger['judge'] == unit.identity['judge'] and not ledger['header']['failures']
                and ledger['header']['sha256'] == sha256(self.overlay['src/'+item.plan['header']]).hexdigest(),
                'ledger differs from retry inputs')
        if not saved:
            self.record.update(validation=evidence, status='validated')
            self.save()
        self.item = item

    def finish(self, measured):
        signature = digest(measured)
        require(self.record.get('result', signature) == signature, 'retry result changed on recheck')
        self.record.update(status='compared', state=measured['state'], result=signature)
        self.save()

    def evaluate(self, candidate, source, original, request):
        if not self.record:
            if requested(request, self.owner):
                trigger = 'header_request'
            elif missing(original, self.owner):
                trigger = 'compiler'
            else:
                return None
            self.record = dict(context=self.context, candidate=candidate, owner=self.owner,
                               trigger=trigger, status='pending')
            self.save()
        if self.record['candidate'] != candidate or self.record['status'] == 'blocked':
            return None
        try:
            if self.item is None:
                self.prepare()
            result = self.unit.measure({self.unit.source: source, **self.overlay})
            expected = {'/checkout/src/'+path: sha256(text.encode()).hexdigest()
                        for path, text in self.item.proposed.items()}
            expected['/checkout/'+self.unit.source] = sha256(source).hexdigest()
            consumed = {v['path']: v['sha256'] for v in result['dependencies'].values() if v != 'kit'}
            require(all(expected.get(k) == v for k, v in consumed.items()) and
                    all('/checkout/'+k in consumed for k in (*self.overlay, self.unit.source)),
                    'retry did not consume the approved source and header dependencies')
        except (ReconError, ValueError, OSError, KeyError) as error:
            if self.record.get('status') == 'compared':
                raise ReconError('type retry recheck failed: '+str(error)) from error
            self.record.update(status='blocked', reason=str(error)[:2048])
            self.save()
            return None
        return result
