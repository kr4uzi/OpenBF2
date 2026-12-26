"""The measured yield of bulk requests: how often a try makes its function exact, and what a request costs.

A try is one function of one match request. It is exact when its function became exact through it, and its gain
is then the size of the function. The class of a try is the size band of its function, the state of the earlier
tries on the same state of the function (none, only tries whose replies were not judged, or a judged one), the
step of its request and the route, the model entry which answered, and the percentage band before the try.

The chance that a try is exact comes from a chain of ever finer cells: all tries, the size band, with the try
state, with the step and the route, with the percentage band. Each cell is shrunk towards its parent with a fixed
pseudo-count K, so a cell without tries takes the estimate of its parent. A size band's parent is the band below
it, and functions above 3000 bytes are estimated as those of the band below. The route comes before the
percentage band, so that what a route did counts for every query, also where its tries state no percentage. The
parent of a route's cell is the estimate of its size band and try state times the factor of the route: its exact
tries over those which the estimates of their size bands and try states expect, over all its cells, shrunk
towards 1 with ROUTE_K expected tries. A route which keeps failing is thus found out from all its tries together.

The expected exact bytes of a function are its size times its chance. A function of a band whose estimate is that
of the band below counts at most the largest size of that band: the history cannot tell what a larger function
yields, and the measured yield per function grows little with its size.

The cost of a request is the mean of the input and output tokens of the usage rows of its tier, step and route,
shrunk towards the mean of its tier, then by the size band of the summed bytes of its functions, shrunk towards
the former, and weighted by two numbers of the route. The value of a job is its expected exact bytes per million
weighted tokens.

The history of the stage gives the tries: the rows of state/bulk/attempts.json joined to their requests in
state/usage.jsonl and the job folders, and accepted replies which left no rows, as older rows did not record
accepted replies. Those are placed in the present source when a planner is given. The model reads the stored
records only; it compiles, sends and measures nothing.
"""
from bisect import bisect_right
from collections import Counter, defaultdict
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import time

from .util import atomic_bytes


# Pseudo-count of the chain of cells and of the cost cells. Of 5, 10, 20 and 40, five folds by request over the
# stored history gave 40 the lowest log loss.
K = 40
# Pseudo-count of the factor of a route, in expected exact tries: a route without an exact try in tries which
# expect ROUTE_K exact ones has half the estimate of its size bands and try states.
ROUTE_K = 2.0
# A candidate route with fewer judged tries than this in a cell of a job (size band, try state, step) is still
# explored.
EXPLORE = 30
# A candidate whose replies are rarely judged ends its exploration of a cell after this many tries.
EXPLORE_TRIES = 3*EXPLORE
# One job in this many goes to the second best route, so that its estimate stays alive.
RUNNER_UP = 20
# Cost of a million input and of a million output tokens, relative units, of a route the caller does not weigh.
WEIGHTS = (1.0, 5.0)
# The weighted cost of a request is at least this many tokens, so that the jobs of a route which the caller weighs
# at nothing rank first and among themselves by their expected bytes.
LEAST_COST = 1.0
SIZE_BANDS = ((64, '1-64'), (256, '65-256'), (1024, '257-1024'), (3000, '1025-3000'), (None, '3001+'))
# The history holds one try of a function above 3000 bytes, from the time when the planner offered none: they are
# estimated as functions of the band below, and count at most the largest size of that band, see expected().
ESTIMATED = {'3001+': '1025-3000'}
ESTIMATED_SIZE = {'3001+': 3000}
PERCENT_BANDS = ((40, '0-40'), (60, '40-60'), (80, '60-80'), (95, '80-95'), (None, '95-100'))
UNKNOWN = '?'
# The try states: no earlier try on the state, earlier tries whose replies were none judged, a judged one.
STATES = ('first', 'unjudged', 'judged')
# The build step makes files compile. Its tries are requests, and the history holds no exact bytes of theirs.
BUILD = 'build'
# Accepted replies of the build tier which left no rows were build jobs in the stored history.
BUILD_TIER = 'large'

USAGE = 'state/usage.jsonl'
HISTORY = 'state/bulk/attempts.json'
# Lines of records of tries: one for each function of each request, written with the verdict of its try, and one
# which the measure of its round adds, see bulk_work.Round.
RECORDS = 'state/bulk/tries.jsonl'
LEDGER = 'results/bulk/functions.csv'
EDITS = 'results/bulk/edits'
JOBS = 'state/auto-classes/jobs'
CACHE = 'state/bulk/yield.json'
VERSION = 3
# A row keeps this much of its reply.
ANSWER_LIMIT = 4000
# The trial percentage which the judge prints for an exact function.
WHOLE = 99.95
# The judge's percentage is 100*m/D rounded to 6 places: m equal bytes, at most the original's size, and D the
# larger of the original's and the candidate's sizes. A stamp is inverted for D up to this many bytes above the
# original's size.
SPAN = 64
# Lines of the operator's table.
LINES = 60

_PAIR = re.compile(r'([^,\n]+?) (\d+\.\d)% to (\d+\.\d)%')
_MEMO = {}


def size_band(size):
    """The size band of a function of this many bytes, UNKNOWN without a size."""
    if size is None:
        return UNKNOWN
    for bound, label in SIZE_BANDS:
        if bound is None or size <= bound:
            return label


def percent_band(percentage):
    """The band of a percentage before a try, UNKNOWN without one."""
    if percentage is None or percentage != percentage:
        return UNKNOWN
    for bound, label in PERCENT_BANDS:
        if bound is None or percentage < bound:
            return label


def band(size, percentage):
    """The own cell of a function by its size band and percentage band, as the plan names it: '257-1024 60-80'."""
    return f'{size_band(size)} {percent_band(percentage)}'


def _bands(band):
    """The size bands from the smallest up to this one: the chain of parents of a size band."""
    labels = [label for _, label in SIZE_BANDS]
    return labels[:labels.index(band)+1] if band in labels else [band]


def _cell(size, state, step):
    """The cell in which candidate routes are explored and compared: size band as estimated, try state and step.
    Build jobs have one cell of their step."""
    if step == BUILD:
        return ('', 'first', step)
    band = size_band(size)
    return (ESTIMATED.get(band, band), state, step)


def _judged(row):
    from . import bulk_work
    return bulk_work.judged(row)


def state(rows, stamp):
    """The try state of a function's state: 'first' without an earlier try on it, 'judged' after a try whose reply
    was judged, otherwise 'unjudged'. rows: the rows of its target, stamp: the state. Final rows are no tries."""
    tried = [r for r in rows if r['stamp'] == stamp and not r.get('final')]
    if not tried:
        return 'first'
    return 'judged' if any(_judged(r) for r in tried) else 'unjudged'


def job_functions(job, history):
    """[(size, percentage, try state)] of the functions of a match job of the planner, by the rows of history."""
    from . import bulk_work
    return [(row[3], row[4], state(history.get(bulk_work._target(job, row), []), row[5])) for row in job['functions']]


def offered(value, floor):
    """True unless a positive floor is above the value of the job. A floor of 0 offers every job."""
    return not floor or value >= floor


def _hashed(key):
    return int.from_bytes(hashlib.sha256(str(key).encode()).digest()[:8], 'big')


def _weights(weights, route):
    pair = tuple((weights or {}).get(route, WEIGHTS))
    if len(pair) != 2 or not all(w >= 0 for w in pair):
        raise ValueError(f'the weights of {route} are not two numbers of at least 0: {pair}')
    return pair


def _weighted(weights, route, tokens):
    win, wout = _weights(weights, route)
    return tokens[0]*win+tokens[1]*wout


class Model:
    """Estimates from tries and requests. See the module text.

    tries: dicts with size, percentage, recorded, state, step, route, tier, judged, exact, input, output.
    requests: dicts with tier, step, route, input, output (None without a cost basis), and functions, the tries
    of the request.
    recorded: a percentage counts only where the record gives it whatever the outcome of the try: a row with a
    judged field, whose stamp names it. Older rows record no accepted reply, so the percentages they state are
    those of rejected replies, and their tries lie in the unknown percentage band.
    """

    def __init__(self, tries=(), requests=(), k=K, recorded=True, excluded=()):
        self.k, self.recorded = k, recorded
        # excluded: addresses of functions whose tries are left out, such as those which the rule of the judge
        # caps (bulk_capped): they could not become exact.
        excluded = set(excluded)
        self.tries = [t for t in tries if t.get('step') != BUILD and t.get('address') not in excluded]
        self.builds = [t for t in tries if t.get('step') == BUILD]
        # Build tries whose gain is measured, see records(): (), (route,): tries, exact bytes gained.
        self.build_cells = defaultdict(lambda: [0, 0.0])
        for t in self.builds:
            if t.get('gain') is not None:
                for key in ((), (t['route'],)):
                    self.build_cells[key][0] += 1
                    self.build_cells[key][1] += t['gain']
        # (size band, percentage band): judged tries whose record states their percentage, see explored().
        self.bands = Counter()
        self.requests = list(requests)
        # tries, judged, exact, exact bytes
        self.cells = defaultdict(lambda: [0, 0, 0, 0])
        # (size band, try state, step, route), see _cell(): tries, judged
        self.routes = defaultdict(lambda: [0, 0])
        # (), (tier,), (tier, step, route): requests, input tokens, output tokens
        self.costs = defaultdict(lambda: [0, 0.0, 0.0])
        # Bytes of the functions of each request, for the cost by size, see tokens().
        sizes = Counter()
        for t in tries:
            if t.get('request') is not None and t.get('size') and t.get('step') != BUILD:
                sizes[t['request']] += t['size']
        for t in self.tries:
            for key in self._path(t['size'], self._percentage(t), t['state'], t['step'], t['route']):
                cell = self.cells[key]
                cell[0] += 1
                cell[1] += bool(t['judged'])
                cell[2] += bool(t['exact'])
                cell[3] += t['size'] if t['exact'] else 0
            if t['judged'] and t.get('percentage') is not None:
                self.bands[size_band(t['size']), percent_band(t['percentage'])] += 1
        for t in self.tries+self.builds:
            route = self.routes[_cell(t['size'], t['state'], t['step'])+(t['route'],)]
            route[0] += 1
            route[1] += bool(t['judged'])
        for r in self.requests:
            if r.get('input') is None:
                continue
            keys = [(), (r['tier'],), (r['tier'], r['step'], r['route'])]
            if sizes.get(r.get('id')):
                keys.append((r['tier'], r['step'], r['route'], size_band(sizes[r['id']])))
            for key in keys:
                cost = self.costs[key]
                cost[0] += 1
                cost[1] += r['input']
                cost[2] += r['output']

    def _percentage(self, t):
        return t['percentage'] if t.get('recorded') or not self.recorded else None

    @staticmethod
    def _path(size, percentage, state, step, route):
        s, p = size_band(size), percent_band(percentage)
        s = ESTIMATED.get(s, s)
        return [(), (s,), (s, state), (s, state, step, route), (s, state, step, route, p)]

    def _rate(self, keys, field):
        # The model does not change once made, so each chain is computed once.
        memo = self.__dict__.setdefault('_memo', {})
        found = memo.get((tuple(keys), field))
        if found is None:
            found = memo[tuple(keys), field] = self._chain(keys, field)
        return found

    def _chain(self, keys, field):
        def counted(key):
            n, judged, exact, _ = self.cells.get(key, (0, 0, 0, 0))
            return n, exact if field == 'exact' else judged

        def shrunk(key, parent):
            n, hits = counted(key)
            return parent if n+self.k == 0 else (hits+self.k*parent)/(n+self.k)
        n, hits = counted(())
        rate = hits/n if n else 0.0
        # A size band shrinks towards the band below it, the smallest one towards all tries.
        for band in _bands(keys[1][0]):
            rate = shrunk((band,), rate)
        for key in keys[2:]:
            if len(key) == 4:
                # A route's cell starts from the estimate of its size band and try state times the route's factor.
                rate *= self.factor(key[3], field)
            rate = shrunk(key, rate)
        return rate

    def factor(self, route, field='exact'):
        """The ratio of a route's exact tries, or with field 'judged' its judged ones, to what the estimates of
        their size bands and try states expect, over all its tries, shrunk towards 1 with ROUTE_K expected tries.
        A route without tries has 1."""
        memo = self.__dict__.setdefault('_factors', {})
        if (route, field) not in memo:
            hits = expected = 0.0
            for t in self.tries:
                if t['route'] == route:
                    band = ESTIMATED.get(size_band(t['size']), size_band(t['size']))
                    hits += bool(t[field])
                    expected += self._rate([(), (band,), (band, t['state'])], field)
            memo[route, field] = (hits+ROUTE_K)/(expected+ROUTE_K)
        return memo[route, field]

    def chance(self, size, percentage, state, step, route):
        """The chance that a try of this class makes its function exact. It contains the chance of a judgement."""
        return self._rate(self._path(size, percentage, state, step, route), 'exact')

    def judged_chance(self, size, percentage, state, step, route):
        """The chance that the reply to a try of this class is judged for its function."""
        return self._rate(self._path(size, percentage, state, step, route), 'judged')

    def expected(self, size, percentage, state, step, route):
        """Expected exact bytes of one function: its size times its chance, where its size band takes the estimate
        of the band below at most the largest size of that band (ESTIMATED_SIZE)."""
        if not size:
            return 0.0
        return min(size, ESTIMATED_SIZE.get(size_band(size), size))*self.chance(size, percentage, state, step, route)

    def expected_bytes(self, functions, step, route):
        """Expected exact bytes of a match job. functions: (size, percentage, state) of each function, see
        job_functions(). The history holds no exact bytes of build jobs, so the model gives them none, nor a
        function without a size."""
        return sum(self.expected(size, percentage, state, step, route) for size, percentage, state in functions)

    def tokens(self, tier, step, route, size=None):
        """(input, output) tokens of one request: the mean of its cell shrunk towards the mean of its tier, or of
        all requests where the tier has none; with size, the summed bytes of its functions, then the mean of the
        requests of the cell whose functions lie in its size band, shrunk towards the former."""
        n, i, o = self.costs.get((), (0, 0.0, 0.0))
        base = (i/n, o/n) if n else (0.0, 0.0)
        n, i, o = self.costs.get((tier,), (0, 0.0, 0.0))
        if n:
            base = (i/n, o/n)
        keys = [(tier, step, route)]+([(tier, step, route, size_band(size))] if size else [])
        for key in keys:
            n, i, o = self.costs.get(key, (0, 0.0, 0.0))
            if n+self.k:
                base = (i+self.k*base[0])/(n+self.k), (o+self.k*base[1])/(n+self.k)
        return base

    def expected_cost(self, tier, step, route, weights=None, size=None):
        """Weighted tokens of one request. weights: {route: (input, output)} cost of a million tokens each, at
        least 0; a route which it does not name has WEIGHTS. size: the summed bytes of its functions."""
        return _weighted(weights, route, self.tokens(tier, step, route, size))

    def value(self, functions, tier, step, route, weights=None):
        """Expected exact bytes of a match job per million weighted tokens, at the cost of a request of the summed
        size of its functions. The cost of a request is at least LEAST_COST weighted tokens."""
        size = sum(s for s, _, _ in functions if s) or None
        cost = max(self.expected_cost(tier, step, route, weights, size), LEAST_COST)
        return self.expected_bytes(functions, step, route)/(cost/1e6)

    def measured(self, size, state, step, route):
        """(tries, judged tries) of a route in the cell of a function: its size band, try state and step."""
        return tuple(self.routes.get(_cell(size, state, step)+(route,), (0, 0)))

    def explored(self, size, percentage):
        """Judged tries with a known percentage before the try in the own cell of a function: its size band, above
        3000 bytes its own, and its percentage band. Below EXPLORE the cell is not measured: its estimate is that
        of a parent cell, and the planner offers it on a bounded share. A percentage counts here also where the
        record states it only for rejected replies: the count is of tries made, not of their outcome. The chance
        does not count such percentages, so an explored cell has the estimate of its size band, try state, step and
        route until recorded tries of its percentage band exist: the tries made there are among those of that
        estimate, and no measure tells their percentage bands apart."""
        return self.bands.get((size_band(size), percent_band(percentage)), 0)

    def build_bytes(self, route, held=None):
        """Expected exact bytes of one build request: the measured gain of the build tries of the route, shrunk
        with K towards that of all measured build tries, at most held, the bytes which the job's units hold
        back."""
        n, gained = self.build_cells.get((), (0, 0.0))
        rate = gained/n if n else 0.0
        n, gained = self.build_cells.get((route,), (0, 0.0))
        if n+self.k:
            rate = (gained+self.k*rate)/(n+self.k)
        return rate if held is None else min(rate, held)

    def build_value(self, tier, route, held=None, weights=None):
        """Expected exact bytes of a build job per million weighted tokens, see build_bytes() and value()."""
        cost = max(self.expected_cost(tier, BUILD, route, weights), LEAST_COST)
        return self.build_bytes(route, held)/(cost/1e6)

    def choose(self, key, functions, tier, step, routes, weights=None, planned=None):
        """The route of a job among candidates, in the caller's order.

        The cells of a job are those of its functions (size band, try state, step); a build job has one. While at
        least half of the job's functions lie in cells where a candidate has fewer than EXPLORE judged tries and
        fewer than EXPLORE_TRIES tries, the candidate is still explored for the job: of these the one with the
        fewest tries in its least tried cell of the job is chosen, the first on a tie. A rare cell beside common
        ones thus does not keep a candidate explored for every job which holds it.

        Afterwards the candidates which are measured for the job, by their recorded tries alone, compete: the one
        with the best value, the cheaper one on equal values, except one job in RUNNER_UP by a stable hash of its
        key, which goes to the second. A candidate whose tries are only planned has no measure of its own, so it
        gets no more jobs of the plan than its exploration; while no candidate is measured, the first one takes
        the job. The key should change from one request to the next (the stamps of its functions), else the same
        jobs go to the second each time.
        planned: a Counter of tries chosen but not yet recorded, by cell and route. They count as judged, and
        the chosen route's grow by the job's functions in each cell, so that one plan spreads its exploration.
        """
        routes, functions = list(routes), list(functions)
        cells = Counter(_cell(size, state, step) for size, _, state in functions)
        cells = cells or Counter({_cell(None, 'first', step): 1})
        shares = list(cells.values())

        def unexplored(counts):
            return 2*sum(w for w, (t, j) in zip(shares, counts) if j < EXPLORE and t < EXPLORE_TRIES) >= sum(shares)
        recorded, counts = [], []
        for route in routes:
            recorded.append([tuple(self.routes.get(cell+(route,), (0, 0))) for cell in cells])
            extra = [planned[cell+(route,)] if planned is not None else 0 for cell in cells]
            counts.append([(t+x, j+x) for (t, j), x in zip(recorded[-1], extra)])
        open_ = [n for n, cs in enumerate(counts) if unexplored(cs)]
        if open_:
            chosen = min(open_, key=lambda n: (min(t for t, _ in counts[n]), n))
        else:
            pool = [n for n, cs in enumerate(recorded) if not unexplored(cs)] or [0]
            values = {n: self.value(functions, tier, step, routes[n], weights) for n in pool}
            costs = {n: self.expected_cost(tier, step, routes[n], weights) for n in pool}
            order = sorted(pool, key=lambda n: (-values[n], costs[n], n))
            chosen = order[1] if len(order) > 1 and _hashed(key) % RUNNER_UP == 0 else order[0]
        if planned is not None:
            for cell, count in cells.items():
                planned[cell+(routes[chosen],)] += count
        return routes[chosen]

    def table(self, weights=None):
        """Rows for the operator by size band, try state, step and route, with the present estimates."""
        rows = defaultdict(lambda: dict(tries=0, judged=0, exact=0, bytes=0, input=0.0, output=0.0, chance=0.0,
                                        expected=0.0, weighted=0.0))
        for t in self.tries+self.builds:
            row = rows[size_band(t['size']) if t['step'] != BUILD else '', t['state'], t['step'], t['route']]
            row['tries'] += 1
            row['judged'] += bool(t['judged'])
            row['exact'] += bool(t['exact'])
            row['bytes'] += t['size'] if t['exact'] else 0
            row['input'] += t.get('input') or 0
            row['output'] += t.get('output') or 0
            row['weighted'] += _weighted(weights, t['route'], (t.get('input') or 0, t.get('output') or 0))
            if t['step'] != BUILD:
                p = self.chance(t['size'], self._percentage(t), t['state'], t['step'], t['route'])
                row['chance'] += p
                row['expected'] += (t['size'] or 0)*p
        result = []
        for (band, try_state, step, route), row in rows.items():
            million = row['weighted']/1e6
            result.append(dict(band=band, state=try_state, step=step, route=route, **row,
                               yield_=row['bytes']/million if million else None,
                               estimate=row['chance']/row['tries'] if step != BUILD else None,
                               value=row['expected']/million if million and step != BUILD else None))
        bands = [label for _, label in SIZE_BANDS]+[UNKNOWN, '']
        return sorted(result, key=lambda r: (r['step'] == BUILD, bands.index(r['band']), STATES.index(r['state'])
                                             if r['state'] in STATES else 9, r['step'], r['route']))

    def report(self, weights=None, joins=None, lines=LINES):
        """The table as text of at most `lines` lines."""
        tries = self.tries
        weighted = [_weighted(weights, r['route'], (r['input'], r['output'])) for r in self.requests
                    if r.get('input') is not None]
        idle = [_weighted(weights, r['route'], (r['input'], r['output'])) for r in self.requests
                if r.get('input') is not None and r.get('functions') == 0]
        head = [f'Bulk yield: {len(tries)} tries, {sum(bool(t["judged"]) for t in tries)} judged, '
                f'{sum(bool(t["exact"]) for t in tries)} exact, {sum(t["size"] for t in tries if t["exact"])} exact '
                f'bytes; {len(self.builds)} build tries; {len(self.requests)} requests; K {self.k}.',
                'Weighted tokens: input x w_in + output x w_out per route (default 1 and 5). Estimate: the mean '
                'chance of the cell\'s tries.',
                f'Requests without tries: {len(idle)}, {sum(idle)/1e6:.2f} M of {sum(weighted)/1e6:.2f} M weighted '
                'tokens, left out of B/Mw.']
        if joins:
            import textwrap
            counted = sorted(joins.items(), key=lambda kv: -kv[1])
            head += textwrap.wrap('Join: '+', '.join(f'{k} {v}' for k, v in counted), 118, subsequent_indent='  ')
        columns = ('band', 'state', 'step', 'route', 'tries', 'judged', 'exact', 'bytes', 'in k', 'out k', 'B/Mw',
                   'est %', 'est B/Mw')
        body = []
        for r in self.table(weights):
            body.append((r['band'] or '-', r['state'], r['step'], r['route'], r['tries'], r['judged'], r['exact'],
                         r['bytes'], f'{r["input"]/1e3:.0f}', f'{r["output"]/1e3:.0f}', _number(r['yield_']),
                         '-' if r['estimate'] is None else f'{100*r["estimate"]:.1f}', _number(r['value'])))
        room = lines-len(head)-1
        if len(body) > room:
            left = body[room-1:]
            body = body[:room-1]+[('...', f'{len(left)} more cells', '', '', sum(r[4] for r in left),
                                   sum(r[5] for r in left), sum(r[6] for r in left), sum(r[7] for r in left),
                                   '', '', '', '', '')]
        widths = [max(len(str(x)) for x in col) for col in zip(columns, *body)]
        text = head+['  '.join(str(x).ljust(w) if n < 4 else str(x).rjust(w)
                               for n, (x, w) in enumerate(zip(row, widths))).rstrip()
                     for row in [columns]+body]
        return '\n'.join(text[:lines])+'\n'


def _number(value):
    return '-' if value is None else f'{value:.0f}'


# --- the stored history ----------------------------------------------------------------------------------------

def _sha(text):
    return hashlib.sha256(text.encode()).hexdigest()


def _short(name):
    from .bulk_listing import qualified
    return '::'.join(qualified(name)[-2:])


def _target_name(target):
    """(name, address or None) of a match target."""
    name, _, address = target.partition(':')[2].partition('@')
    return name, int(address, 16) if address else None


def _requests(root):
    """[request] of the usage rows of the bulk stage, in their order."""
    path = root/USAGE
    result = []
    if not path.is_file():
        return result
    with path.open('rb') as stream:
        for index, line in enumerate(stream):
            row = json.loads(line)
            if not row['id'].startswith('bulk-'):
                continue
            result.append(dict(id=row['id'].split('/')[0], index=index, route=row['model'], tier=row['tier'],
                               kind=row['kind'], status=row.get('status'), cost=row.get('cost'),
                               input_tokens=row.get('input_tokens'), output_tokens=row.get('output_tokens'),
                               tokens=row.get('tokens'), seconds=row.get('seconds') or 0))
    return result


def _ledger(root):
    """Addresses of the exact functions of the last measurement."""
    path = root/LEDGER
    if not path.is_file():
        return set()
    with path.open(newline='') as stream:
        return {int(r['address'], 16) for r in csv.DictReader(stream)}


def _edits(root):
    """{source name: {(old, new)}} of the accepted edits."""
    base, result = root/EDITS, {}
    if base.is_dir():
        for path in sorted(base.rglob('*.json')):
            name = path.relative_to(base).as_posix().removesuffix('.json')
            result[name] = {(e['old'], e['new']) for e in json.loads(path.read_bytes()).get('edits', ())}
    return result


def _answer(root, identity):
    path = root/JOBS/identity/'answer.json'
    if not path.is_file():
        return None
    reply = json.loads(path.read_bytes()).get('reply') or {}
    return reply.get('answer') or ''


def _started(root, identity):
    """The start time of a request, or None."""
    path = root/JOBS/identity/'request.json'
    runs = json.loads(path.read_bytes()).get('runs') if path.is_file() else None
    return (runs or [{}])[0].get('started')


def _committed(root):
    """[(commit time, {address})] of the committed versions of the ledger, oldest first. Outside a git checkout,
    or where git fails, there are none."""
    return [(when, set(found)) for when, found in _ledgers(root)]


def _ledgers(root):
    """[(commit time, {address: (size, source name)})] of the committed versions of the ledger, oldest first. The
    source name is the corpus name of the unit's source."""
    import io
    import subprocess

    def git(*args):
        return subprocess.run(['git', '-C', str(root), *args], capture_output=True, text=True, check=True,
                              timeout=120).stdout
    try:
        commits = [line.split() for line in git('log', '--format=%H %ct', '--', LEDGER).splitlines() if line]
    except (OSError, subprocess.SubprocessError):
        return []
    result = []
    for commit, when in commits:
        try:
            text = git('show', f'{commit}:{LEDGER}')
        except (OSError, subprocess.SubprocessError):
            # The commit removed the file.
            continue
        result.append((int(when), {int(r['address'], 16): (int(r['size']), _source(r.get('source', '')))
                                   for r in csv.DictReader(io.StringIO(text))}))
    return sorted(result, key=lambda item: item[0])


def _source(value):
    """The corpus name of the source of a ledger row: origin:src/name."""
    return value.partition(':')[2].removeprefix('src/')


def _records(root):
    """The records of tries, one per request and target, in the order of their first lines. The lines of one
    request and target are merged in their order: the line which the measure of a round adds completes the one
    which the verdict of the try wrote, and a line written twice changes nothing. A line which a process left half
    written is skipped."""
    path = Path(root)/RECORDS
    merged = {}
    if path.is_file():
        for line in path.read_bytes().splitlines():
            try:
                record = json.loads(line)
            except ValueError:
                continue
            if not isinstance(record, dict) or not record.get('request') or not record.get('target'):
                continue
            merged.setdefault((record['request'], record['target']), {}).update(record)
    return list(merged.values())


def _gains(root, builds, facts):
    """Set the gain of each stored build try: the exact bytes of the sources which it made compile.

    A source made compile in the time between two committed ledgers has exact functions in the later one and none
    in the earlier one. Its bytes in the later ledger go in equal parts to the build tries of that time whose
    files, the file of a row's target or the files of an accepted reply, are the source or have its folder and
    stem. A rejected reply gained nothing. An accepted one before the first ledger, after the last one or
    without a start time has no measured gain."""
    ledgers = _ledgers(root)
    times = [when for when, _ in ledgers]
    newly = []
    for n, (_, found) in enumerate(ledgers):
        sources = defaultdict(int)
        before = {source for _, source in ledgers[n-1][1].values()} if n else None
        for size, source in found.values():
            if before is not None and source not in before:
                sources[source] += size
        newly.append(sources)

    def files(t):
        if t['target']:
            return {t['target'].removeprefix('build:')}
        fact = facts.setdefault(t['request'], {})
        if 'files' not in fact:
            from . import bulk_work
            answer = _answer(root, t['request'])
            fact['files'] = sorted(bulk_work.parse(answer)) if answer else []
        return set(fact['files'])
    claims, matched = Counter(), {}
    for t in builds:
        t['gain'] = None
        if not t['accepted']:
            # A rejected reply changed nothing.
            t['gain'] = 0
            continue
        started = _started(root, t['request'])
        window = bisect_right(times, started) if started is not None else 0
        if not 0 < window < len(ledgers):
            continue
        names = files(t)
        stems = {os.path.splitext(f)[0] for f in names}
        found = [s for s in newly[window] if s in names or os.path.splitext(s)[0] in stems]
        matched[id(t)] = window, found
        for source in found:
            claims[window, source] += 1
    for t in builds:
        if id(t) in matched:
            window, found = matched[id(t)]
            t['gain'] = sum(newly[window][s]/claims[window, s] for s in found)


def _window(committed, started, address):
    """[exact in the last committed ledger before the request, exact in the first one after it]; None where
    there is no such ledger or no start time."""
    if started is None:
        return [None, None]
    before = [found for when, found in committed if when <= started]
    after = [found for when, found in committed if when > started]
    return [address in before[-1] if before else None, address in after[0] if after else None]


def _costs(requests):
    """Set input and output tokens of each request, and its basis.

    A row with both counts gives them. A row with a total only, as a command route records it, is split by the
    input share of the rows of its tier which give both. A row without tokens takes the tokens per second of the
    rows of its route with tokens, else those of its tier, so that it falls back to its seconds.
    """
    share, speed = defaultdict(lambda: [0, 0]), defaultdict(lambda: [0, 0.0])
    for r in requests:
        if r['input_tokens'] is not None and r['output_tokens'] is not None:
            for key in (r['tier'], None):
                share[key][0] += r['input_tokens']
                share[key][1] += r['input_tokens']+r['output_tokens']
        if r['tokens'] and r['seconds']:
            for key in (('route', r['route']), ('tier', r['tier'])):
                speed[key][0] += r['tokens']
                speed[key][1] += r['seconds']

    def split(r, total):
        part = share[r['tier']] if share[r['tier']][1] else share[None]
        fraction = part[0]/part[1] if part[1] else 0.85
        return total*fraction, total*(1-fraction)
    for r in requests:
        if r['input_tokens'] is not None and r['output_tokens'] is not None:
            r.update(input=r['input_tokens'], output=r['output_tokens'], basis='tokens')
        elif r['tokens']:
            r.update(zip(('input', 'output'), split(r, r['tokens'])), basis='total')
        else:
            rate = next((n/s for n, s in (speed[('route', r['route'])], speed[('tier', r['tier'])]) if s), None)
            if r['seconds'] and rate:
                r.update(zip(('input', 'output'), split(r, r['seconds']*rate)), basis='seconds')
            else:
                r.update(input=None, output=None, basis='none')


def _placer(planner):
    """A function which gives the functions of a kept reply whose bodies hold one of its blocks in the present
    source: [target, name, address, size, unit]. The candidates are the scored functions of the units whose own
    file the reply changes, or, for a reply which changes headers only, of the unit of the same folder and stem."""
    from . import bulk_work
    snapshot = planner.snapshot
    by_file, stems = {}, {}
    for key, unit in snapshot.units.items():
        if unit['origin'] == 'reference':
            by_file.setdefault(unit['name'].removeprefix('src/'), key)
    for name, key in by_file.items():
        stems.setdefault(os.path.splitext(name)[0], key)

    def place(answer):
        changes = bulk_work.parse(answer)
        keys = [by_file[f] for f in changes if f in by_file]
        keys = keys or [stems[os.path.splitext(f)[0]] for f in changes if os.path.splitext(f)[0] in stems]
        places = []
        for name, rows in changes.items():
            text = snapshot.corpus.text(name) or ''
            lines = None
            for change in rows:
                new = change['new']
                starts = [m.start() for m in re.finditer(re.escape(new), text)] if new.strip() else []
                if not starts:
                    # A later edit changed it: the first line of the new text which occurs once.
                    lines = lines or [line.strip() for line in text.split('\n')]
                    for line in new.split('\n'):
                        if len(line.strip()) > 8 and lines.count(line.strip()) == 1:
                            first = lines.index(line.strip())
                            places.append((name, first, first))
                            break
                    continue
                for start in starts[:3]:
                    first = text.count('\n', 0, start)
                    places.append((name, first, first+max(0, new.rstrip('\n').count('\n'))))
        found = []
        for key in dict.fromkeys(keys):
            unit = snapshot.units[key]
            for name, address, size, _, _ in snapshot.scores.get(key, ()):
                if not name or bulk_work._LIBRARY.match(name):
                    continue
                bodies = [b for b in planner._bodies(name, unit) if b[1:] != bulk_work._WHOLE]
                # The block lies in the body, or the body lies in a block of about its own size.
                if any(file == where and (start-2 <= first and last2 <= last+2 or
                                          first <= start <= first+6 and last <= last2 <= last+6)
                       for file, start, last in bodies for where, first, last2 in places):
                    target = bulk_work._key(name, address, (name, address) in planner.locals)
                    found.append([target, name, address, size, key])
        return found
    return place


def _sizes(root, planner):
    """{name: [(address, size)]} of the original's functions."""
    from . import bulk
    if planner is not None:
        image = planner.image
    else:
        from match import ELF
        from .config import Config
        image = ELF.read(Config(root).original(bulk.PROGRAM))
    result = defaultdict(list)
    for s in bulk._functions(image):
        if s.name and (s.value, s.size) not in result[s.name]:
            result[s.name].append((s.value, s.size))
    return result


def invert(name, size, stamp):
    """The percentage of a function's state from its stamp, digest([name, percentage]), or None.

    The judge's percentage is round(100*m/D, 6) with m equal bytes, at most the original's size, and D the larger
    of the original's and the candidate's sizes; D is tried from the original's size up to SPAN bytes above it.
    Whether a stamp inverts depends on the state alone, not on what became of a try on it.
    """
    if not size or not stamp:
        return None
    # util.digest() of [name, value], written out so that a value costs one hash.
    head, tail = '[\n  '+json.dumps(name, ensure_ascii=True)+',\n  ', '\n]\n'
    seen = set()
    for denominator in range(size, size+SPAN+1):
        for equal in range(size+1):
            value = round(100*equal/denominator, 6)
            if value in seen:
                continue
            seen.add(value)
            if hashlib.sha256((head+repr(value)+tail).encode()).hexdigest() == stamp:
                return value
    return None


def records(root, planner=None, sizes=None, facts=None):
    """(requests, tries, joins, facts) of the stored history of a checkout.

    A row of the history joins its request by its request id, else by its reply, which a row keeps up to
    ANSWER_LIMIT characters. A request without rows was accepted when every block of its reply is an accepted
    edit; a match job of it gives the functions which its blocks lie in, when a planner is given. joins counts
    rows and requests by how they joined or why they did not.

    A try is exact when it was accepted, it is the last try of its target and its function is exact in the
    ledger now. An accepted row must also have reached 100 %. A placed function must not be exact in the
    committed ledger before its request, nor missing from the first committed one after it.

    The try state of a row comes from the earlier rows of its target on its stamp. A placed try follows the latest
    earlier try of its target by request: it is the first on a new state after an accepted try or without an
    earlier try, else it takes the stamp of that row and the state of the tries on it. The percentage of a row with
    a judged field is recorded, inverted from its stamp (invert()), whatever became of its reply.

    sizes: {name: [(address, size)]}; read from the original when not given.
    facts: {'requests': {request id: what its job folder and the placement gave}, 'stamps': {target and stamp:
    percentage}}, from an earlier call; returned extended.
    """
    root = Path(root)
    facts = facts or {}
    facts = dict(requests={k: dict(v) for k, v in facts.get('requests', {}).items()},
                 stamps=dict(facts.get('stamps', {})))
    stamps = facts['stamps']
    known_requests = facts['requests']
    requests = _requests(root)
    by_id = {r['id']: r for r in requests}
    history = json.loads((root/HISTORY).read_bytes()) if (root/HISTORY).is_file() else {}
    exact = _ledger(root)
    joins = Counter()
    # The records of a request state its tries, so its rows and its reply are not read for them.
    of_request = defaultdict(list)
    for record in _records(root):
        of_request[record['request']].append(record)
    for r in requests:
        fact = known_requests.setdefault(r['id'], {})
        if not fact.get('answer'):
            # A reply which has not arrived yet is read again next time.
            answer = _answer(root, r['id'])
            fact['answer'] = _sha(answer[:ANSWER_LIMIT]) if answer else None
    by_answer = defaultdict(list)
    for r in requests:
        if known_requests[r['id']]['answer']:
            by_answer[known_requests[r['id']]['answer']].append(r['id'])

    # Rows which are tries, with their request.
    rows = []
    for target, items in history.items():
        kind = target.split(':')[0]
        for n, row in enumerate(items):
            if row.get('final'):
                joins['row: final, no request'] += 1
                continue
            if kind not in ('match', 'build'):
                joins['row: local step, no request'] += 1
                continue
            identity = row.get('request')
            if identity:
                how = 'row: request id' if identity in by_id else 'row not joined: request id without usage row'
            elif row['answer']:
                found = by_answer.get(_sha(row['answer']), [])
                identity = found[0] if len(found) == 1 else None
                how = ('row: answer text' if identity else 'row not joined: answer of no stored reply' if not found
                       else 'row not joined: answer of several replies')
            else:
                how = 'row not joined: no request id and no answer'
            if identity in of_request:
                joins['row: its request has records'] += 1
                continue
            joins[how] += 1
            rows.append((target, n, row, by_id.get(identity)))

    # Requests without rows.
    joined = {r['id'] for _, _, _, r in rows if r}
    edits = None
    place = committed = None
    kept = []
    for r in requests:
        if r['id'] in of_request:
            joins['request: with records'] += 1
            continue
        if r['id'] in joined:
            joins['request: with rows'] += 1
            continue
        fact = known_requests[r['id']]
        if 'outcome' not in fact:
            answer = _answer(root, r['id']) if fact['answer'] else None
            if not answer:
                outcome = 'no answer'
            else:
                from . import bulk_work
                blocks = [(f, c['old'], c['new']) for f, cs in bulk_work.parse(answer).items() for c in cs]
                if edits is None:
                    edits = _edits(root)
                if not blocks:
                    outcome = 'no blocks'
                elif all((old, new) in edits.get(f, ()) for f, old, new in blocks):
                    outcome = 'accepted'
                else:
                    found = sum((o, n) in edits.get(f, ()) for f, o, n in blocks)
                    outcome = f'{found} of {len(blocks)} blocks accepted'
            if outcome in ('accepted', 'no blocks'):
                # A reply which left no rows once only changes when its edits do.
                fact['outcome'] = outcome
        else:
            outcome = fact['outcome']
        if outcome != 'accepted':
            joins['request without rows: '+(outcome if outcome in ('no answer', 'no blocks') else
                                            'reply not among accepted edits')] += 1
            continue
        if r['tier'] == BUILD_TIER:
            joins['request without rows: accepted, build tier'] += 1
            fact['placed'] = None
            kept.append((r, None))
            continue
        if 'placed' not in fact and planner is not None:
            place = place or _placer(planner)
            committed = _committed(root) if committed is None else committed
            started = _started(root, r['id'])
            fact['placed'] = [p+_window(committed, started, p[2]) for p in place(_answer(root, r['id']))]
        if 'placed' not in fact:
            joins['request without rows: accepted, not placed (no planner)'] += 1
            continue
        joins['request without rows: accepted, placed' if fact['placed'] else
              'request without rows: accepted, no function placed'] += 1
        kept.append((r, fact['placed']))

    if sizes is None and (rows or kept):
        sizes = _sizes(root, planner)
    sizes = sizes or {}

    def size_of(name, address):
        found = sizes.get(name, ())
        if address is not None:
            found = [f for f in found if f[0] == address] or found
        return found[0] if found else (address, None)

    # Percentages of states which a judged row of the same target names.
    known = defaultdict(dict)
    current = defaultdict(set)
    if planner is not None:
        for units in planner.snapshot.scores.values():
            for name, _, _, _, percentage in units:
                current[name].add(percentage)
    from . import bulk_work
    from .util import digest

    def own(target, row, seen):
        """The percentage before and after of a judged row, from its outcome."""
        name, _ = _target_name(target)
        pairs = [m for m in _PAIR.finditer(row['outcome']) if m[1].strip().lstrip(', ') == _short(name)]
        if not pairs:
            return None, None
        m = pairs[min(seen, len(pairs)-1)]
        return float(m[2]), float(m[3])
    seen = Counter()
    parsed = {}
    for target, n, row, request in rows:
        if target.startswith('match:') and _judged(row):
            key = (request['id'] if request else row['answer'][:200], _short(_target_name(target)[0]))
            parsed[target, n] = own(target, row, seen[key])
            seen[key] += 1
            if parsed[target, n][0] is not None:
                known[target].setdefault(row['stamp'], parsed[target, n][0])

    def percentage_of(target, stamp):
        if stamp in known[target]:
            return known[target][stamp]
        name, _ = _target_name(target)
        for value in current.get(name, ()):
            if digest([name, value]) == stamp:
                known[target][stamp] = value
                return value
        return None

    tries = []
    by_request = Counter()
    for target, n, row, request in rows:
        if request is None:
            continue
        judged = _judged(row)
        if target.startswith('build:'):
            tries.append(dict(request=request['id'], index=request['index'], target=target, name=None, address=None,
                              size=None, percentage=None, recorded=False, state='first', step=BUILD,
                              route=request['route'], tier=request['tier'], judged='progressed' in row['outcome'],
                              exact=False, accepted=False, origin='row'))
            by_request[request['id']] += 1
            continue
        name, address = _target_name(target)
        address, size = size_of(name, address)
        before, after = parsed.get((target, n), (None, None))
        recorded = False
        if 'judged' in row:
            # The row of a judged reply states its percentage, the row of an unjudged one does not: the stamp
            # gives both.
            key = f'{target} {row["stamp"]}'
            if key not in stamps:
                stamps[key] = invert(name, size, row['stamp'])
            if stamps[key] is not None:
                before, recorded = stamps[key], True
        before = before if before is not None else percentage_of(target, row['stamp'])
        earlier = [r for r in history[target][:n] if r['stamp'] == row['stamp'] and not r.get('final')]
        accepted = row['outcome'].endswith(bulk_work.ACCEPTED)
        after = row.get('after', after)
        tries.append(dict(request=request['id'], index=request['index'], target=target, name=name, address=address,
                          size=size, percentage=before, recorded=recorded,
                          state='first' if not earlier else 'judged' if any(map(_judged, earlier)) else 'unjudged',
                          step=row.get('step', 'text'), route=request['route'], tier=request['tier'], judged=judged,
                          exact=accepted and after is not None and after >= WHOLE, accepted=accepted, origin='row',
                          stamp=row['stamp']))
        by_request[request['id']] += 1
    # The tries of recorded requests, as their records state them. The route is the entry which answered. An
    # accepted try of a round which ended before its measure has no line of the measure: whether it made its
    # function exact is then read from the ledger as for a row.
    for r in requests:
        for record in of_request.get(r['id'], ()):
            build = record.get('kind') == 'build'
            unmeasured = not build and 'exact' not in record and bool(record.get('accepted'))
            tries.append(dict(
                request=r['id'], index=r['index'], target=record['target'], name=record.get('name'),
                address=record.get('address'), size=record.get('size'), percentage=record.get('percentage'),
                recorded=not build and record.get('percentage') is not None, state=record.get('state', 'first'),
                step=BUILD if build else record.get('step', 'text'), route=r['route'], tier=r['tier'],
                judged=bool(record.get('judged')),
                exact=bool(record.get('accepted') and (record.get('exact') or unmeasured)),
                accepted=bool(record.get('accepted')), origin='record', stamp=record.get('stamp'),
                **(dict(gain=record.get('gain')) if build else dict(unmeasured=True) if unmeasured else {})))
            by_request[r['id']] += 1
    # Accepted replies without rows follow the latest earlier try of their target by request. An accepted try
    # changed the function, so the next one is the first on a new state.
    timed = defaultdict(list)
    for t in tries:
        if t['target'].startswith('match:'):
            timed[t['target']].append(t)
    for r, placed in kept:
        if placed is None:
            tries.append(dict(request=r['id'], index=r['index'], target=None, name=None, address=None, size=None,
                              percentage=None, recorded=False, state='first', step=BUILD, route=r['route'],
                              tier=r['tier'], judged=True, exact=False, accepted=True, origin='accepted reply'))
            by_request[r['id']] += 1
            continue
        for target, name, address, size, _, *window in {p[0]: p for p in placed}.values():
            before = sorted((t for t in timed.get(target, ()) if t['index'] < r['index']),
                            key=lambda t: (t['index'], t['origin'] != 'row'))
            latest = before[-1] if before else None
            stamp = None if latest is None or latest['accepted'] else latest['stamp']
            earlier = [t for t in before if t['stamp'] == stamp] if stamp else []
            was, later = window or (None, None)
            # A function exact in the committed ledger before the request, or not yet in the one after it, did not
            # become exact through this reply.
            t = dict(request=r['id'], index=r['index'], target=target, name=name, address=address, size=size,
                     percentage=percentage_of(target, stamp) if stamp else None, recorded=False,
                     state='first' if not earlier else 'judged' if any(e['judged'] for e in earlier) else 'unjudged',
                     step='text', route=r['route'], tier=r['tier'], judged=True,
                     exact=was is not True and later is not False, accepted=True, origin='placed', stamp=stamp)
            tries.append(t)
            timed[target].append(t)
            by_request[r['id']] += 1
    # A function exact now is credited to the last try of its target, if that one was accepted.
    last = {}
    for t in tries:
        if t['target'] and t['target'].startswith('match:'):
            if t['target'] not in last or t['index'] >= last[t['target']]['index']:
                last[t['target']] = t
    for t in tries:
        if t['step'] != BUILD and (t['origin'] != 'record' or t.get('unmeasured')):
            t['exact'] = bool(t['exact'] and t['accepted'] and t['address'] in exact and last[t['target']] is t)
    builds = [t for t in tries if t['step'] == BUILD and t['origin'] != 'record']
    if builds:
        _gains(root, builds, known_requests)
    _costs(requests)
    steps = defaultdict(Counter)
    for t in tries:
        steps[t['request']][t['step']] += 1
    for r in requests:
        r['step'] = steps[r['id']].most_common(1)[0][0] if steps[r['id']] else (
            BUILD if r['tier'] == BUILD_TIER else 'text')
        r['functions'] = by_request[r['id']]
    for t in tries:
        r = by_id[t['request']]
        share = max(1, r['functions'])
        t['input'] = r['input']/share if r['input'] is not None else None
        t['output'] = r['output']/share if r['output'] is not None else None
    tries.sort(key=lambda t: (t['index'], t['target'] or ''))
    return requests, tries, dict(joins), facts


# --- loading with a cache --------------------------------------------------------------------------------------

def _signature(root):
    """Size and modification time of each file the records come from. An edit file is written by renaming a new
    one into its folder, which changes the folder: the edits are stood for by the number of their folders and the
    latest modification time among them."""
    result = []
    for name in (USAGE, HISTORY, RECORDS, LEDGER):
        try:
            info = (root/name).stat()
            result.append([name, info.st_size, info.st_mtime_ns])
        except FileNotFoundError:
            result.append([name, None, None])
    folders, latest = 0, None
    for folder, _, _ in os.walk(root/EDITS):
        try:
            when = os.stat(folder).st_mtime_ns
        except FileNotFoundError:
            continue
        folders += 1
        latest = when if latest is None else max(latest, when)
    result.append([EDITS, folders, latest])
    return result


def _missing(facts):
    """True if a planner could place an accepted reply which no planner placed yet."""
    return any(f.get('outcome') == 'accepted' and 'placed' not in f for f in facts.get('requests', {}).values())


def inputs(root, planner=None, write=True):
    """(requests, tries, joins) of a checkout, from its cache while the files it came from are unchanged.

    The cache, state/bulk/yield.json, also keeps what the job folders and the placement gave for each request,
    so that a changed history reads only the replies of new requests. A planner places accepted replies which
    left no rows, once. write: False leaves the cache as it is, as the plan does.
    """
    root = Path(root).resolve()
    signature = _signature(root)
    memo = _MEMO.get(root)
    if memo and memo[0] == signature and not (planner is not None and _missing(memo[2])):
        return memo[1]
    path = root/CACHE
    cached = None
    if path.is_file():
        try:
            cached = json.loads(path.read_bytes())
        except ValueError:
            cached = None
    if cached and cached.get('version') != VERSION:
        cached = None
    if cached and cached['signature'] == signature and not (planner is not None and _missing(cached['facts'])):
        result = cached['requests'], cached['tries'], cached['joins']
        facts = cached['facts']
    else:
        requests, tries, joins, facts = records(root, planner, facts=cached['facts'] if cached else None)
        result = requests, tries, joins
        if write and signature == _signature(root):
            atomic_bytes(path, json.dumps(dict(version=VERSION, signature=signature, facts=facts, requests=requests,
                                               tries=tries, joins=joins), separators=(',', ':')).encode())
    _MEMO[root] = (signature, result, facts)
    return result


def load(root, planner=None, k=K, excluded=(), write=True):
    """The model of a checkout's stored history. See inputs(). excluded: addresses of functions whose tries are
    left out."""
    requests, tries, _ = inputs(root, planner, write)
    return Model(tries, requests, k, excluded=excluded)


def _planner(root):
    """A planner of the last measurement which writes no rows, as the plan uses it."""
    from . import bulk_plan, bulk_work
    from .config import Config
    planner = bulk_work.Planner(bulk_plan.Measured(Config(root)))
    planner.path = None
    return planner


def main(argv=None):
    parser = argparse.ArgumentParser(prog='python3 -m recon.bulk_yield', description=__doc__.split('\n')[0])
    parser.add_argument('--root', default='.', help='folder containing recon.toml')
    parser.add_argument('--weights', action='append', default=[], metavar='ROUTE=IN,OUT',
                        help='cost of a million input and output tokens of a route, relative units')
    parser.add_argument('--no-place', action='store_true',
                        help='do not read the last measurement to place accepted replies which left no rows')
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()
    weights = {}
    for item in args.weights:
        route, _, pair = item.partition('=')
        weights[route] = tuple(float(x) for x in pair.split(','))
    started = time.time()
    requests, tries, joins = inputs(root)
    if not args.no_place and _missing(_MEMO[root][2]):
        # Accepted replies which left no rows are placed once, in the last measurement.
        requests, tries, joins = inputs(root, _planner(root))
    model = Model(tries, requests)
    sys.stdout.write(model.report(weights, joins, LINES-1))
    sys.stdout.write(f'Loaded in {time.time()-started:.1f} s.\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
