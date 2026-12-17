"""Test groups of typed accessors in an isolated, measured source file."""
import re

from . import auto_slots, source
from .util import digest


_GET = re.compile(r'((?:\w+::)*\w+)::get([A-Z]\w*)\(\) const', re.ASCII)


def pairs(plan, rows):
    """An exact boolean setter is a lead for its corresponding getter."""
    if (len(plan.get('units', ())) != 1 or plan.get('experiments') or plan.get('destructor_family')):
        return
    items = plan.get('pilot', []) + plan.get('remainder', [])
    setters = {i.get('prototype'): i for i in items if rows[i['symbol']]['state'] == 'exact'}
    for item in items:
        method = _GET.fullmatch(item.get('prototype', ''))
        if (method and rows[item['symbol']]['state'] == 'different'
                and (setter := setters.get(method[1]+'::set'+method[2]+'(bool)'))):
            yield item, setter, method[1], method[2]


def _definition(text, marker, signature, body):
    if not re.fullmatch(r'slot_\d+_\d+', marker):
        return
    begin, end = '/* recon:'+marker+' */', '/* end:'+marker+' */'
    if text.count(begin) != 1 or text.count(end) != 1:
        return
    head, _, tail = text.partition(begin)
    contents, close, _ = tail.partition(end)
    if (close and re.search(r'\b'+signature+r'\s*$', source.masked(head))
            and re.fullmatch(r'\s*\{\s*'+body+r'\s*\}\s*', contents)):
        return begin+contents+end


def propose(plan, rows, files):
    """Change only fully mapped pairs in the same class, preserving source lines."""
    group = list(pairs(plan, rows))
    if not group:
        return
    key = group[0][0]['unit']
    path = plan['units'][key]
    header = path[:-4]+'.h'
    if not path.endswith('.cpp') or header not in files:
        return
    text, declaration = files[path], files[header]
    slots = plan['description']['units'][key]['bodies']
    classes = auto_slots._classes(declaration)
    candidates, fields = [], set()
    for getter, setter, owner, suffix in group:
        sid, other = getter['symbol'], setter['symbol']
        if (owner != group[0][2] or rows[sid]['dependencies'] != rows[other]['dependencies']
                or '/checkout/'+header not in rows[sid]['dependencies']):
            continue
        matches = [r for r in classes if r['name'] == owner]
        if len(matches) != 1 or matches[0]['issues']:
            continue
        name = 'm_'+suffix[0].lower()+suffix[1:]
        member = [f for f in matches[0]['fields'] if f['name'] == name]
        if (name in fields or len(member) != 1 or member[0]['type'] != 'unsigned char'
                or member[0]['offset'] is None):
            continue
        cls = owner.rsplit('::', 1)[-1]
        get = _definition(text, slots[sid], rf'bool\s+{cls}::get{suffix}\(\)\s+const',
                          rf'return {name} != 0;')
        put = _definition(text, slots[other], rf'void\s+{cls}::set{suffix}\(bool v\)', rf'{name} = v;')
        field = re.compile(rf'(?m)^([ \t]*)unsigned char([ \t]+{name};)')
        if not get or not put or len(field.findall(source.masked(declaration))) != 1:
            continue
        updated, n = field.subn(r'\1bool\2', declaration)
        if n != 1:
            continue
        declaration = updated
        text = text.replace(get, get.replace(' != 0;', ';'))
        fields.add(name)
        candidates.append(getter)
    if candidates:
        first = candidates[0]
        proposal = dict(kind='boolean-accessors', type=group[0][2], changes={header: declaration},
                        definition=text, symbols=[i['symbol'] for i in candidates])
        key = digest([proposal, plan['profile'], rows[first['symbol']]['dependencies']])
        return key, first, proposal, None
