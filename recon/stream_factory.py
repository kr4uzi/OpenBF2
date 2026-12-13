"""Compare the stream factory at its registration site in an isolated eighth unit."""
from hashlib import sha256
import json
import re

from match.layout import derive
from . import (assessment, build, calibration, stream_checks, stream_peers,
               stream_registration, type_batch, type_check)
from .util import atomic_bytes, atomic_json, digest


MODULE_PATH = 'IO/ModuleFile.cpp'
MODULE = '33:5514'
IDS = 'Core/Ids.h'
MANAGER = 'Core/ClassManager.h'
PINS = {
    IDS: 'b82f6312f01555ca1f3b59e2fb9906728d3ff0daa8498d8bbb03b14155f38375',
    MANAGER: '5b11d3c4a5b5bb98858fac51bcb710e379437ca3b613f954b84ab212bf295c77',
    stream_checks.SOURCE: 'c734f44b2d438fb835e950111bf99e1e6fbf6dfd2d7e98cd420e1122e1aee054',
}
CONSTRUCTOR = '''
    ClassRegInfo(unsigned int id, const std::string& label, IBase* (*fn)(unsigned int, IBase*))
        : classId(id), name(label), create(fn) {}
'''
# The isolated consumer needs the registration interface and its two extensions.
MODULE_DECL = '''namespace dice { namespace hfe {
class IModule : public IClassServer
{
public:
    virtual bool init() = 0;
    virtual bool close() = 0;
};

namespace io {
class FileModule : public IModule
{
public:
    virtual void addRef();
    virtual int getRef();
    virtual int release();
    virtual void* queryInterface(unsigned int) const;
    virtual void getClassList(std::vector<ClassRegInfo>&);
    virtual void getSingletonList(std::vector<SingletonRegInfo>&);
    virtual bool init();
    virtual bool close();
private:
    int m_refCount;
};
'''


def candidate(sources, rows, peers):
    """Move the recovered body to the consumer and apply its pattern in registration order."""
    if MODULE_PATH in sources:
        raise ValueError('existing registration source')
    for path, pin in PINS.items():
        if path not in sources or sha256(sources[path].encode()).hexdigest() != pin:
            raise ValueError('changed factory input '+path)
    observed = [(r['name'], r['label'], r['value']) for r in rows]
    if observed != [(n, 'dice.hfe.io.'+label, value) for n, label, value, _ in stream_registration.EXPECTED]:
        raise ValueError('changed registration order or identity')
    result = sources.copy()
    source = sources[stream_checks.SOURCE]
    marker = '// create -'
    signature = 'IBase* MemStream::create('
    if source.count(marker) != 1 or source.count(signature) != 1 or not peers.strip():
        raise ValueError('expected one factory and its declaration context')
    comment = source.index(marker)
    start = source.index(signature, comment)
    if any(not line.startswith('//') for line in source[comment:start].splitlines()):
        raise ValueError('unexpected code before the factory')
    end = source.index('\n}', start)+2
    factory = source[start:end]
    result[stream_checks.SOURCE] = source[:comment]+source[end:].lstrip()
    head = 'struct ClassRegInfo\n{'
    if sources[MANAGER].count(head) != 1:
        raise ValueError('unexpected class registration declaration')
    result[MANAGER] = sources[MANAGER].replace(head, head+CONSTRUCTOR)
    definitions, registrations = [], []
    for row in rows:
        name, label = row['name'], row['label']
        cid = 'CID_'+name
        pattern = r'^const unsigned int '+cid+r'\s*= '+str(row['value'])+r'u?;'
        result[IDS], count = re.subn(pattern, 'extern const unsigned int '+cid+';', result[IDS], flags=re.M)
        if count != 1:
            raise ValueError('expected one matching identifier '+cid)
        definitions.append('inline '+factory.replace('MemStream', name))
        registrations.append('    out.push_back(ClassRegInfo('+cid+', "'+label+'", &'+name+'::create));')
    result[MODULE_PATH] = '\n'.join(['#include "../Core/ClassManager.h"', '#include "Stream/MemStream.h"',
        peers, MODULE_DECL, '\n\n'.join(definitions), '',
        'void FileModule::getClassList(std::vector<ClassRegInfo>& out)', '{', *registrations, '}', '} } }', ''])
    return result


def placement(program, evidence):
    """Keep the original file candidates distinct from the file used for compilation."""
    expected = {evidence['consumer'], *(r['symbol'] for r in evidence['rows'])}
    entries, files = {}, {}
    for row in derive(program)[0]:
        sid = f"{row['symbol_table']}:{row['symbol_index']}"
        if sid not in expected:
            continue
        possible = json.loads(row['unit_candidates'] or '[]')
        if row['unit_basis'] != 'ambiguous' or not any(
                f"{p['table']}:{p['index']}" == MODULE and p['file'] == 'ModuleFile.cpp' for p in possible):
            raise ValueError('unexpected file candidates for '+sid)
        files[sid] = possible
        entries[sid] = dict(row, unit=MODULE, symbol=sid)
    if entries.keys() != expected or len(expected) != 7:
        raise ValueError('missing or repeated registration target')
    return entries, files


def verified(evidence, checks, unit):
    """Require the unit judgment and each named pointer field as well as the individual bodies."""
    caller = evidence['consumer']
    symbols = {caller, *(r['symbol'] for r in evidence['rows'])}
    if (checks.keys() != symbols or unit['binding_conflicts']
            or any(checks[s]['state'] != 'exact' or not type_check.supported(unit, s) for s in symbols)):
        return False
    for row in evidence['rows']:
        fields = [f for f in checks[caller]['relocation_fields'] if f['offset'] == row['offset']]
        if len(fields) != 1:
            return False
        field = fields[0]
        if (field['kind'] != 'R_386_32' or field['state'] != 'equal'
                or field['candidate_target'] != row['target'] or field['original_target'] != row['target']
                or unit['functions'][row['symbol']]['name'] != row['target']):
            return False
    return True


def moved(old, current, module, symbol):
    """Only an identical, previously misbound body can change units in this experiment."""
    prior = old['functions'].get(symbol)
    fact = 'checks function '+symbol
    return bool(prior and prior['state'] == 'exact' and not prior['pending']
                and prior['name'] in old['binding_conflicts'] and fact in old['facts']
                and symbol not in current['functions'] and type_check.supported(module, symbol)
                and module['functions'][symbol]['name'] == prior['name']
                and fact in module['facts'] and 'binding '+symbol in module['facts'])


def compare(item, search, before, after, evidence):
    prior, objects = before
    result, changed = after
    owner = item.plan['unit']
    if (prior['spec'] != result['spec'] or prior['checks'].keys() != result['checks'].keys()
            or objects.keys() != item.doc['units'].keys() or changed.keys() != objects.keys() | {MODULE}):
        raise ValueError('different registration controls')
    lost = [s for s, row in prior['checks'].items()
            if row['state'] == 'exact' and result['checks'][s]['state'] != 'exact']
    entries, files = placement(search.program, evidence)
    counts, checks = calibration.score(entries, search.program, {MODULE: changed[MODULE]})
    observe = type_batch.observe_once()
    units = {k: observe(search.program, o, k, item.evidence) for k, o in changed.items()}
    module = units[MODULE]
    failures = ['lost probe matches'] if lost else []
    if not verified(evidence, checks, module):
        failures.append('unverified registration or factory')
    # Preserve the local delta in full, including the displaced body. Require
    # that exact identity in the new unit with the correct binding.
    symbol = evidence['factory']
    losses = {}
    transfer = moved(observe(search.program, objects[owner], owner, item.evidence),
                     units[owner], module, symbol)
    if not transfer:
        failures.append('factory transfer unverified')
    for key, obj in objects.items():
        old = observe(search.program, obj, key, item.evidence)
        losses[key] = assessment.regressions(old, units[key])
        expected = ['checks function '+symbol] if key == owner else []
        if losses[key] != expected:
            failures.append('unexpected unit changes '+key)
    stream = type_check.type_checks(item.evidence, units[owner])
    allocations = stream['allocations']
    if (len(allocations) != 1 or allocations[0]['symbol'] != symbol or not allocations[0]['agrees']
            or not type_check.supported(units[owner], allocations[0]['constructor'])):
        failures.append('unconfirmed stream allocation')
    if (stream['binding_conflicts'] or stream['open_methods'] or stream['open_types']
            or stream['open_thunks'] or stream['unconfirmed_vptr_offsets']
            or not all(field['corroborated'] for field in stream['fields'].values())):
        failures.append('unconfirmed stream properties')
    for sid, row in entries.items():
        if [k for k, obj in changed.items() if obj.functions.get(row['name'])] != [MODULE]:
            failures.append('missing or duplicated definition '+sid)
    for key, row in result['builds'].items():
        required = ({item.plan['header'], IDS, MANAGER, 'Core/SmartPtr.h', MODULE_PATH} if key == MODULE else
                    {p for p in (item.plan['header'], IDS, MANAGER) if '/checkout/'+item.prefix+p
                     in prior['builds'][key]['dependencies']})
        if any('/checkout/'+item.prefix+p not in row['dependencies'] for p in required):
            failures.append('missing registration dependency '+key)
    return dict(status='blocked' if failures else 'measured', failures=failures, counts=counts,
                before=prior['scores']['probes'], after=result['scores']['probes'], lost_probes=lost,
                transfer=dict(symbol=symbol, previous=owner, candidate=MODULE, corroborated=transfer),
                local_losses=losses, stream=stream, module=module, functions=checks, file_candidates=files,
                measurements=[digest(prior), digest(result)])


def run(item):
    if item.plan.get('refinement') != 'stream-interfaces':
        raise ValueError('expected the stream interfaces plan')
    folder = build.tree_path(item.folder, 'factories')
    if folder.resolve() != folder:
        raise ValueError('linked factory output')
    path = folder/'report.json'
    atomic_json(path, dict(status='incomplete', proposal=item.folder.name))
    search = calibration.prepare(item.config, item.doc, [])
    evidence = stream_registration.collect(search.program)
    sources = candidate(item.proposed, evidence['rows'], stream_peers.declarations(item.config))
    for name in (*PINS, MODULE_PATH):
        atomic_bytes(build.tree_path(folder, 'candidate/'+name), sources[name].encode())
    before = type_check.measure(item, search, item.proposed, folder/'before')
    after = type_check.measure(item, search, sources, folder/'after', companion=(MODULE, MODULE_PATH))
    result = compare(item, search, before, after, evidence)
    result.update(scope='isolated', proposal=item.folder.name, original=item.evidence['original'],
                  evidence=evidence, module_candidate=MODULE, ownership='ambiguous')
    atomic_json(path, result)
    return {k: result[k] for k in ('status', 'scope', 'failures', 'counts', 'ownership', 'after')} | dict(
        report=str(path.relative_to(item.config.root)))
