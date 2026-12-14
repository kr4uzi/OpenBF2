"""Compare four isolated stream source variants under one pinned ia32 setting."""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from recon import calibration, journal, stream_checks, type_check, types
from recon.config import Config, ReconError
from recon.lifetime import command_signals
from recon.type_evidence import key
from recon.type_signatures import _names
from recon.util import atomic_json, digest, dumps
import stream_debug_sites as editor


PLAN = 'targets/bf2-linux-ia32/memstream-{}.json'
VARIANTS = {'refined': (False, False), 'expressions': (False, True),
            'assertions': (True, False), 'combined': (True, True)}


def reservation(code):
    """Decode only the observed entry sequences. This never participates in a score."""
    if code == bytes.fromhex('55 89 e5 8b 45 0c 5d 8b 40 08 c3'):
        return 0  # Direct read of the completion token's value.
    for prologue in (b'\x55\x89\xe5', b'\x55\x31\xc0\x89\xe5'):
        for instruction, length in ((b'\x83\xec', 1), (b'\x81\xec', 4)):
            start = prologue+instruction
            if code.startswith(start) and len(code) >= len(start)+length:
                size = int.from_bytes(code[len(start):len(start)+length], 'little', signed=True)
                if size > 0 and not size % 4:
                    return size
    raise ValueError('unrecognized stream frame')


def check_sites(evidence, program_sha):
    sites = evidence['sites']
    if (evidence['linux_sha256'] != program_sha or len(sites) != len(stream_checks.CHECKS)
            or {s['method'] for s in sites} != stream_checks.CHECKS.keys()
            or len({s['linux_symbol'] for s in sites}) != len(sites)):
        raise ValueError('inconsistent editor site set or Linux image')
    for site in sites:
        method = site['method']
        expression = re.sub(r'\bmData\b', 'm_buffer', site['expression'])
        name = 'dest' if method in ('read', 'beginRead') else 'src'
        if site['kind'] != 3 or re.sub(r'\bbuffer\b', name, expression) != stream_checks.CHECKS[method]:
            raise ValueError('different diagnostic kind or expression for '+method)


def control_difference(before, after, source):
    """Audit unrelated objects without modifying anything passed to either judge."""
    if before.data == after.data:
        return None
    # The legacy compiler varies one six-character anonymous namespace
    # identifier across builds. Require the same spelling everywhere in
    # each file and identical bytes outside those exact string table ranges.
    prefix = b'_GLOBAL__N_'+re.sub(r'[^a-zA-Z0-9_.]', '_', source).encode()
    pattern = re.compile(re.escape(prefix)+b'([A-Za-z0-9]{6})')

    def ranges(obj):
        tokens, offsets = set(), []
        for section in obj.sections:
            if section.kind != 3 or section.flags or section.name not in ('.strtab', '.shstrtab'):
                continue
            for match in pattern.finditer(obj.data, section.offset, section.offset+section.size):
                tokens.add(match[1])
                offsets.append(match.span(1))
        if len(tokens) != 1:
            raise ValueError('unexpected anonymous namespace labels')
        return sorted(offsets)

    offsets = ranges(before)
    if offsets != ranges(after):
        raise ValueError('changed anonymous namespace locations')
    start = 0
    for lo, hi in offsets+[(len(before.data), len(before.data))]:
        if before.data[start:lo] != after.data[start:lo]:
            raise ValueError('non-stream object changed outside anonymous namespace labels')
        start = hi
    if len(before.data) != len(after.data):
        raise ValueError('changed control object size')
    return dict(anonymous_namespace_labels=len(offsets))


def observations(program, obj, unit, facts, sites):
    entries, rows = {}, {}
    for site in sites:
        symbol, method = site['linux_symbol'], site['method']
        row = facts['functions'][symbol]
        name = row['name']
        original, candidate = program.function(name), obj.function(name)
        if (key(original) != symbol or original.binding != 1
                or _names(name[3:])[0] != ['dice', 'hfe', 'io', 'MemStream', method]):
            raise ValueError('different original symbol for '+method)
        entries[symbol] = dict(symbol=symbol, name=name, unit=unit, address=original.value,
                               size=original.size, binding='global')
        code = obj.bytes(candidate.section, candidate.value, candidate.size)
        rows[method] = dict(symbol=symbol, bytes=original.size, original_frame=site['linux_frame'],
                            candidate_frame=reservation(code))
    counts, comparisons = calibration.score(entries, program, {unit: obj})
    if counts['code_bytes'] != sum(row['bytes'] for row in rows.values()):
        raise ValueError('overlapping stream methods')
    for row in rows.values():
        symbol = row['symbol']
        result = comparisons[symbol]
        if (result['state'] == 'exact') != type_check.supported(facts, symbol):
            raise ValueError('stream function and unit judges disagree on '+symbol)
        row.update(state=result['state'], percentage=result.get('percentage'),
                   relocations=len(result.get('relocation_fields', [])))
    return dict(counts=counts, methods=rows)


def run(config, installer):
    earlier = types.proposal(config, PLAN.format('refined'))
    final = types.proposal(config, PLAN.format('checks'))
    unit = final.plan['unit']
    if (earlier.doc != final.doc or earlier.interface != final.interface
            or earlier.proposed | {stream_checks.SOURCE: stream_checks.candidate(earlier.proposed)}
            != final.proposed):
        raise ValueError('stream proposals differ outside the controlled source changes')
    sites = editor.collect(config, installer)
    check_sites(sites, final.doc['program_sha256'])
    search = calibration.prepare(config, final.doc, [])
    folder = final.folder/'frame-study'
    if folder.resolve() != folder:
        raise ValueError('linked stream study')
    atomic_json(folder/'report.json', dict(status='incomplete', proposal=final.folder.name))
    report = dict(scope='isolated', proposal=final.folder.name, baseline=earlier.folder.name,
                  compiler=search.inputs['compiler_sha256'], judge=search.inputs['judge_sha256'],
                  editor=sites, variants={})
    baseline = None
    for variant, (checks, branches) in VARIANTS.items():
        text = stream_checks.candidate(earlier.proposed, checks=checks, branches=branches)
        sources = earlier.proposed | {stream_checks.SOURCE: text}
        measured = type_check.measure(final, search, sources, folder/variant)
        builds, objects = measured
        if baseline is None:
            baseline = measured
        controls = {}
        for k in objects.keys()-{unit}:
            a, b = baseline[0]['builds'][k], builds['builds'][k]
            if any(a[field] != b[field] for field in ('source', 'dependencies', 'identity')):
                raise ValueError('changed non-stream control inputs')
            change = control_difference(baseline[1][k], objects[k], b['source'])
            if change:
                controls[k] = change
        comparison, units = type_check.compare(final, search.program, baseline, measured)
        atomic_json(folder/variant/'comparison.json', comparison)
        if comparison['failures']:
            raise ValueError('comparison failed for '+variant+' '+str(comparison['failures']))
        build = builds['builds'][unit]
        if checks and '/checkout/'+final.prefix+stream_checks.HEADER not in build['dependencies']:
            raise ValueError('missing diagnostic header dependency')
        if any('4dice3hfe5Debug' in s.name for s in objects[unit].symtab):
            raise ValueError('unexpected diagnostic symbol in release object')
        result = observations(search.program, objects[unit], unit, units[unit], sites['sites'])
        result.update(object=build['sha256'], evidence=digest(builds), probes=comparison['after'],
                      control_differences=controls)
        report['variants'][variant] = result
        print(variant, result['counts'], file=sys.stderr, flush=True)
    report['status'] = 'measured'
    atomic_json(folder/'report.json', report)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--installer', type=Path, required=True)
    args = parser.parse_args()
    try:
        with journal.run_lock(ROOT), command_signals():
            print(dumps(run(Config(ROOT), args.installer)), end='')
    except (OSError, ValueError, ReconError, KeyError, IndexError) as error:
        sys.exit('stream study failed: '+str(error))
