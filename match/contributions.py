"""Joint coverage of located allocated input sections, in program address order."""
from collections import defaultdict

from .elf import Unusable
from .padding import padding_instruction


def gap_symbol(program, section, start, end):
    """Definitions occupy section addresses, including segment-relative TLS."""
    found = []
    # The minimum below does not depend on the order of the symbols, and equal keys keep table order.
    for s in program.section_range(section, start, end):
        value = s.value
        if s.kind == 6:
            if not program.section(section).flags & 0x400 or program.tls_address is None:
                continue
            value += program.tls_address
        if start <= value < end or s.size and value < end and value+s.size > start:
            found.append((value, s.table, s.index, s))
    return min(found, key=lambda v: v[:3])[-1] if found else None


def linker_padding(program, section, start, end, alignment):
    """Only the later input's alignment can explain an interior linker gap."""
    if not 0 < end-start < alignment or end % alignment or gap_symbol(program, section, start, end):
        return False
    sec = program.section(section)
    if sec.kind == 8:
        return True
    data = program.bytes(section, start-sec.address, end-start)
    if not sec.flags & 4:
        return not any(data)
    pos = 0
    while pos < len(data):
        size = padding_instruction(data, pos)
        if not size:
            return False
        pos += size
    return True


def bss_end_padding(program, section, start):
    """GNU i386's default .bss script rounds its end to a four-byte word.

    Require the script's boundary symbols, the precise short final rounding,
    and no object in that rounding. This is not an output-alignment allowance.
    """
    sec = program.section(section)
    end = sec.address+sec.size
    if sec.name != '.bss' or sec.kind != 8 or not 0 < end-start < 4 or end % 4:
        return False
    markers = {(s.name, s.value) for s in program.symtab if s.section in (section, 0xfff1)
               and s.binding == 1 and s.kind == 0}
    if ('_end', end) not in markers or not any(name == '__bss_start' and value <= sec.address
                                             for name, value in markers):
        return False
    return gap_symbol(program, section, start, end) is None


def check_contributions(program, reports, *, all_units, linker_made=()):
    from .ownership import public
    sections = defaultdict(list)
    rows = []
    weak = {(s.table, s.index): s for s in program.symtab if s.binding == 2}
    for owner, report in reports:
        contributions = report.get('contributions')
        if not isinstance(contributions, list):
            raise Unusable('boundary report requires allocated contributions')
        seen = set()
        for c in contributions:
            if not isinstance(c, dict):
                raise Unusable('invalid allocated contribution')
            fields = ('input_section', 'offset', 'size', 'alignment')
            if any(type(c.get(k)) is not int for k in fields):
                raise Unusable('contribution ranges require integers')
            i, offset, size, align = (c[k] for k in fields)
            key = (i, offset, c.get('start'))
            if (i <= 0 or offset < 0 or size <= 0 or align <= 0 or align & (align-1)
                    or not isinstance(c.get('input_name'), str)):
                raise Unusable('invalid contribution range')
            if c.get('section') is None and c.get('start') is None and c.get('state') == 'unverified':
                if c.get('output_section') is not None or c.get('basis') is not None:
                    raise Unusable('unlocated contribution must have no output or basis')
                if key in seen:
                    raise Unusable('repeated contribution range')
                seen.add(key)
                rows.append(dict(state='open', reason='unlocated allocated contribution',
                                 unit=list(owner), input_name=c['input_name'], input_section=i,
                                 offset=offset, size=size))
                continue
            if any(type(c.get(k)) is not int for k in ('section', 'start')):
                raise Unusable('contribution ranges require integers')
            pi, start = c['section'], c['start']
            if not 0 < pi < len(program.sections) or key in seen:
                raise Unusable('invalid or repeated contribution range')
            seen.add(key)
            ps = program.section(pi)
            if (not ps.flags & 2 or c.get('output_section') != ps.name
                    or start < ps.address or start+size > ps.address+ps.size
                    or c.get('basis') not in ('named object', 'reference', 'array entry')
                    or c.get('state') not in ('exact', 'different', 'unverified')
                    or c.get('sharing') not in ('', 'weak', 'mergeable')):
                raise Unusable('contribution does not describe an allocated program span')
            shared = c.get('shared_symbols')
            if not isinstance(shared, list):
                raise Unusable('contribution requires shared symbol identities')
            if c['sharing'] == 'weak':
                if not shared:
                    raise Unusable('shared weak contribution requires kept symbols')
                for sid in shared:
                    if (not isinstance(sid, list) or len(sid) != 2
                            or any(type(v) is not int for v in sid) or tuple(sid) not in weak):
                        raise Unusable('invalid shared weak contribution identity')
                    s = weak[tuple(sid)]
                    if c['state'] == 'exact' and (s.section != pi or not start <= s.value or s.value+s.size > start+size):
                        raise Unusable('shared weak symbol lies outside contribution')
            tentative = c.get('confirmation') == 'neighbours required' and c['state'] == 'unverified'
            if (c['state'] != 'exact' and not tentative) or start % align and c['sharing'] != 'mergeable':
                # An unsuccessful discarded header comparison does not claim bytes.
                if c['sharing'] != 'weak':
                    rows.append(dict(section=pi, name=ps.name, start=start, end=start+size,
                                     state='open', reason='contribution comparison is not exact'))
                else:
                    continue
            sections[pi].append(dict(c, owner=owner))
    for pi, ps in enumerate(program.sections):
        if not ps.flags & 2 or not ps.size or pi in linker_made:
            continue
        spans = sorted(sections[pi], key=lambda c: (c['start'], c['start']+c['size']))
        for n, c in enumerate(spans):
            if c.get('confirmation') != 'neighbours required':
                continue
            start, stop = c['start'], c['start']+c['size']
            left, right = spans[n-1] if n else None, spans[n+1] if n+1 < len(spans) else None
            confirmed = (left is not None and right is not None and
                         left['state'] == right['state'] == 'exact' and
                         left['owner'] != c['owner'] != right['owner'] and
                         left['start']+left['size'] == start and stop == right['start'] and
                         not start % c['alignment'] and
                         all(a is c or a['start'] >= stop or a['start']+a['size'] <= start for a in spans))
            rows.append(dict(section=pi, name=ps.name, start=start, end=stop,
                             unit=list(c['owner']), input_section=c['input_section'],
                             state='confirmed by neighbours' if confirmed else 'open',
                             reason='zero-initialized contribution requires two neighbours'))
        if not spans:
            rows.append(dict(section=pi, name=ps.name, start=ps.address, end=ps.address+ps.size,
                             state='open' if all_units else 'open end'))
            continue
        first = spans[0]
        if first['start'] > ps.address:
            rows.append(dict(section=pi, name=ps.name, start=ps.address, end=first['start'],
                             state='open' if all_units else 'open end'))
        active = []
        end = first['start']
        for c in spans:
            start, stop = c['start'], c['start']+c['size']
            active = [a for a in active if a['start']+a['size'] > start]
            for a in active:
                shared = (a['sharing'] == c['sharing'] == 'mergeable' or
                           a['owner'] != c['owner'] and a['sharing'] == c['sharing'] == 'weak' and
                           a['start'] == start and a['size'] == c['size'] and
                           a['shared_symbols'] == c['shared_symbols'])
                if not shared:
                    rows.append(dict(section=pi, name=ps.name, start=start,
                                     end=min(stop, a['start']+a['size']), state='overlapping'))
            if start > end:
                padding = linker_padding(program, pi, end, start, c['alignment'])
                row = dict(section=pi, name=ps.name, start=end, end=start,
                                 state='closed' if padding else 'open',
                                 reason='linker alignment padding' if padding else 'uncovered program bytes')
                symbol = gap_symbol(program, pi, end, start)
                if symbol is not None:
                    row.update(reason='program symbol occupies uncovered range', symbol=public(symbol.name))
                rows.append(row)
            active.append(c)
            end = max(end, stop)
        if end < ps.address+ps.size:
            padding = bss_end_padding(program, pi, end)
            row = dict(section=pi, name=ps.name, start=end, end=ps.address+ps.size,
                       state='closed' if padding else 'open' if all_units else 'open end')
            if padding:
                row['reason'] = 'GNU i386 .bss end rounded to four bytes (_end, __bss_start)'
            symbol = gap_symbol(program, pi, end, ps.address+ps.size)
            if symbol is not None and ps.name == '.bss' and ps.kind == 8:
                row.update(state='open', reason='program symbol occupies uncovered range', symbol=public(symbol.name))
            rows.append(row)
    return public(rows)
