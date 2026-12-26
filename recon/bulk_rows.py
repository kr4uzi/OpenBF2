"""The rows of one corpus object: [name, address, size, state, percentage] for each function it scores.

Standard library and match only. A judge process here and a worker on a judge host run this file unchanged;
the stamp of a saved score holds its hash.
"""
from collections import defaultdict

from match import ELF, Unusable

_original = _names = _measurement = None


def functions(image):
    """The sized functions which the program defines. An imported function has no code in it."""
    return [s for s in image.symtab if s.kind == 2 and s.section and s.size]


def load(path):
    """Read the original once per process."""
    global _original, _names, _measurement
    from match.measurement import Measurement
    _original = ELF.read(path)
    _measurement = Measurement(_original)
    _names = defaultdict(list)
    for s in functions(_original):
        _names[s.name].append(s)


def proved(candidate, record):
    """{(name, original address)} of the functions which the unit judge finds exact in one object.

    The function judge compares one function. It leaves a function unverified when every byte agrees and a
    reference leads to something whose identity it cannot establish alone: an uninitialised object which its
    name does not establish, writable data without a name, a symbol which its name does not tell apart. The
    unit judge first pairs the functions and the data of the whole object with the original and then compares
    each function by the same rules.
    Its function rows are the ones which the measurement of installed source counts.
    """
    from match.unit import run_unit
    try:
        _, report, _ = run_unit(_original, candidate, record, _measurement=_measurement)
    except Unusable:
        return set()
    rows = [r.get('function') or {} for r in report['checks']+report['header_copies']]
    return {(r['name'], r['original']['address']) for r in rows if r.get('state') == 'exact' and 'original' in r}


def rows(path, record):
    """The rows of the object at path, compiled from the source of the original file record."""
    from match.function import Judge
    try:
        candidate = ELF.read(path)
        judge = Judge(_original, candidate, record)
    except (Unusable, ValueError) as error:
        return [['', 0, 0, 'unusable: '+str(error)[:120], 0]]
    result = []
    for name in sorted({s.name for s in candidate.symtab if s.kind == 2 and s.section and s.name}):
        if name not in _names:
            continue
        row = judge.compare(name)
        original = row.get('original')
        if original:
            result.append([name, original['address'], row['original_size'], row['state'], row.get('percentage') or 0])
        elif len(_names[name]) == 1:
            result.append([name, _names[name][0].value, _names[name][0].size, row['state'], 0])
    # A function in which the function judge found no difference is exact if the unit judge proves it
    # against the same original function.
    waiting = [r for r in result if r[3] == 'unverified']
    found = proved(candidate, record) if waiting else ()
    for row in waiting:
        if (row[0], row[1]) in found:
            row[3:] = 'exact', 100.0
    return result
