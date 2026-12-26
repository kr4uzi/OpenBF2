"""Unit results as plain data, for a measurement which judges its units in other processes.

source() and other() judge one unit as Measurement.source() and Measurement.other() do when their table
has no entry, and return the result as JSON-compatible data: the report as it is, the witness with the
identities of the program symbols in place of the symbols. bind_source() and bind_other() give such data
back to the measurement which needs it: the witness is bound to the measurement's own object and program
symbols, and both enter its tables, where measure() finds them. A result which plain data cannot carry
exactly raises NotPlain; the measurement then judges that unit itself.
"""
import math

from . import discard, unit


class NotPlain(ValueError):
    """A result which JSON data cannot carry without change."""


_symbols = (None, {})


def symbols(program):
    """{(table, index): symbol} of the static symbol table, built once for the last program."""
    global _symbols
    if _symbols[0] is not program:
        _symbols = program, {(s.table, s.index): s for s in program.symtab}
    return _symbols[1]


def _plain(value, seen):
    """JSON types only: string keys, finite numbers, no container twice."""
    kind = type(value)
    if value is None or kind in (str, int, bool):
        return
    if kind is float:
        if not math.isfinite(value):
            raise NotPlain('number which JSON cannot carry')
        return
    if kind not in (dict, list):
        raise NotPlain('value of type '+kind.__name__)
    if id(value) in seen:
        raise NotPlain('container which occurs twice')
    seen.add(id(value))
    for key, item in value.items() if kind is dict else enumerate(value):
        if kind is dict and type(key) is not str:
            raise NotPlain('key of type '+type(key).__name__)
        _plain(item, seen)


def _identity(value):
    if type(value) is not tuple or len(value) != 2 or any(type(v) not in (int, str) for v in value):
        raise NotPlain('identity which is no pair')
    return list(value)


def _witness(program, witness):
    table = symbols(program)
    pairs = []
    for index, symbol in witness.pairs.items():
        if type(index) is not int or table.get((symbol.table, symbol.index)) is not symbol:
            raise NotPlain('pair outside the static symbol table')
        pairs.append([index, symbol.table, symbol.index])
    states = [[index, state] for index, state in witness.states.items()]
    if any(type(index) is not int or type(state) is not str for index, state in states):
        raise NotPlain('function state')
    if any(type(index) is not int for index in witness.foreign):
        raise NotPlain('foreign index')
    owners = [[*_identity(key), None if owner is None else _identity(owner)] for key, owner in witness.owners.items()]
    return dict(pairs=pairs, states=states, foreign=sorted(witness.foreign), owners=owners)


def source(measurement, obj, index, appended, runtime):
    """{report, witness} of a source unit, judged as Measurement.source() judges it."""
    judge, report, _ = unit.run_unit(measurement.program, obj, index, appended=appended,
                                     runtime=runtime, _measurement=measurement)
    _plain(report, set())
    return dict(report=report, witness=_witness(measurement.program, discard.Witness.capture(judge)))


def other(measurement, obj, index, appended):
    """{report} of another object, judged as Measurement.other() judges it."""
    report, _ = unit.compare_other(measurement.program, obj, file_record=index, appended=appended,
                                   _measurement=measurement)
    _plain(report, set())
    return dict(report=report)


def _require(condition):
    if not condition:
        raise ValueError('invalid plain unit result')


def _integers(value, size):
    return type(value) is list and len(value) == size and all(type(v) is int for v in value)


def check(program, value, digest, *, witness):
    """Refuse data which is no plain result for the object of the SHA-256 digest."""
    _require(type(value) is dict and set(value) == ({'report', 'witness'} if witness else {'report'})
             and type(value['report']) is dict and value['report'].get('object_sha256') == digest)
    _plain(value, set())
    if not witness:
        return
    w, table = value['witness'], symbols(program)
    _require(type(w) is dict and set(w) == {'pairs', 'states', 'foreign', 'owners'})
    _require(type(w['pairs']) is list and all(_integers(p, 3) and tuple(p[1:]) in table for p in w['pairs']))
    _require(type(w['states']) is list and all(type(s) is list and len(s) == 2 and type(s[0]) is int
                                               and type(s[1]) is str for s in w['states']))
    _require(type(w['foreign']) is list and all(type(i) is int for i in w['foreign']))
    _require(type(w['owners']) is list and all(
        type(o) is list and len(o) == 3 and all(type(v) in (int, str) for v in o[:2])
        and (o[2] is None or type(o[2]) is list and len(o[2]) == 2 and all(type(v) in (int, str) for v in o[2]))
        for o in w['owners']))


def bind_source(measurement, obj, index, appended, runtime, value):
    """Enter a plain source result under the measurement's own object, as if source() had judged it."""
    w, table = value['witness'], symbols(measurement.program)
    witness = discard.Witness(obj, {i: table[t, n] for i, t, n in w['pairs']}, {i: s for i, s in w['states']},
                              set(w['foreign']),
                              {(t, n): None if owner is None else tuple(owner) for t, n, owner in w['owners']})
    measurement.supply(obj, index, appended, runtime, value['report'], witness)


def bind_other(measurement, obj, index, appended, value):
    """Enter a plain result of another object, as if other() had judged it."""
    measurement.supply_other(obj, index, appended, value['report'])
