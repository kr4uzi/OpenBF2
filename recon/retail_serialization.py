"""Post-prediction checks of direct bit-stream calls. No lookup or reranking.

The two PE helper identities are inferred on VoteEvent alone. Agreement of
call counts tests a particular prediction, but cannot identify two classes
with identical counts, prove an entry boundary or establish a byte match.
"""
from hashlib import sha256
import re
import sqlite3

from .config import ReconError
from .retail_calls import linux_calls, trace
from .type_evidence import key, unique


HELPERS = dict(readBits='_ZN4dice3hfe2io9BitStream8readBitsEPvj',
               writeBits='_ZN4dice3hfe2io9BitStream9writeBitsEPKvj')
ROLE = dict(deSerialize='readBits', serialize='writeBits')
METHOD = re.compile(r'_ZN4dice3hfe([1-9][0-9]{0,2})([A-Za-z_]\w*?)'
                    r'(11deSerialize|9serialize)EPNS0_2io9BitStreamE')


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def _methods(methods):
    for m in methods:
        match = METHOD.fullmatch(m['name'])
        if match and len(match[2]) == int(match[1]):
            yield match[2], match[3].lstrip('0123456789'), m


def _helpers(elf):
    symbols = {role: elf.function(name) for role, name in HELPERS.items()}
    for symbol in symbols.values():
        _require(sum(s.kind == 2 and s.value == symbol.value for s in elf.symtab) == 1,
                 'aliased Linux bit-stream helper')
    return {role: s.value for role, s in symbols.items()}


def _counts(targets, helpers):
    return {role: targets.count(address) for role, address in helpers.items()}


def _observe(elf, db, pe, fixups, method, helpers):
    symbol = elf.function(method['name'])
    start = elf.section(symbol.section).address
    calls = linux_calls(elf, db, symbol)
    direct = [addr for site, addr in calls if elf.bytes(symbol.section, site-start, 1) == b'\xe8']
    body = trace(pe, method['windows_rva'], fixups)
    _require(body['stack_bytes'] == 4, 'unsupported serializer return cleanup')
    _require(not any(field in fixups for site, _ in body['calls'] for field in range(site-3, site+5)),
             'relocated direct call')
    targets = [addr for _, addr in body['calls']]
    return dict(linux_symbol=key(symbol), linux_counts=_counts(direct, helpers),
                windows_size=body['size'], windows_direct_calls=len(targets)), targets


def _digests(elf, pe):
    return dict(linux=sha256(elf.data).hexdigest(), windows=sha256(pe.data).hexdigest())


def train(elf, db, pe, fixups, methods):
    """Pin two distinct direct callees to the distinct, nonzero VoteEvent counts."""
    helpers = _helpers(elf)
    observed = list(_methods(methods))
    targets, sample = {}, []
    for role, expected in ROLE.items():
        method = unique([m for owner, r, m in observed if owner == 'VoteEvent' and r == role],
                        'VoteEvent '+role)
        try:
            data, calls = _observe(elf, db, pe, fixups, method, helpers)
        except (ReconError, sqlite3.Error) as error:
            raise ValueError('unsupported VoteEvent disassembly') from error
        n = data['linux_counts'][expected]
        _require(n > 0 and n == sum(data['linux_counts'].values()) == len(calls),
                 'VoteEvent helper counts disagree')
        targets[expected] = unique(sorted(set(calls)), 'VoteEvent direct helper')
        sample.append(dict(name=method['name'], windows_rva=method['windows_rva'],
                           windows_slot=method['windows_slot'], helper=expected, **data))
    _require(len(set(targets.values())) == 2 and
             sample[0]['windows_direct_calls'] != sample[1]['windows_direct_calls'],
             'indistinguishable VoteEvent helpers')
    first, last = sorted(sample, key=lambda row: row['windows_rva'])
    _require(first['windows_slot'] != last['windows_slot'] and
             first['windows_rva']+first['windows_size'] <= last['windows_rva'],
             'overlapping VoteEvent predictions')
    return dict(images=_digests(elf, pe), linux_helpers=helpers, windows_helpers=targets, sample=sample)


def check(elf, db, pe, fixups, methods, calibration):
    """Test each predicted role in place, recording both expected and opposing direct calls."""
    _require(calibration['images'] == _digests(elf, pe), 'bit-stream calibration image changed')
    results = []
    for _, role, method in _methods(methods):
        expected = ROLE[role]
        row = dict(name=method['name'], helper=expected, windows_rva=method['windows_rva'],
                   windows_slot=method['windows_slot'], state='unresolved')
        results.append(row)
        try:
            data, calls = _observe(elf, db, pe, fixups, method, calibration['linux_helpers'])
            linux = data['linux_counts']
            windows = _counts(calls, calibration['windows_helpers'])
            row.update(data, windows_counts=windows)
            if any(linux[r] or windows[r] for r in HELPERS if r != expected):
                row.update(state='different', reason='opposing bit-stream helper called')
            elif not linux[expected]:
                row.update(reason='no positive Linux direct call count')
            elif windows[expected] != linux[expected]:
                row.update(state='different', reason='direct call counts differ')
            else:
                row.update(state='agree', reason='positive direct call counts agree')
        except (ValueError, ReconError, sqlite3.Error) as error:
            row.update(reason=str(error))
    return results
