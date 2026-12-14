"""Bounded original-to-original method identification. Never updates production state."""
from collections import Counter
from contextlib import closing
from hashlib import sha256
import json
import sqlite3

from match import ELF
from match.pe import PE
from . import disasm, retail_buffer, retail_dispatch, retail_event, retail_graph, retail_math, retail_symbols
from .config import ReconError
from .util import atomic_json, digest


PROGRAM = 'bf2-w32ded'
LINUX = retail_symbols.PROGRAM


def _original(config, name, reader):
    record = json.loads((config.root/'targets'/name/'identify.json').read_bytes())
    if not isinstance(record, dict) or not isinstance(record.get('sha256'), str):
        raise ValueError('missing original digest for '+name)
    expected = record['sha256']
    image = reader.read(config.original(name))
    if sha256(image.data).hexdigest() != expected:
        raise ValueError('original does not match identification for '+name)
    return image, expected


def _evidence(methods, associations, clock):
    """Join only consistent observations. A site inside a body cannot provide an entry."""
    results = {}
    for name, method in methods.items():
        claim = associations.get(name, {})
        state = claim.get('state', 'unresolved')
        result = results[name] = dict(state=state, sources=[], reason='no supported caller evidence')
        if state == 'ambiguous':
            result['reason'] = 'non-unique caller correspondence'
        elif state == 'corroborated':
            body = claim['body']
            if (method['state'] not in ('unique', 'variants') or
                    claim['linux_symbol'] not in {s['symbol'] for s in method['candidates']} or
                    method['stack_bytes'] is not None and method['stack_bytes'] != body['stack_bytes']):
                result.update(state='conflict', reason='association disagrees with method signature')
                continue
            result.update(rva=body['rva'], size=body['size'], linux_symbol=claim['linux_symbol'],
                          sources=[claim.get('via', 'direct call multiplicities')], reason='')
        elif method['state'] in ('ambiguous', 'missing', 'unresolved'):
            result['reason'] = 'Linux method identity '+method['state']
        elif claim:
            result['reason'] = 'insufficient evidence for a unique location'

        if (clock['state'] != 'corroborated' or method['owner'] != 'dice::hfe::Vote'
                or method['method'] not in clock['windows']['sites'] or method['state'] != 'unique'):
            continue
        role = method['method']
        site = clock['windows']['sites'][role]
        symbol = clock['linux']['sites'][role]['symbol']
        if symbol != method['candidates'][0]['symbol']:
            result.update(state='conflict', reason='Linux clock caller disagrees with declaration')
            continue
        if role == 'issueVote':
            if state != 'corroborated':
                continue
            if not (result['rva'] <= site['site_rva'] and
                    site['site_rva']+site['site_size'] <= result['rva']+result['size']):
                result.update(state='conflict', reason='clock write outside proposed body')
                continue
            result['sources'].append('interior clock write')
        else:
            interval = site['site_rva'], site['site_size']
            if state == 'corroborated' and interval != (result['rva'], result['size']):
                result.update(state='conflict', reason='clock wrapper and caller observations disagree')
                continue
            if claim and state != 'corroborated':
                # A competing graph assignment stays visible even on a
                # pattern hit. Do not use a pattern to break a graph tie.
                continue
            result.update(state='corroborated', rva=interval[0], size=interval[1],
                          linux_symbol=symbol, reason='')
            result['sources'].append('clock receiver, virtual slot and deadline use')

    spans = sorted((r['rva'], r['rva']+r['size'], name) for name, r in results.items()
                   if r['state'] == 'corroborated')
    for i, (start, end, name) in enumerate(spans):
        for other, _, alias in spans[i+1:]:
            if end <= other:
                break
            for key in (name, alias):
                results[key].update(state='conflict', reason='overlapping proposed ranges')
    return results


def discover(config):
    """No object, PDB, proposed address, comparison score or prior report is an input."""
    elf, linux_sha = _original(config, LINUX, ELF)
    pe, windows_sha = _original(config, PROGRAM, PE)
    symbols = retail_symbols.map_methods(config, image=elf)
    event = retail_event.discover(config, elf, pe)
    clock = retail_dispatch.inspect(config, elf, pe, {})
    stages = {}
    try:
        db = disasm.open_index(config, LINUX, expected_sha=linux_sha)
        if db is None:
            raise ValueError('missing Linux disassembly')
    except (ValueError, ReconError, sqlite3.Error) as error:
        raise ValueError('cannot load original Linux index: '+str(error)) from error
    with closing(db):
        for name, analyze, inputs in (
                ('graph', retail_graph.discover, (event, symbols['methods'], clock)),
                ('matrix', retail_math.discover, (symbols['methods'],)),
                ('buffer', retail_buffer.discover, (symbols['methods'],))):
            try:
                stages[name] = analyze(elf, db, pe, *inputs)
            except (ValueError, ReconError, sqlite3.Error) as error:
                stages[name] = dict(state='unresolved', reason=str(error), associations={})
    associations = {}
    for stage in stages.values():
        if associations.keys() & stage['associations'].keys():
            raise ValueError('multiple families claim one declaration')
        for name, claim in stage['associations'].items():
            if stage['state'] != 'corroborated' and claim['state'] == 'corroborated':
                raise ValueError('inconsistent method family result')
            associations[name] = claim
    results = _evidence(symbols['methods'], associations, clock)
    for row in results.values():
        if row['state'] == 'corroborated':
            pe.read_range(row['rva'], row['size'], executable=True)
    counts = Counter(r['state'] for r in results.values())
    return dict(version=1, scope='provisional', program=PROGRAM, program_sha256=windows_sha,
                linux_program=LINUX, linux_sha256=linux_sha, declarations=symbols, event=event,
                clock=clock, methods=results, **stages,
                summary=dict(methods=len(results), corroborated=counts['corroborated'],
                             ambiguous=counts['ambiguous'], conflicts=counts['conflict'],
                             unresolved=counts['unresolved']))


def ranges(report):
    functions = {}
    for name, row in report['methods'].items():
        if row['state'] == 'corroborated':
            evidence = 'Linux '+row['linux_symbol']+' via '+', '.join(row['sources'])+'. Provisional.'
            functions[name] = dict(rva=row['rva'], size=row['size'], evidence=evidence)
    return dict(version=1, program_sha256=report['program_sha256'], functions=functions)


def crosscheck(proposed, prior):
    if (not isinstance(prior, dict) or type(prior.get('version')) is not int
            or prior['version'] != 1 or prior.get('program_sha256') != proposed['program_sha256']):
        raise ValueError('comparison ranges are for a different image or version')
    old = prior.get('functions')
    if not isinstance(old, dict) or any(not isinstance(item, dict) or type(item.get('rva')) is not int
                                        or type(item.get('size')) is not int for item in old.values()):
        raise ValueError('invalid comparison ranges')
    new = proposed['functions']
    common = new.keys() & old.keys()
    different = sorted(n for n in common if any(old[n][k] != new[n][k] for k in ('rva', 'size')))
    return dict(same=len(common)-len(different), different=different, only_discovered=sorted(new.keys()-old.keys()),
                only_prior=sorted(old.keys()-new.keys()))


def _unique(pairs):
    values = dict(pairs)
    if len(values) != len(pairs):
        raise ValueError('duplicate range key')
    return values


def run(config, *, check_hints=False):
    report = discover(config)
    proposed = ranges(report)
    key = digest(report)
    folder = config.root/'state/retail'/key
    if folder.resolve() != folder:
        raise ValueError('linked retail output directory')
    summary = report['summary']
    status = 'provisional' if summary['corroborated'] else 'blocked'
    if summary['conflicts']:
        status = 'conflict'
    result = dict(status=status, program=PROGRAM, summary=summary, symbols=report['declarations']['summary'],
                  report='state/retail/'+key+'/report.json', ranges=None)
    for stage in ('event', 'graph', 'clock', 'matrix', 'buffer'):
        item = report[stage]
        if item['state'] == 'unresolved':
            result.setdefault('gaps', {})[stage] = item['reason']
    if report['graph'].get('gaps'):
        result.setdefault('gaps', {})['callers'] = report['graph']['gaps']
    atomic_json(folder/'report.json', report)
    if proposed['functions']:
        atomic_json(folder/'ranges.json', proposed)
        result['ranges'] = 'state/retail/'+key+'/ranges.json'
    # Prior observations are deliberately unavailable to all discovery steps.
    if check_hints:
        path = config.root/'targets'/PROGRAM/'three-hints.json'
        result['crosscheck'] = crosscheck(proposed, json.loads(path.read_bytes(), object_pairs_hook=_unique))
        if result['crosscheck']['different']:
            result['status'] = 'conflict'
    return result
