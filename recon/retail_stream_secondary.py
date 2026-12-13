"""Check secondary stream prefixes against an already fixed primary prediction.

Only a complete, unique correspondence is reported. These observations never
select primary tables or establish a function or table extent.
"""
from .retail_dispatch import _storage
from .retail_event import require
from .retail_stream_interface import interface
from .type_evidence import unique


def _adjustments(primary, group, owner):
    offset = group['subobject_offset']
    require(0 < offset <= 128 and offset % 4 == 0, 'unsupported stream subobject offset')
    require(len(group['slots']) >= 12, 'short secondary stream prefix')
    adjusted, direct = [], []
    for i, slot in enumerate(group['slots'][:12]):
        target = unique(slot['targets'], 'secondary stream slot')
        original = unique(primary['slots'][i]['targets'], 'primary stream slot')
        require(slot['index'] == i, 'inconsistent secondary index')
        if 'target_name' in target:
            require(target['target_name'] == original['name'] and target['this_adjustment'] == -offset,
                    'inconsistent Linux thunk target or adjustment')
            adjusted.append(i)
        else:
            # A shared inherited implementation can be installed directly.
            require(target == original and not target['name'].startswith(('_ZN'+owner, '_ZNK'+owner)),
                    'unsupported direct secondary target')
            direct.append(i)
    require(adjusted, 'no secondary this adjustments')
    return adjusted, direct


def _thunk(pe, fixups, rva, offset, expected):
    # sub ecx,+n / add ecx,-n / lea ecx,[ecx-n], then a direct near jump.
    raw = pe.read_range(rva, 8, executable=True)
    if raw[3] != 0xe9 or any(p in fixups for p in range(rva-3, rva+8)):
        return False
    delta = int.from_bytes(raw[2:3], 'little', signed=True)
    if raw[:2] == b'\x83\xe9':
        delta = -delta
    elif raw[:2] not in (b'\x83\xc1', b'\x8d\x49'):
        return False
    return delta == -offset and rva+8+int.from_bytes(raw[4:], 'little', signed=True) == expected


def _matches(pe, fixups, table, targets, projected, offset, adjusted):
    if table % 4 or len(targets) != 12:
        return False
    try:
        for i, (rva, expected) in enumerate(zip(targets, projected)):
            if i in adjusted:
                if not _thunk(pe, fixups, rva, offset, expected):
                    return False
                if any(rva <= p < rva+8 for p in projected) or any(rva < p < rva+8 for p in targets):
                    return False
            elif rva != expected:
                return False
        _storage(pe, table, 48, writable=False)
        return all(table+4*i in fixups and
                   int.from_bytes(pe.read_range(table+4*i, 4), 'little') == pe.base+rva
                   for i, rva in enumerate(targets))
    except ValueError:
        return False


def check(evidence, class_name, pe, fixups, methods, tables):
    """Report one observation per Linux secondary group. Ignore incomplete PE prefixes."""
    owner = '4dice3hfe2io'+str(len(class_name))+class_name
    table = evidence.describe('_ZTVN'+owner+'E')
    primary, *secondary = table['groups']
    rows = []
    for index, group in enumerate(secondary, 1):
        offset = group['subobject_offset']
        row = dict(linux_table=table['table'], group=index, subobject_offset=offset,
                   this_adjustment=-offset, state='unresolved')
        rows.append(row)
        try:
            slots = interface(evidence, class_name)['slots']
            projected = []
            require(len(methods) == 12, 'missing primary prediction')
            for slot in slots:
                proposal = unique([m for m in methods if all(m.get(k) == v for k, v in slot.items())],
                                  'projected primary slot')
                rva = proposal.get('windows_rva')
                pe.read_range(rva, 1, executable=True)
                projected.append(rva)
            adjusted, direct = _adjustments(primary, group, owner)
            matches = {rva for rva, targets in tables
                       if _matches(pe, fixups, rva, targets, projected, offset, adjusted)}
            row.update(adjusted_slots=adjusted, direct_slots=direct, matches=len(matches))
            if len(matches) == 1:
                row.update(state='agree', windows_table_rva=matches.pop(),
                           reason='unique secondary prefix with consistent this adjustments')
            else:
                row['reason'] = 'competing secondary prefixes' if matches else 'no supported secondary prefix'
        except ValueError as error:
            row['reason'] = str(error)
    return rows
