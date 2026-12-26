"""The plan of the bulk stage: names the judge cannot find, and what the stock asks of the workers.

The plan reads the last measurement, the class of functions which the rule of the judge caps as far as its cache
holds it (bulk_capped), and the measured yield (bulk_yield). It compiles, judges, sends and writes nothing.
"""
from bisect import bisect_right
from collections import Counter, defaultdict
import json

from . import bulk
from .util import digest


# The names which block the most code, so that one later job can settle each of them.
CENSUS = 30
# The plan states the expected exact bytes of this many first jobs of a pass.
HEADS = (100, 200)


class Names:
    """Global and weak names which the judge finds in the original, by its own rule.

    A relocation to any other name never compares equal. A function which uses a name the original does not
    hold at all cannot be exact. Names which the original holds only as local symbols are a class of their
    own: the comparison of the installed files proves a reference to __dso_handle with the startup object
    which defines it, and a file which defines such a name globally can make it local.
    """

    def __init__(self, image):
        self.held = {s.name for s in image.symtab if s.name and s.section and s.binding in (1, 2)}
        self.held |= set(image.plt.values()) | set(image.copy_objects)
        self.local = {s.name for s in image.symtab if s.name and s.section and s.binding == 0}-self.held

    def kind(self, name):
        return 'local' if name in self.local else 'absent'

    def functions(self, image):
        """{function: frozenset of names} of an object's functions which use global or weak names the judge cannot find."""
        starts = defaultdict(lambda: defaultdict(list))
        for s in image.symtab:
            if s.kind == 2 and s.section and s.name:
                starts[s.section][s.value].append(s)
        result = defaultdict(set)
        for section, rows in image.relocations.items():
            groups = starts.get(section)
            if not groups:
                continue
            values = sorted(groups)
            for r in rows:
                sym = r.symbol
                if sym.kind == 3 or not sym.name or sym.binding not in (1, 2) or sym.name in self.held:
                    continue
                n = bisect_right(values, r.offset)-1
                # Aliases share their code, so each of them uses the name.
                for f in groups[values[n]] if n >= 0 else ():
                    if r.offset < f.value+f.size:
                        result[f.name].add(sym.name)
        return {name: frozenset(found) for name, found in result.items()}


class Measured:
    """The last measurement as the stage left it, as far as it belongs to the current tree and its inputs.

    The stage's own stamps decide. Every unit of a tree which is not current, an object of other inputs and a
    score of another rule, program or judge are stale and give no rows.
    """

    def __init__(self, config):
        corpus = bulk.Corpus(config)
        current = corpus.current()
        self.corpus, self.units = corpus, corpus.units()
        self.builds = {key: bulk.compile_unit(corpus, key, unit, cached=True) if current else
                       dict(status='stale', folder=None) for key, unit in self.units.items()}
        self.scores = bulk.score(corpus, self.units, self.builds, cached=True)
        self.exact = bulk.exact(self.scores)
        self.stale = sum(row['status'] == 'stale' or row['status'] == 'ok' and key not in self.scores
                         and (row['folder']/'unit.o').stat().st_size <= bulk._MAX_OBJECT
                         for key, row in self.builds.items())


def label(job):
    return ' '.join((job['kind'], job['tier'], job.get('step', 'text')))


def requests(planner, table=None):
    """Requests the stock needs if every reply is judged and changes nothing, by kind, tier and step.

    Each pass takes the jobs as the stage selects them, each function in one job. A function whose source the
    request would not show is left out of its job and stays open. The planner must not write its rows.

    table: a dict which receives a row per tier, step and entry, see entry_rows().
    """
    from . import bulk_work
    sent, kept = Counter(), set()
    while True:
        jobs = [job for job in (_checked(planner, job, kept) for job in planner.select(10**6)) if job]
        if not jobs:
            return dict(sorted(sent.items()))
        for job in jobs:
            sent[label(job)] += 1
            if table is not None:
                _count(planner, table, job)
            if job['kind'] != 'match':
                planner.note(job['target'], job['stamp'], 'planned without progress')
                continue
            for row in job['functions']:
                _, name, _, _, percentage, stamp = row
                # A judged try with a listing, as a scored reply leaves it.
                planner.note(bulk_work._target(job, row), stamp, f'{name} {percentage:.1f}% to {percentage:.1f}%',
                             step=job['step'], judged=True, after=percentage, difference='(planned)')


def _checked(planner, job, kept):
    """The job after the planner's listing check and its check of the source which the request shows. A
    function which passed the listing check once is not compared again."""
    if job['kind'] != 'match':
        return job
    fresh = [r for r in job['functions'] if (job['unit'], r[1]) not in kept]
    passed = (planner.prune(dict(job, functions=fresh)) or dict(functions=[]))['functions'] if fresh else []
    kept.update((job['unit'], r[1]) for r in passed)
    rows = [r for r in job['functions'] if (job['unit'], r[1]) in kept]
    return planner.shown(dict(job, functions=rows)) if rows else None


def _count(planner, table, job):
    """Add a job of the plan to its row of the table: one request, its functions and bytes, its expected exact
    bytes and weighted tokens with its entry, and whether it explores. The functions are those which the listing
    check and the check of the shown source left."""
    from . import bulk_yield
    key = ' '.join((job['tier'], job.get('step', 'text') if job['kind'] == 'match' else 'build', str(job['entry'])))
    row = table.setdefault(key, dict(requests=0, functions=0, bytes=0, expected=0.0, cost=0.0, exploring=0))
    row['requests'] += 1
    row['cost'] += job['cost']
    row['exploring'] += bool(job.get('explore'))
    if job['kind'] == 'match':
        row['functions'] += len(job['functions'])
        row['bytes'] += sum(r[3] for r in job['functions'])
        row['expected'] += planner.yield_model().expected_bytes(
            bulk_yield.job_functions(job, planner.history), job['step'], job['entry'])
    else:
        row['bytes'] += job['held']
        row['expected'] += job['expected']


def first_round(config, planner, selected):
    """The first round of a pass as advance() takes it from the selection, before held tiers, sessions and the
    listing check: its places (a batch or a set of open connections of one route), its jobs, those which explore,
    their expected exact bytes, and the exploring jobs which the bounds of their cells kept out of it while it had
    places. Exploring jobs beyond the share of the round take the places which the measured jobs leave free, see
    bulk_work.explorers() and bulk_work.Exploring; the answers which wait to be judged again hold open tries."""
    from . import bulk_agent, bulk_work

    def route(job):
        try:
            return bulk_work._route(config, job)
        except (AttributeError, KeyError, TypeError):
            # Settings without entries, such as those of a test, send over open connections.
            return None
    taken, held, first, later = [], 0, None, []
    cells = bulk_work.Exploring(planner, [item['job'] for item in bulk_work._kept(config)])

    def turns():
        yield from ((False, job) for job in selected)
        yield from ((True, job) for job in later)
    for free_place, job in turns():
        if job.get('step') == bulk_agent.ROUTE or taken and route(job) != first:
            continue
        places = bulk_work.BATCH_JOBS if (first if taken else route(job)) else bulk_work.OPEN_JOBS
        if len(taken) == places:
            break
        if job.get('explore'):
            share = bulk_work.explorers(planner, places)
            if not free_place and sum(bool(j.get('explore')) for j in taken) >= share:
                if share:
                    later.append(job)
                continue
            if not cells.admits(job):
                held += 1
                continue
        first = first if taken else route(job)
        taken.append(job)
        cells.add(job)
    places = bulk_work.BATCH_JOBS if first else bulk_work.OPEN_JOBS
    return dict(places=places, share=bulk_work.explorers(planner, places), jobs=len(taken),
                exploring=sum(bool(j.get('explore')) for j in taken),
                expected=round(sum(j.get('expected', 0) for j in taken), 1),
                exploring_expected=round(sum(j.get('expected', 0) for j in taken if j.get('explore')), 1),
                held_back=held)


def entry_rows(table):
    """The rows of a table of requests in their order, with the expected bytes and the weighted tokens rounded."""
    return {k: dict(v, expected=round(v['expected'], 1), cost=round(v['cost'])) for k, v in sorted(table.items())}


def bands(planner):
    """{size band and percentage band: functions and bytes} of the stock: the functions which are neither exact
    nor nameless, of reference units, and among them those which the offer holds now.

    The offer cuts neither a percentage nor a size; the classes which it leaves out are those of left_out()."""
    from . import bulk_yield
    offered = {row[2] for rows in planner.offer().values() for _, _, row in rows}
    result = {}
    for key, rows in planner.snapshot.scores.items():
        if planner.snapshot.units[key]['origin'] != 'reference':
            continue
        for name, address, size, _, percentage in rows:
            if address in planner.snapshot.exact or not name:
                continue
            band = f'{bulk_yield.size_band(size)} {bulk_yield.percent_band(percentage)}'
            row = result.setdefault(band, dict(functions=0, bytes=0, offered=0, offered_bytes=0))
            row['functions'] += 1
            row['bytes'] += size
            if address in offered:
                row['offered'] += 1
                row['offered_bytes'] += size
    order = [f'{s} {p}' for _, s in bulk_yield.SIZE_BANDS for _, p in bulk_yield.PERCENT_BANDS]
    return dict(sorted(result.items(), key=lambda kv: (order.index(kv[0]) if kv[0] in order else len(order), kv[0])))


def left_out(planner):
    """{class: functions and bytes} of the stock which no job of the plan holds, by the first reason which
    applies: a name of the library, the rule of the judge (bulk_capped), instructions which agree with data which
    only the unit check can prove, a name which the original does not hold, a size which no tier takes, a state
    whose attempts are used up, a value below the least value. The functions which no request can show are
    counted by report(). An address counts once, in the first class. Build targets count apart: those whose state
    used up its tries, with the units and bytes which they hold back, and those below the least value."""
    from . import bulk_work
    classes, seen = {}, set()

    def add(label, address, size):
        if address in seen:
            return
        seen.add(address)
        row = classes.setdefault(label, dict(functions=0, bytes=0))
        row['functions'] += 1
        row['bytes'] += size
    for key, rows in sorted(planner.snapshot.scores.items()):
        if planner.snapshot.units[key]['origin'] != 'reference':
            continue
        capped = planner.members(key)
        for name, address, size, state, percentage in rows:
            if address in planner.snapshot.exact or not name:
                continue
            if bulk_work._LIBRARY.match(name):
                add('library name', address, size)
            elif name in capped:
                add('capped by the rule of the judge', address, size)
            elif state == 'unverified' and percentage >= 99.99:
                add('instructions agree, data for the unit check', address, size)
            elif planner.blocked(key, name):
                add('name which the original does not hold', address, size)
            elif planner.tier(size) is None:
                add('no tier takes its size', address, size)
            else:
                tier = planner.tier(size)
                target = bulk_work._key(name, address, (name, address) in planner.locals)
                if not planner.step(target, digest([name, percentage]), planner.sessions(tier)):
                    add('attempts of its state used up', address, size)
    # The build targets whose state used up its tries, as the last selection found them.
    for target, (units, size) in sorted(getattr(planner, 'bounded', {}).items()):
        row = classes.setdefault('build targets at their bound', dict(jobs=0, units=0, bytes=0))
        row['jobs'] += 1
        row['units'] += units
        row['bytes'] += size
    # The jobs of the last selection which the least value left out.
    for (target, *_), (functions, size) in sorted(getattr(planner, 'below', {}).items()):
        label = 'build targets below the least value' if target.startswith('build:') else 'jobs below the least value'
        row = classes.setdefault(label, dict(jobs=0, functions=0, bytes=0))
        row['jobs'] += 1
        row['functions'] += functions
        row['bytes'] += size
    capped = getattr(planner, 'capped', None)
    if capped is not None and capped.missing:
        classes['units whose class the cache does not hold'] = dict(units=len(capped.missing))
    return classes


def census(planner, top=CENSUS):
    """Functions and bytes of the names which the judge cannot find: at any percentage, and among them those
    whose state is open. A function which uses a name the original does not hold is blocked. One which uses only
    names the original holds as local symbols is offered and counted apart.
    """
    from . import bulk_work
    sizes, stock, sets, names = {}, set(), defaultdict(set), defaultdict(set)
    for key, name, address, size, percentage in planner.candidates(0):
        found = planner.absent(key).get(name)
        if not found:
            continue
        sizes[address] = size
        sets[address] |= found
        tier = planner.tier(size)
        target = bulk_work._key(name, address, (name, address) in planner.locals)
        if tier and percentage >= planner.floor and planner.step(target, digest([name, percentage]),
                                                                 planner.sessions(tier)):
            stock.add(address)
    for address, found in sets.items():
        for other in found:
            names[other].add(address)
    alone = Counter(next(iter(found)) for found in sets.values() if len(found) == 1)

    def count(addresses):
        return dict(functions=len(addresses), bytes=sum(sizes[a] for a in addresses))
    blocked = {a for a, found in sets.items() if any(planner.names.kind(n) == 'absent' for n in found)}
    local = set(sets)-blocked
    rows = [dict(name=n, kind=planner.names.kind(n), functions=len(found), bytes=sum(sizes[a] for a in found),
                 offered=len(found & stock), alone=alone[n]) for n, found in names.items()]
    rows.sort(key=lambda r: (-r['bytes'], r['name']))
    return dict(count(blocked), offered=count(blocked & stock), local=dict(count(local), offered=count(local & stock)),
                names=len(names), largest=rows[:top])


def report(config):
    """What the next passes would ask. Nothing is sent, compiled, judged or written.

    selectable: the jobs of the next pass by kind, tier and step; entries: those jobs by tier, step and entry, with
    their functions, bytes, expected exact bytes and weighted tokens; heads: the expected exact bytes of the first
    jobs of a pass, in the order in which it takes them; round: the first round of the pass with its exploring
    share; percentages: the tries whose percentage counts in the estimates; bands: the stock by size and percentage
    band; left_out: the classes of the stock which no job holds; stock: the same table as entries for every
    request which the stock asks if every reply is judged and changes nothing; unshown: the functions and the
    build jobs which these requests leave out because they cannot show them; waiting: the answers which the next
    pass judges again before it sends anything.
    """
    from . import bulk_work
    snapshot = Measured(config)
    planner = bulk_work.Planner(snapshot)
    # Rows of the planned requests stay in memory, and so do the caches of the planner.
    planner.path = None
    # A pass takes the first of these which its bound and the listing check admit.
    selected = planner.select(10**6)
    jobs = Counter(label(job) for job in selected)
    first = {}
    for job in selected:
        _count(planner, first, job)
    heads, total = {}, 0.0
    for n, job in enumerate(selected, 1):
        total += job.get('expected', 0)
        if n in HEADS:
            heads[str(n)] = round(total, 1)
    for n in HEADS:
        heads.setdefault(str(n), round(total, 1))
    exploring = sum(bool(j.get('explore')) for j in selected)
    model = planner.yield_model()
    result = dict(units=len(snapshot.units), scored=len(snapshot.scores), stale=snapshot.stale,
                  least=getattr(planner, 'least', bulk_work.LEAST_VALUE),
                  explore_percent=getattr(planner, 'explore', bulk_work.EXPLORE_PERCENT),
                  selectable=dict(sorted(jobs.items())),
                  entries=entry_rows(first), heads=heads,
                  exploring=dict(jobs=exploring, of=len(selected),
                                 expected=round(sum(j['expected'] for j in selected if j.get('explore')), 1)),
                  round=first_round(config, planner, selected),
                  # The tries whose percentage counts in the estimates: until records of tries exist, the chance
                  # of a function does not depend on its percentage, see docs/bulk.md.
                  percentages=dict(recorded=sum(bool(t.get('recorded')) and t.get('percentage') is not None
                                                for t in model.tries), tries=len(model.tries)),
                  bands=bands(planner), left_out=left_out(planner), absent=census(planner))
    # The functions which the requests leave out because they cannot show their source. They stay open.
    planner.unshown.clear()
    stock = {}
    result['requests'] = requests(planner, stock)
    result['stock'] = entry_rows(stock)
    # The build jobs whose request cannot show the whole functions of their errors count apart, with the bytes
    # which their units hold back.
    builds = {t: size for t, size in planner.unshown.items() if t.startswith('build:')}
    result['unshown'] = dict(functions=len(planner.unshown)-len(builds),
                             bytes=sum(planner.unshown.values())-sum(builds.values()),
                             builds=len(builds), build_bytes=sum(builds.values()))
    result['waiting'] = waiting(config)
    return result


def waiting(config):
    """The answers which wait to be judged again by the next pass, see bulk_work.Round.accept, and the targets
    of their functions, which no job of the plan holds."""
    from . import bulk_work
    path = getattr(config, 'root', None) and config.root/bulk_work.KEPT
    kept = json.loads(path.read_bytes()) if path and path.is_file() else []
    return dict(answers=len(kept), targets=len(bulk_work.carried(config)))
