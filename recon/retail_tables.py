"""Propose event table entries without inspecting getters or comparison results."""
from . import retail_calls, retail_event, retail_interface
from .retail_dispatch import _storage
from .retail_event import Cursor, require
from .type_signatures import qualified


def _targets(c, table, count):
    require(0 < count <= 256 and not table % 4, 'invalid table shape')
    _storage(c.pe, table, 4*count, writable=False)
    c.pe.read_range(table, 4*count)
    targets = [c.pointer(table+4*i) for i in range(count)]
    for address in targets:
        c.pe.read_range(address, 1, executable=True)
    return targets


def _stores(c, start, local=None):
    """Walk one straight-line prefix. Only immediate stores can suggest tables.

    At the registration site follow the same stack local up to the next
    call. Inside a constructor allow a base call and a store to [reg].
    The store alone cannot establish the type of the receiver.
    """
    block = next((data[start-rva:start-rva+96] for rva, data in c.pe.code
                  if rva <= start < rva+len(data)), b'')
    offset = 0
    while offset < len(block):
        raw = block[offset:offset+15]
        try:
            size = retail_calls._length(raw)
        except (ValueError, IndexError):
            return
        if size > len(raw):
            return
        op = raw[0]
        if (op in (0xc2, 0xc3, 0xe9, 0xeb, 0xff) or 0x70 <= op <= 0x7f
                or op == 0x0f and 0x80 <= raw[1] <= 0x8f or op == 0xe8 and local is not None):
            return
        offset += size
        field = start+offset-4
        if op != 0xc7 or field not in c.fixups:
            continue
        if local is None:
            if raw[1] not in (0, 1, 2, 3, 6, 7):
                continue
        elif raw[1] not in (0x45, 0x85) or int.from_bytes(raw[2:size-4], 'little', signed=True) != local:
            continue
        yield field, c.pointer(field)


def _anchors(sample, interface, intermediate=None):
    """Intersect inherited slots by symbol and index, never by equal machine bytes."""
    require((intermediate or interface)['base'] and
            (intermediate or interface)['base'] == sample['interface']['base'], 'different immediate base')
    inherited = {(s['name'], s['windows_slot']) for s in sample['interface']['inherited']}
    if intermediate:
        inherited.intersection_update((s['name'], s['windows_slot']) for s in intermediate['inherited'])
    common = {s['windows_slot'] for s in interface['inherited'] if (s['name'], s['windows_slot']) in inherited}
    require(len(common) >= 4, 'insufficient shared inherited slots')
    return {slot: sample['targets'][slot] for slot in sorted(common)}


def _propose(c, name, shape, sample, *, review=False, intermediate=None):
    anchors = _anchors(sample, shape, intermediate)
    push, string = retail_event.registration_start(c, name)
    _, local = retail_event._local(c, '8d', 1)
    if review and local == string:
        reg = retail_event.helper_registration(c, name, shape['windows_slots'])
        require(reg['constructor_rva'] == sample['constructor_rva'], 'unexpected helper constructor')
        targets = _targets(c, reg['table_rva'], shape['windows_slots'])
        require(all(targets[i] == expected for i, expected in anchors.items()), 'different inherited targets')
        candidate = dict(table_rva=reg['table_rva'], helper_rva=reg['helper_rva'])
        return dict(registration=reg, candidates=[candidate], inherited_slots=sorted(anchors))
    require(local != string, 'event and name refer to the same local')
    ctor = c.call()
    candidates, initializers = {}, []
    for via, stores in (('registration', _stores(c, c.pc, local)), ('constructor', _stores(c, ctor))):
        for field, table in stores:
            # The development registration overwrites its constructor's
            # initial vptr. The same store in that same shared constructor
            # cannot identify a different derived class.
            if (via == 'constructor' and ctor == sample['constructor_rva']
                    and table != sample['table_rva']):
                initializers.append(dict(field_rva=field, table_rva=table))
                continue
            try:
                targets = _targets(c, table, shape['windows_slots'])
            except ValueError:
                continue  # Ordinary data stores and other vptrs are possible.
            if all(targets[i] == expected for i, expected in anchors.items()):
                candidates.setdefault(table, []).append(dict(via=via, field_rva=field))
    proposal = dict(push_rva=push, constructor_rva=ctor, inherited_slots=sorted(anchors),
                    shared_initializers=initializers,
                    candidates=[dict(table_rva=k, stores=v) for k, v in sorted(candidates.items())])
    try:
        registration = retail_event.registration_candidate(c, name, shape['windows_slots'])
    except ValueError as error:
        proposal['registration_gap'] = str(error)
    else:
        proposal['registration'] = registration
    return proposal


def predict(evidence, pe, fixups, name, sample=None, *, review_base=None):
    """Use a full registration as the development anchor. Check all competing stores."""
    c = Cursor(pe, fixups)
    shape = retail_interface.interface(evidence, name)
    if sample is None:
        reg = retail_event.registration_candidate(c, name, shape['windows_slots'])
        retail_event.registration_start(c, name)
        retail_event._local(c, '8d', 1)
        proposal = dict(registration=reg, table_rva=reg['table_rva'], constructor_rva=c.call())
    else:
        intermediate = None
        if review_base is not None:
            require(shape['base'] and qualified(shape['base']) == 'dice::hfe::'+review_base,
                    'declared base differs from Linux RTTI')
            if shape['base'] != sample['interface']['base']:
                intermediate = retail_interface.interface(evidence, review_base)
        proposal = _propose(c, name, shape, sample, review=review_base is not None, intermediate=intermediate)
        if intermediate:
            proposal['intermediate'] = intermediate
        candidates = proposal['candidates']
        if len(candidates) != 1:
            reason = 'competing table stores' if candidates else 'no supported shared table store'
            return dict(state='unresolved', reason=reason, interface=shape, **proposal)
        table = candidates[0]['table_rva']
        if 'registration' in proposal and proposal['registration']['table_rva'] != table:
            return dict(state='conflict', reason='registration and inherited slots disagree',
                        interface=shape, **proposal)
        proposal['table_rva'] = table
    targets = _targets(c, proposal['table_rva'], shape['windows_slots'])
    methods = [dict(s, windows_rva=targets[s['windows_slot']]) for s in shape['slots']]
    return dict(state='proposed', interface=shape, targets=targets, methods=methods, **proposal)


def exclude_collisions(sample, rows):
    """Two different event classes cannot claim the same table prefix or getter."""
    proposals = [sample]+[row for row in rows.values() if row['state'] == 'proposed']
    for i, row in enumerate(proposals):
        for other in proposals[i+1:]:
            start, second = row['table_rva'], other['table_rva']
            overlaps = start < second+4*len(other['targets']) and second < start+4*len(row['targets'])
            if (overlaps or row['targets'][row['interface']['getter_slot']] ==
                    other['targets'][other['interface']['getter_slot']]):
                for entry in (row, other):
                    if entry is not sample:
                        entry.update(state='conflict', reason='overlapping tables or shared getter')
