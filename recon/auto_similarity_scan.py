"""Find cross-owner method analogues in the original IA-32 disassembly.

A peer describes overlap in normalized instruction windows. It says nothing
about common source, an equivalent implementation or a matching verdict.
"""
from collections import Counter, defaultdict
from contextlib import closing
from hashlib import sha256
import json

from match import ELF, Unusable
from . import auto_plan, auto_similarity, disasm
from .config import ReconError
from .type_evidence import key


def _groups(image, db):
    """Exclude aliases and ambiguous names before looking up instruction listings."""
    defined = [s for s in image.symtab if s.kind == 2 and 0 < s.section < len(image.sections)]
    names = Counter(s.name for s in defined)
    addresses = Counter(s.value for s in defined)
    symbols = {s.name: s for s in defined if s.size and names[s.name] == addresses[s.value] == 1}
    groups = defaultdict(list)
    for name, address, metadata in db.execute(
            "SELECT name,address,metadata FROM functions WHERE name GLOB '_ZN*' AND coverage=1 AND failure=''"):
        symbol = symbols.get(name)
        if symbol is None or symbol.value != address:
            continue
        try:
            record = json.loads(metadata)
            if record['alias'] != 'false' or record['name'] != name:
                continue
            member = auto_similarity._member(record)
            if member:
                signature = member['method'], member['parameters'], member['const']
                groups[signature].append((symbol, member['owner'], record['prototype']))
        except (ValueError, TypeError, LookupError, AttributeError):
            continue
    return groups


def _shapes(image, db, group):
    for symbol, owner, prototype in group:
        try:
            record = disasm.read_function(db, symbol.name)
            if record['prototype'] != prototype:
                continue
            rows = auto_similarity._instructions(image, symbol, record)
            if rows:
                _, windows = auto_similarity._shape(rows)
                if len(windows) >= 4:
                    yield key(symbol), owner, prototype, windows
        except (ReconError, Unusable, ValueError, TypeError, LookupError, AttributeError):
            continue


def _peers(shapes):
    """Count intersections only for pairs sharing a window within this signature."""
    postings = defaultdict(list)
    best = {}

    def consider(target, peer, common, union):
        sid, _, prototype, _ = target
        peer_sid, _, peer_prototype, _ = peer
        # A stable symbol key breaks ties for display, not a claim of uniqueness.
        rank = common / union, common, peer_sid
        if sid not in best or rank > best[sid][0]:
            best[sid] = rank, (prototype, peer_sid, peer_prototype, common, union)

    for i, shape in enumerate(shapes):
        _, owner, _, windows = shape
        counts = Counter()
        for window in windows:
            counts.update(postings[window])
            postings[window].append(i)
        for j, common in counts.items():
            other = shapes[j]
            if common < 4 or other[1] == owner or other[0] == shape[0]:
                continue
            union = len(windows) + len(other[3]) - common
            if common * 2 >= union:
                consider(shape, other, common, union)
                consider(other, shape, common, union)
    return {sid: value for sid, (_, value) in best.items()}


def scan(config):
    """Map symbol IDs to (prototype, peer ID, peer prototype, shared count, union count)."""
    image = ELF.read(config.original(auto_plan.PROGRAM))
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=sha256(image.data).hexdigest())
    if db is None:
        raise ReconError('missing disassembly index; run disasm '+auto_plan.PROGRAM)
    result = {}
    with closing(db):
        for group in _groups(image, db).values():
            if len(group) > 1:
                result.update(_peers(list(_shapes(image, db, group))))
    return dict(sorted(result.items()))
