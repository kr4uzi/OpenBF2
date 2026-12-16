"""Source and linked dispatch evidence for a single function comparison."""
from contextlib import closing
from hashlib import sha256
import sqlite3

from . import disasm, packets, seed_bodies, type_inventory, virtual_context
from .config import ReconError
from .reference import ALIASES
from .util import atomic_bytes


def listing(compare):
    unit = compare.unit
    db = disasm.open_index(unit.config, unit.program, expected_sha=unit.profile['program_sha256'])
    if db is None:
        raise ReconError('missing comparison listing')
    with closing(db):
        row = disasm.read_function(db, compare.function)
        target = unit.target
        if (not row or not row['coverage'] or
                (row['name'], row['symbol_table'], row['symbol_index'], row['address'], row['size']) !=
                (target.name, target.table, target.index, target.value, target.size)):
            raise ReconError('changed comparison listing')
        return row


def pinned_body(unit, function):
    """An index is a locator only. Take code from the configured Git commit."""
    config = unit.config
    path = config.root/'state/recon.db'
    relative = unit.source.removeprefix('src/')
    if not path.is_file() or not relative.endswith('.cpp') or not unit.target.name.startswith('_ZN'):
        return None
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro', uri=True)) as db:
        if not db.execute("SELECT 1 FROM sqlite_master WHERE name='reference_entries'").fetchone():
            return None
        name, signature, file, start, end = seed_bodies.indexed(
            db, ALIASES.get(unit.program, unit.program), unit.target, function['prototype'], relative)
    revision, sources = type_inventory.headers(config, sources=[relative])
    source = sources[relative]
    old = unit.body()
    # Normalize only marker spacing so that a second, identical stub cannot
    # stand in for the definition selected by the index.
    mapped = unit.body(old).decode()
    revised, body, _ = seed_bodies.transplant(source.decode('utf-8-sig'), mapped, name,
                                              (start, end), signature)
    if revised.encode() != unit.body(body.encode()):
        raise ValueError('indexed definition and mapped body differ')
    return dict(commit=revision, file=file, lines=[start, end], sha256=sha256(source).hexdigest()), body.encode()


def reference(compare, function):
    """Test local candidates before routing a new job to a model."""
    existing = _reference(compare, function)
    prior = (existing or {}).get('evidence')
    if not getattr(compare.unit, 'automatic_worker', False) or prior and prior['state'] == 'exact':
        return existing
    from . import auto_expression, loop
    candidate = auto_expression.propose(compare.unit)
    if not candidate or prior and prior['candidate'] == sha256(candidate[1]).hexdigest():
        return existing
    generated = measure_reference(compare, *candidate)
    measured = generated.get('evidence')
    if not measured:
        return existing
    if prior and loop.ranking(prior) >= loop.ranking(measured):
        return dict(existing, local_trial=generated)
    return dict(generated, earlier=existing) if existing else generated


def _reference(compare, function):
    """Compare a distinct pinned implementation once, outside worker accounting."""
    unit = compare.unit
    prior = getattr(unit, 'prior_body', None)
    if prior is not None:
        info, body = prior
        return measure_reference(compare, info, body)
    try:
        found = pinned_body(unit, function)
    except (ValueError, ReconError) as error:
        return dict(skipped=str(error))
    if not found:
        return None
    return measure_reference(compare, *found)


def measure_reference(compare, info, body):
    if body == compare.unit.body():
        return dict(info, skipped='identical to current body')
    evidence = compare.evaluate(body)
    # A later submission may compile this very body with a revised header.
    # Preserve the original measurement independently of that retry.
    folder = compare.base/evidence['candidate']
    atomic_bytes(folder/'reference.json', (folder/'comparison.json').read_bytes())
    return dict(info, evidence=evidence)


def measured(title, body, result):
    label = f"{result['state']}, {result['percentage']:.2f}%"
    diagnostics = result['diagnostics'].encode()[:2048].decode(errors='ignore')
    return ('## '+title+'\n'+label+'. Preserve behavior. Avoid artificial stack padding or unused locals.\n'
            +packets.fenced(body.decode(), 'cpp')+packets.fenced(diagnostics))


def enrich(compare, packet, reference=None, *, function=None):
    """Keep the complete listing and declarations. Only add whole optional sections."""
    unit = compare.unit
    limit = unit.config.data['chat']['packet_bytes']
    slots = virtual_context.render(unit.original, unit.target, function or listing(compare))
    sections = [slots, measured('Measured current body', unit.body(), compare.baseline)]
    evidence = (reference or {}).get('evidence')
    if evidence:
        body = (compare.base/evidence['candidate']/'body').read_bytes()
        if sha256(body).hexdigest() != evidence['candidate']:
            raise ReconError('changed reference candidate')
        title = 'Rechecked earlier candidate' if 'prior' in reference else 'Unverified reference body'
        if 'observation' in reference:
            title = 'Measured expression from the decompiler'
        sections.append(measured(title, body, evidence))
    if hasattr(unit, 'cross_context'):
        sections.append(unit.cross_context())
    for section in sections:
        if section:
            available = limit-len(packet.encode())
            if len(section.encode()) <= available:
                packet += section
            else:
                note = section.splitlines()[0]+'\nOmitted due to the packet byte limit.\n'
                if len(note.encode()) <= available:
                    packet += note
    return packet
