"""Private scheduling hints for repeated declaration requests, never ABI or match evidence."""
import re

from .util import digest


_ID = r'[A-Za-z_][A-Za-z0-9_]{0,79}'
_SCOPE = rf'(?:{_ID}::){{0,8}}'
_ARG = rf'(?:const )?{_SCOPE}{_ID}[*&]?'
_METHOD = re.compile(rf'({_SCOPE})({_ID})::({_ID})(\((?:{_ARG}(?:, *{_ARG}){{0,7}})?\)(?: const)?)')
_HEADER = re.compile(rf'(?:/checkout/)?src/(?:[A-Za-z0-9_][A-Za-z0-9_.-]*/)*({_ID})\.h(?:pp)?')
_CALL = re.compile(rf'(?<![\w:])({_SCOPE})({_ID})\s*\(')
_TARGET = re.compile(r'^\+0x[0-9a-f]+ R_386_PC32 different: expected 0x[0-9a-f]+, got (_Z\w+)$', re.M | re.ASCII)


def _headers(row, report):
    deps = row.get('dependencies')
    if not isinstance(deps, dict) or len(deps) > 512:
        return {}
    pins, headers = {}, {}
    for dep in deps.values():
        if dep == 'kit':
            continue
        if not isinstance(dep, dict):
            return {}
        path, sha = dep.get('path'), dep.get('sha256')
        if (not isinstance(path, str) or len(path) > 512 or not isinstance(sha, str)
                or not re.fullmatch('[0-9a-f]{64}', sha)):
            return {}
        if path.endswith(('.h', '.hpp', '.inl')):
            if pins.setdefault(path, sha) != sha:
                return {}
            if match := _HEADER.fullmatch(path):
                headers.setdefault(match[1], set()).add((path.removeprefix('/checkout/'), sha))
    # A queued request can predate a later repair to this owner's headers.
    before = report.get('worker_inputs')
    if before is not None and (not isinstance(before, dict) or before.get('headers') != digest(pins)):
        return {}
    return headers


def _helper(scope, request, targets, headers):
    """Only the simple zero-argument Itanium form in the caller's namespace."""
    prefix = '_ZN'+''.join(str(len(s))+s for s in scope[:-2].split('::')) if scope else '_Z'
    suffix = 'Ev' if scope else 'v'
    hits = set()
    for match in _CALL.finditer(request):
        name = match[2]
        base = prefix+str(len(name))+name
        if base+suffix not in targets:
            continue
        if (match[1] not in ('', scope) or request[:match.start()].endswith(('.', '->'))
                or not request[match.end():].lstrip().startswith(')')
                or any(t != base+suffix and t.startswith(base) for t in targets)):
            return None
        hits.add(name)
    if len(hits) != 1 or not re.search(r'\binline\b', request):
        return None
    name, = hits
    # Naming correspondence alone is insufficient. Require both the measured
    # relocation above and a unique, shared compiler dependency for the prefix.
    camel = name[0].upper()+name[1:]
    stems = [s for s in headers if camel.startswith(s)
             and (s == camel or camel[len(s)].isupper())]
    if len(stems) == 1:
        return stems[0], scope+name+'()'


def _override(scope, owner, method, request, headers):
    """Require the mapped signature and an explicit base/virtual relation."""
    names = set()
    for call in _CALL.finditer(request):
        if call[2] != method:
            continue
        if not re.match(r'\s*\)(?!\s*const\b)', request[call.end():]):
            return None
        qualifier = call[1].removesuffix('::')
        if '::' in qualifier and qualifier.rpartition('::')[0]+'::' != scope:
            return None
        base = qualifier.split('::')[-1]
        if base and base != owner:
            names.add(base)
    for pattern in (rf'\bvirtual(?: declaration)? in ({_ID})\b', rf'\b({_ID}) (?:base|virtual|slot)\b'):
        names.update(n for n in re.findall(pattern, request) if n in headers and n != owner)
    if len(names) != 1:
        return None
    base, = names
    if (base not in headers or re.search(rf'\b(?:{_ID} */ *{base}|{base} */ *{_ID})\b', request)
            or not re.search(rf'\b{method}\s*\(\s*\)', request)):
        return None
    # A qualified reference is sufficient. For prose about a base slot also
    # require a declaration of this virtual or of its mapped override.
    if not re.search(rf'\b(?:{base}::|{owner}::|virtual +{_ID} +){method}\s*\(\s*\)', request):
        return None
    return base, scope+base+'::'+method+'()'


def identify(item, row, report, kind):
    """The caller adds program and kind. Default to an isolated per-symbol issue."""
    sid = item['symbol']
    fallback = digest(['symbol', item['unit'], sid]), 'individual symbol', None
    if kind not in ('type', 'dispatch') or not isinstance(report, dict) or report.get('status') != 'parked':
        return fallback
    proto, request, diagnostics = item.get('prototype'), report.get('header_request'), row.get('diagnostics', '')
    if (report.get('symbol', sid) != sid or not isinstance(proto, str) or len(proto) > 384
            or not isinstance(request, str) or len(request) > 4096 or re.search(r'[^\t\r\n -~]', request)
            or not isinstance(diagnostics, str) or len(diagnostics) > 65536):
        return fallback
    match = _METHOD.fullmatch(proto)
    headers = _headers(row, report)
    if not headers or not match or match[2] == match[3]:
        return fallback
    scope, owner, method, signature = match.groups()
    # An external ID request can be checked against a single linked load.
    # Keep this issue private to the consumer, even for identical requests.
    if (scope == 'dice::hfe::' and method == 'executeServer' and signature == '(int)'
            and re.search(r'\bextern(?:al(?:ly)?)?\b', request)
            and re.search(r'\bIID_IGameServer\b', request)
            and len(headers.get('Ids', ())) == 1 and next(iter(headers['Ids']))[0] == 'src/Core/Ids.h'):
        return fallback[0], 'dice::hfe::IID_IGameServer', 'src/Core/Ids.h'
    helper = _helper(scope, request, set(_TARGET.findall(diagnostics)), headers)
    override = signature == '()' and _override(scope, owner, method, request, headers)
    if bool(helper) == bool(override):
        return fallback
    stem, label = helper or override
    if len(headers[stem]) != 1 or len(label) > 160:
        return fallback
    pin, = headers[stem]
    return digest(['helper' if helper else 'override', pin, label, method, signature]), label, pin[0]


def key(item, row, report, kind):
    return identify(item, row, report, kind)[:2]
