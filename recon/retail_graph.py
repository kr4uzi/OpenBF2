"""Infer a bounded family of method locations from linked callers, never object similarity."""
from collections import defaultdict
import re
import struct

from .retail_calls import linux_calls, trace
from .retail_dispatch import highlow
from .type_evidence import key, unique


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def _targets(row):
    return [target for site, target in row['calls']]


def _manager(elf, role):
    suffix = '17ServerVoteManager'+str(len(role))+role+'E'
    fn = unique([s for s in elf.symtab if s.kind == 2 and s.size and
                 s.name.startswith(('_ZN4dice3hfe'+suffix, '_ZNK4dice3hfe'+suffix))], role)
    _require(sum(s.kind == 2 and s.value == fn.value for s in elf.symtab) == 1,
             'aliased manager entry')
    return fn


def _after(targets, predecessor):
    indices = [i for i, target in enumerate(targets) if target == predecessor]
    i = unique(indices, 'predecessor')
    _require(i+1 < len(targets), 'missing successor')
    return targets[i+1]


def _tick(pe, ctor, layout):
    """Find a five-call manager update by the receiver offsets of its two vote arrays."""
    offsets = [base+i*layout['stride'] for base in layout['array_offsets'] for i in (1, 2)]
    found = []
    # Limit this second entry search to the nearby manager code. Neither
    # the frame prefix nor the relative address establishes a function.
    for rva in range((ctor-4096+15) & ~15, ctor+4096, 16):
        try:
            if pe.read_range(rva, 3, executable=True) != b'\x55\x8b\xec':
                continue
            body = trace(pe, rva)
            calls = body['calls']
            if (body['stack_bytes'] != 4 or len(calls) != 5 or len(set(_targets(body))) != 1
                    or body['covered'] != body['size']):
                continue
            # The first four receivers are LEAs from this (ESI), followed
            # by a push of the chosen register and mov ecx,esi. Last is this.
            for (site, _), disp in zip(calls, offsets):
                code = pe.read_range(site-9, 9, executable=True)
                if (code[0] != 0x8d or code[1] & 0xc7 != 0x86
                        or code[2:6] != struct.pack('<I', disp)
                        or code[6] != 0x50+(code[1] >> 3 & 7) or code[7:] != b'\x8b\xce'):
                    break
            else:
                if pe.read_range(calls[-1][0]-3, 3, executable=True) == b'\x56\x8b\xce':
                    found.append(body)
        except ValueError:
            continue
    return unique(found, 'manager tick with two arrays and five calls')


def _manager_calls(elf, db, pe, event):
    roots = {r['role']: r['windows_rva'] for r in event['roots']}
    relocations = highlow(pe)
    receive = trace(pe, roots['receiveVote'], relocations)
    switch = unique(receive['switches'], 'receiveVote dispatch')
    cases = switch['cases']
    _require(receive['stack_bytes'] == 8 and max(cases[1:]) < cases[0], 'unexpected case layout')
    receivers = []
    for branch in cases[1:]:
        # Two pushes and one direct call. Avoid inferring case labels from
        # physical block order, which differs across the two compilers.
        _require(pe.read_range(branch, 3, executable=True) == b'\x57\x53\xe8',
                 'unexpected receive case')
        entry = unique([dest for pc, dest in receive['calls'] if pc == branch+2], 'vote handler')
        receivers.append(trace(pe, entry))
    _require(len({r['rva'] for r in receivers}) == 3 and all(
        r['stack_bytes'] == 8 and _targets(r).count(roots['manager_ctor']) == 1 for r in receivers),
        'inconsistent event handlers')
    singleton = pe.read_range(roots['getInstance']+1, 4, executable=True)
    for row in receivers:
        (first, ctor), (last, _) = row['calls'][-2:]
        _require(ctor == roots['manager_ctor'] and last-first == 35 and first+10 in relocations and
                 pe.read_range(first+5, 9, executable=True) == b'\xeb\x02\x33\xc0\xa3'+singleton and
                 pe.read_range(last-2, 2, executable=True) == b'\x8b\xc8',
                 'vote handler lost its singleton receiver')
    cast = unique(list({_after(_targets(r), roots['manager_ctor']) for r in receivers}),
                  'common vote handler call after singleton construction')
    client = _after([dest for pc, dest in receive['calls'] if pc >= cases[0]], roots['getInstance'])
    site = unique([pc for pc, dest in receive['calls'] if dest == roots['getInstance']], 'client state receiver')
    _require((site+7, client) in receive['calls'] and pe.read_range(site+5, 2) == b'\x8b\xc8',
             'unexpected client state receiver')
    bodies = dict(castVote=trace(pe, cast), updateClientState=trace(pe, client))
    _require(bodies['castVote']['stack_bytes'] == 24 and bodies['updateClientState']['stack_bytes'] == 4,
             'unexpected manager parameter widths')

    symbols, linux = {}, {}

    def calls(role):
        if role not in linux:
            fn = symbols[role] = _manager(elf, role)
            linux[role] = linux_calls(elf, db, fn)
        return [address for _, address in linux[role]]

    received = calls('receiveVote')
    instance = _manager(elf, 'getInstance').value
    _require(_after(received, instance) == _manager(elf, 'updateClientState').value,
             'Linux client state call differs')
    handlers = ('receiveMapVote', 'receiveKickVote', 'receiveMutinyVote')
    for role in handlers:
        targets = calls(role)
        _require(received.count(symbols[role].value) == 1 and
                 _after(targets, instance) == _manager(elf, 'castVote').value,
                 'Linux vote handlers do not converge')

    # These additional callers have independent requirements. Missing one
    # must not destroy the observations obtained from the event dispatch.
    gaps = {}
    try:
        tick = _tick(pe, roots['manager_ctor'], event['manager'])
        _require(calls('update').count(_manager(elf, 'updateVote').value) == 5,
                 'unexpected Linux tick')
        update = trace(pe, _targets(tick)[0])
        _require(update['stack_bytes'] == 8, 'unexpected vote update parameters')
        bodies.update(updateVote=update)
    except ValueError as error:
        gaps['updateVote'] = str(error)
        tick = None

    # A manager calculation calls the shared voter-count routine, then
    # the majority getter. Constrain both edges on Linux and on Windows.
    try:
        count = _manager(elf, 'getNumberOfPotentialVoters').value
        _require(count in received and count in calls('castVote') and
                 calls('calcVotesNeeded')[0:1] == [count] and
                 symbols['calcVotesNeeded'].value in calls('castVote'), 'Linux voter count calls differ')
        common = unique([a for a in set(_targets(receive)) & set(_targets(bodies['castVote']))
                         if abs(a-roots['manager_ctor']) <= 4096], 'shared manager call')
        choices = []
        for target in set(_targets(bodies['castVote'])):
            if abs(target-roots['manager_ctor']) > 4096:
                continue
            body = trace(pe, target)
            if body['stack_bytes'] == 16 and len(body['calls']) == 2 and _targets(body)[0] == common:
                choices.append(body)
        bodies['calcVotesNeeded'] = unique(choices, 'voter count and majority calculation')
    except ValueError as error:
        gaps['calcVotesNeeded'] = str(error)

    pairs = {}
    for role, body in bodies.items():
        calls(role)
        pairs[role] = dict(linux_symbol=key(symbols[role]), linux_calls=linux[role], windows=body)
    _require(len({b['rva'] for b in bodies.values()}) == len(bodies), 'aliased manager roles')
    return dict(receive=receive, handlers=receivers, tick=tick, callers=pairs, gaps=gaps)


def _signature(callers, address, side):
    return tuple(sum(target == address for _, target in row[side]) for row in callers)


def associate(callers, methods, bodies):
    """Match multiplicities by caller. A return width only filters existing possibilities."""
    choices, claims = {}, defaultdict(list)
    for name, method in methods.items():
        if method['state'] != 'unique':
            continue
        symbol = method['candidates'][0]
        signature = _signature(callers, symbol['address'], 'linux')
        if not any(signature):
            continue
        matches = []
        for rva, body in bodies.items():
            if signature != _signature(callers, rva, 'windows'):
                continue
            if method['stack_bytes'] is not None and method['stack_bytes'] != body['stack_bytes']:
                continue
            matches.append(rva)
            claims[rva].append(name)
        choices[name] = dict(counts=signature, candidates=sorted(matches), linux_symbol=symbol['symbol'])
    for name, choice in choices.items():
        options = choice['candidates']
        if len(options) == 1 and len(claims[options[0]]) == 1:
            choice.update(state='corroborated', body=bodies[options[0]])
        else:
            choice.update(state='ambiguous' if options else 'unresolved')
    return choices


def _destruction(pe, roots, layout, fixups):
    """Cross-check the singleton reset, two reverse arrays, and first member destruction."""
    instance = pe.read_range(roots['getInstance']+1, 4, executable=True)
    start = b'\x8b\x0d'+instance+b'\x85\xc9\x74\x1c\x56\x8b\xf1\xe8'
    found = []
    for field in fixups:
        if abs(field-roots['manager_ctor']) > 4096 or field+27 not in fixups:
            continue
        try:
            code = pe.read_range(field-2, 39, executable=True)
        except ValueError:
            continue
        if code.startswith(start) and code[27:] == b'\xc7\x05'+instance+bytes(4)+b'\x5e\xc3':
            found.append(field-2)
    release = trace(pe, unique(found, 'manager release'))
    cleanup, free = _targets(release)
    body = trace(pe, cleanup)
    code = pe.read_range(cleanup, body['size'], executable=True)
    stride = layout['stride']
    # The loop register points into the member, at its vector. Both loops
    # must be based at the same displacement within their respective array.
    starts = [i for i in range(len(code)-10) if code[i:i+2] == b'\x81\xc6'
              and code[i+6:i+11] == b'\xbb\x03\x00\x00\x00']
    values = [int.from_bytes(code[i+2:i+6], 'little') for i in starts]
    offsets = layout['array_offsets']
    _require(len(values) == 2 and values[0]-values[1] == offsets[1]-offsets[0] and
             0 <= values[1]-offsets[0]-3*stride < stride and
             code.count(bytes([0x83, 0xee, stride])) == 2, 'different cleanup arrays')
    targets = _targets(body)
    _require(len(targets) == 8 and targets[1] == free and targets[2:4] == targets[5:7]
             and targets[3] == targets[4] == free and
             pe.read_range(body['calls'][-1][0]-3, 3, executable=True) == b'\x8b\x4d\xfc',
             'unexpected member cleanup order')
    dtor = trace(pe, targets[-1])
    _require(_targets(dtor) == [free, *targets[2:4]] and not dtor['stack_bytes'],
             'destructor does not share cleanup callees')
    return dtor, dict(release=release, cleanup=body, array_ends=values)


def _setter(pe, layout, getter):
    load = pe.read_range(getter['rva'], getter['size'], executable=True)
    _require(len(load) == 4 and load[:2] == b'\xd9\x41' and load[-1] == 0xc3,
             'expected float getter')
    # The manager computes the same indexed receiver before calling both
    # accessors. Check the scaling against the independently measured stride.
    stride, base = layout['stride'], layout['array_offsets'][0]
    _require(stride == 100 and base < 128, 'unsupported array addressing')
    sequence = b'\x8d\x14\x40\x8d\x04\xd0\x8d\x4c\x81'+bytes([base])+b'\xe8'
    accessors = {}
    sites = [base+m.start()+10 for base, code in pe.code for m in re.finditer(re.escape(sequence), code)]
    _require(len(sites) == 2, 'ambiguous indexed accessors')
    for site in sites:
        wrappers = []
        for rva in range((site-64+15) & ~15, site, 16):
            try:
                if pe.read_range(rva, 3, executable=True) != b'\x55\x8b\xec':
                    continue
                body = trace(pe, rva)
            except ValueError:
                continue
            if len(body['calls']) == 1 and body['calls'][0][0] == site:
                wrappers.append(body)
        wrapper = unique(wrappers, 'indexed accessor')
        _require(wrapper['stack_bytes'] not in accessors, 'ambiguous indexed accessors')
        accessors[wrapper['stack_bytes']] = wrapper
    _require(accessors.keys() == {4, 8} and _targets(accessors[4]) == [getter['rva']],
             'unpaired majority getter')
    setter = trace(pe, _targets(accessors[8])[0])
    store = pe.read_range(setter['rva'], setter['size'], executable=True)
    _require(store == b'\x55\x8b\xec\x8b\x45\x08\x89\x41'+load[2:3]+b'\x5d\xc2\x04\x00',
             'different majority field')
    return setter, dict(getter=accessors[4], setter=accessors[8], field=load[2])


def _refine(elf, pe, choices, methods, bodies, update, clock):
    """Resolve specific collisions only with separate body or data-flow observations."""
    calls = {methods[name]['method']: choice for name, choice in choices.items()}
    for role in ('update', 'voteComplete', 'issueVote'):
        choice = calls.get(role)
        if not choice or not choice['candidates']:
            continue
        # A lone remaining candidate must meet the same conditions as a
        # disambiguated candidate. Keep the original population for review.
        choice.pop('body', None)
        choice['state'] = 'ambiguous' if len(choice['candidates']) > 1 else 'unresolved'
        fits = []
        if role == 'update' and update and update['calls']:
            fn = elf.function('_ZN4dice3hfe4Vote6updateEf')
            raw = elf.bytes(fn.section, fn.value-elf.section(fn.section).address, fn.size)
            site, target = update['calls'][0]
            # Argument 2 goes on the stack and argument 1 becomes this.
            forward = bytes.fromhex('8b4d0c 57 8b7d08 8945fc 8b4758 51 8bcf 8975dc 8945d8')
            if (raw == b'\x55\x89\xe5\x5d\xc3' and target in choice['candidates']
                    and site-len(forward) >= update['rva']
                    and pe.read_range(site-len(forward), len(forward), executable=True) == forward
                    and bodies[target]['size'] == 3 and pe.read_range(target, 3) == b'\xc2\x04\x00'):
                fits.append(target)
            via = 'forwarded vote receiver, time argument and empty callee'
        elif role == 'voteComplete' and 'body' in calls.get('getVoteCount', {}):
            getter = _targets(calls['getVoteCount']['body'])
            if len(getter) == 1:
                fits = [a for a in choice['candidates'] if _targets(bodies[a]) == getter]
            via = 'common tally callee with vote count getter'
        elif role == 'issueVote' and clock.get('state') == 'corroborated':
            site = clock['windows']['sites']['issueVote']
            fits = [a for a in choice['candidates'] if a <= site['site_rva'] and
                    site['site_rva']+site['site_size'] <= a+bodies[a]['size']]
            via = 'clock write inside a direct castVote callee'
        if len(fits) == 1:
            choice.update(body=bodies[fits[0]], state='corroborated', via=via)


def discover(elf, db, pe, event, methods, clock):
    """Discover vote method candidates from the event and Linux names, without retail hints."""
    _require(event['state'] == 'corroborated', 'event root unavailable')
    evidence = _manager_calls(elf, db, pe, event)
    roots = {row['role']: row for row in event['roots']}
    ctor = roots['vote_ctor']['windows_rva']
    vote = {name: m for name, m in methods.items() if m['owner'] == 'dice::hfe::Vote'}
    callers = [dict(linux=row['linux_calls'], windows=row['windows']['calls'])
               for row in evidence['callers'].values()]
    # Compare against the entire population of direct targets, including
    # library and manager code. Eliminate only incompatible multiplicities
    # before decoding, so an unsupported competing entry cannot break a tie.
    observed = {rva for row in callers for _, rva in row['windows']}
    profiles = {_signature(callers, m['candidates'][0]['address'], 'linux')
                for m in vote.values() if m['state'] == 'unique'}
    bodies = {}
    for entry in sorted(observed):
        if _signature(callers, entry, 'windows') not in profiles:
            continue
        try:
            bodies[entry] = trace(pe, entry)
        except ValueError as error:
            # Dropping an undecodable competing entry could leave a false
            # singleton. Refuse this inference instead.
            raise ValueError('unresolved candidate in vote call population') from error
    choices = associate(callers, vote, bodies)
    update = evidence['callers'].get('updateVote', {}).get('windows')
    _refine(elf, pe, choices, vote, bodies, update, clock)
    for name, entry in vote.items():
        if (entry['kind'] == 'constructor' and entry['state'] == 'variants' and
                roots['vote_ctor']['linux_symbol'] in {c['symbol'] for c in entry['candidates']}):
            body = trace(pe, ctor)
            if body['stack_bytes'] == entry['stack_bytes']:
                choices[name] = dict(state='corroborated', body=body, candidates=[ctor],
                                     linux_symbol=roots['vote_ctor']['linux_symbol'], via='manager construction')

    # Follow a single further edge shared by the tally getter and the
    # completion test. On Linux the latter goes through the getter.
    by_role = {vote[name]['method']: row for name, row in choices.items() if row['state'] == 'corroborated'}
    if {'getVoteCount', 'voteComplete'} <= by_role.keys():
        try:
            getter, complete = (by_role[k]['body'] for k in ('getVoteCount', 'voteComplete'))
            summed = unique(_targets(getter), 'tally calculation')
            _require(_targets(complete) == [summed] and abs(summed-ctor) <= 4096 and
                     summed not in observed | {ctor}, 'inconsistent or aliased tally calculation')
            name, method = unique([(n, m) for n, m in vote.items()
                                   if m['method'] == 'sumVotes' and m['state'] == 'unique'], 'tally declaration')
            symbol = method['candidates'][0]
            linux_get = elf.function('_ZN4dice3hfe4Vote12getVoteCountEv')
            linux_done = elf.function('_ZN4dice3hfe4Vote12voteCompleteEv')
            _require([r for _, r in linux_calls(elf, db, linux_get)] == [symbol['address']] and
                     linux_get.value in [r for _, r in linux_calls(elf, db, linux_done)],
                     'inconsistent Linux tally calls')
            body = trace(pe, summed)
            _require(body['stack_bytes'] == method['stack_bytes'], 'tally parameters differ')
            choices[name] = dict(state='corroborated', body=body, candidates=[summed],
                                 linux_symbol=symbol['symbol'], via='shared tally calculation')
        except ValueError as error:
            evidence['gaps']['sumVotes'] = str(error)
            by_role['voteComplete'].pop('body')
            by_role['voteComplete']['state'] = 'unresolved'

    addresses = {k: r['windows_rva'] for k, r in roots.items()}
    for method, role in [('~Vote', 'release'), ('setMajority', 'setVoteKickPlayerMajority')]:
        try:
            name, entry = unique([(n, m) for n, m in vote.items() if m['method'] == method and
                                  m['state'] in ('unique', 'variants')], method+' declaration')
            caller = _manager(elf, role)
            targets = [target for _, target in linux_calls(elf, db, caller)]
            link = unique([c for c in entry['candidates'] if targets.count(c['address']) == 1],
                          method+' call in '+role)
            if method == '~Vote':
                body, detail = _destruction(pe, addresses, event['manager'], highlow(pe))
                via = 'singleton release and reverse member cleanup'
            else:
                _require('getMajority' in by_role, 'missing majority getter')
                getter = by_role['getMajority']
                fn = _manager(elf, 'getVoteKickPlayerMajority')
                _require([a for _, a in linux_calls(elf, db, fn)] ==
                         [elf.function('_ZNK4dice3hfe4Vote11getMajorityEv').value],
                         'different indexed getter')
                body, detail = _setter(pe, event['manager'], getter['body'])
                via = 'paired array accessors and shared float field'
            evidence[role] = dict(detail, linux_caller=key(caller))
            choices[name] = dict(state='corroborated', body=body, candidates=[body['rva']],
                                 linux_symbol=link['symbol'], via=via)
        except ValueError as error:
            evidence['gaps'][role] = str(error)

    spans = sorted((r['body']['rva'], r['body']['size']) for r in choices.values() if 'body' in r)
    _require(all(start+size <= nxt for (start, size), (nxt, _) in zip(spans, spans[1:])),
             'overlapping proposed method ranges')
    return dict(evidence, state='corroborated', associations=choices, population=sorted(observed))
