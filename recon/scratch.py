"""One reviewed Win32 function for a shared scratch. Independent of all automatic work."""
import argparse
import base64
from hashlib import sha256
import json
from pathlib import Path
import re
import struct
import sys
from urllib.parse import quote

from . import auto_attribution_origins, auto_fragments, comparison, headers, retail, scratch_target, type_inventory
from .config import Config, ReconError
from .util import atomic_bytes, dumps


SITE = 'https://decomp.me'
_FLAGS = '/TP /O2 /MD'
_MAX_REQUEST = 128 * 1024
_MAX_REPLY = 2 * 1024 * 1024


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def _read(path, limit):
    _require(path.resolve() == path and path.is_file() and path.stat().st_nlink == 1,
             'expected a regular file without links')
    with path.open('rb') as stream:
        raw = stream.read(limit+1)
    _require(len(raw) <= limit, 'input too large')
    return raw


def _select(config, sid, target, source, reference):
    """Project just one ordinary out-of-line method, without surrounding includes or other bodies."""
    root, prototype = config.root, target['prototype']
    original = None
    if reference:
        _require(source is None, 'choose one source')
        path = str(Path(target['header']).with_suffix('.cpp'))
        _, files = type_inventory.headers(config, sources=[path])
        raw = files[path]
    elif source:
        raw = _read(source.absolute(), 1024*1024)
        _require(source.suffix == '.cpp', 'expected a C++ source file')
        path = source.name
    else:
        desc = json.loads(_read(headers._path(root, 'targets/'+retail.LINUX+'/build.json'), 4*1024*1024))
        matches = [u for u in desc['units'].values() if sid in u.get('bodies', {})]
        _require(len(matches) == 1, 'no unique installed source, supply a standalone --source file')
        unit, = matches
        path = unit['source']
        _require(path.startswith('src/') and unit['bodies'][sid] == 'slot_'+sid.replace(':', '_'),
                 'unexpected source or marker')
        raw = _read(headers._path(root, path), 1024*1024)
        original = auto_attribution_origins._body(raw, sid)
        raw = re.sub(rb'/\* (?:recon|end):slot_\d+_\d+ \*/', b'', raw)
    text, slots, _, _ = auto_fragments.extract(path, raw, {sid: prototype})
    if original is not None:
        _require(auto_attribution_origins._body(text.encode(), sid) == original,
                 'selected definition differs from installed method')
    # extract adds one synthetic local include. Only retain the scoped definition.
    selected = text.split('\n', 1)[1]
    selected = selected.replace('/* recon:'+slots[sid]+' */ ', '').replace(' /* end:'+slots[sid]+' */', '')
    comparison.style(selected)
    return selected.strip()


def payload(name, label, code, source, context=''):
    """Emit the linked instruction bytes verbatim. These contain no relocation records."""
    name = name.strip()
    _require(re.fullmatch(r'[?A-Za-z_][A-Za-z0-9_?$@]{0,255}', label), 'unsupported symbol name')
    _require(0 < len(code) <= 4096 and 0 < len(name) <= 100, 'unsupported method extent or title')
    _require(source.strip() and len(source.encode()) <= 32768 and len(context.encode()) <= 32768,
             'empty source or oversized source/context')
    comparison.style(source)
    comparison.style(context, header=True)
    lines = ['.text', '.globl "'+label+'"', '"'+label+'":']
    for i in range(0, len(code), 12):
        lines.append('    .byte '+', '.join(f'0x{x:02x}' for x in code[i:i+12]))
    return dict(name=name, platform='win32', compiler='msvc7.1', compiler_flags=_FLAGS,
                diff_label=label, target_asm='\n'.join(lines), source_code=source.strip(),
                context=context.strip(), libraries=[], diff_flags=[])


def demo():
    # unsigned twice(unsigned x) on 32-bit x86. No original, compiler kit or headers needed.
    return payload('Double an integer', '_twice', bytes.fromhex('8b 44 24 04 03 c0 c3'),
                   'extern "C" unsigned twice(unsigned x) { return x + x; }')


def prepare(config, sid, source=None, context=None, *, reference=False):
    target = scratch_target.targets(config).get(sid)
    _require(target is not None, 'no unique Windows range for this symbol')
    text = _select(config, sid, target, source, reference)
    declarations = ''
    if context:
        _require(context.suffix in ('.h', '.hpp'), 'expected a declaration header')
        declarations = _read(context.absolute(), 32768).decode('utf-8-sig')
    _require(len(target['code']) == target['size'], 'changed Windows range')
    return payload(target['prototype'][:100], target['name'], target['code'], text, declarations)


def save(root, request):
    data = dumps(request).encode()
    _require(len(data) <= _MAX_REQUEST, 'scratch request too large')
    stamp = sha256(data).hexdigest()
    directory = root/'cache/scratch'/stamp
    _require(directory.resolve() == directory, 'linked scratch directory')
    directory.mkdir(mode=0o700, parents=True, exist_ok=True)
    path = directory/'request.json'
    if path.exists():
        _require(_read(path, _MAX_REQUEST) == data, 'existing preview was edited')
    else:
        atomic_bytes(path, data)
    return stamp, directory


def reviewed(root, stamp):
    _require(re.fullmatch('[0-9a-f]{64}', stamp), 'expected the full review digest')
    directory = root/'cache/scratch'/stamp
    data = _read(directory/'request.json', _MAX_REQUEST)
    _require(sha256(data).hexdigest() == stamp, 'reviewed request changed')
    return directory, data


def _reply(data):
    _require(len(data) <= _MAX_REPLY, 'oversized service response')
    reply = json.loads(data)
    _require(isinstance(reply, dict), 'invalid service response')
    return reply


def _slug(reply):
    slug = reply.get('slug')
    _require(isinstance(slug, str) and re.fullmatch('[a-zA-Z0-9]{1,50}', slug), 'invalid scratch ID')
    return slug


def _score(row):
    score, maximum = row.get('score'), row.get('max_score')
    _require(type(score) is int and type(maximum) is int and min(score, maximum) >= -1, 'invalid score')
    return dict(score=score, max_score=maximum)


def created(root, stamp, response):
    """Keep the one-time ownership link separate from the shareable result."""
    directory, data = reviewed(root, stamp)
    request = json.loads(data)
    reply = _reply(response)
    slug = _slug(reply)
    _require(all(reply.get(key) == request[key] for key in
                 ('compiler', 'platform', 'compiler_flags', 'diff_label', 'source_code', 'context', 'name')),
             'scratch does not match the reviewed preview')
    receipt = dict(slug=slug, request_sha256=stamp, **_score(reply))
    token = reply.get('claim_token')
    _require(isinstance(token, str) and 0 < len(token) <= 4096, 'missing claim token')
    link = SITE+'/scratch/'+slug
    private = (link+'/claim?token='+quote(token, safe='')+'\n').encode()
    for path, content in ((directory/'claim.url', private), (directory/'created.json', dumps(receipt).encode())):
        if path.exists():
            _require(_read(path, 16384) == content, 'different scratch already recorded')
        else:
            atomic_bytes(path, content)
    return link


def _target(reply, request):
    """Check that the GET compile reply has this exact target before displaying a score."""
    encoded = reply.get('left_object')
    _require(isinstance(encoded, str), 'expected a compile reply with the target object')
    obj = base64.b64decode(encoded, validate=True)
    _require(len(obj) >= 20 and obj[:2] == b'\x4c\x01' and obj[16:18] == b'\0\0', 'expected i386 COFF')
    count, = struct.unpack_from('<H', obj, 2)
    start = 20 + count*40
    _require(0 < count <= 96 and start <= len(obj), 'invalid target sections')
    sections = [p for p in range(20, start, 40) if obj[p:p+8] == b'.text\0\0\0']
    _require(len(sections) == 1, 'expected one target text section')
    size, offset = struct.unpack_from('<II', obj, sections[0]+16)
    asm = json.loads(request)['target_asm']
    code = bytes(int(x, 16) for line in asm.splitlines() if line.startswith('    .byte ')
                 for x in line.split('.byte ')[1].split(', '))
    # The assembler can add section alignment after the final instruction.
    _require(code and start <= offset <= len(obj)-size and len(code) <= size <= ((len(code)+3) & ~3)
             and obj[offset:offset+len(code)] == code, 'compiled scratch has a different target')


def advisory(root, stamp, response):
    """Read the compiler service's comparison. Never feed an object or score into the judge."""
    directory, request = reviewed(root, stamp)
    receipt = _reply(_read(directory/'created.json', 16384))
    slug = _slug(receipt)
    _require(receipt.get('request_sha256') == stamp, 'wrong scratch receipt')
    reply = _reply(response)
    _require(type(reply.get('success')) is bool, 'invalid compile reply')
    _target(reply, request)
    result = dict(advisory=True, slug=slug, success=reply['success'])
    output = reply.get('compiler_output', '')
    _require(isinstance(output, str), 'invalid diagnostics')
    if output:
        result['diagnostics'] = output[:2048]
    diff = reply.get('diff_output')
    if reply['success'] and diff is not None:
        _require(isinstance(diff, dict), 'invalid diff')
        result.update(_score(dict(score=diff.get('current_score'), max_score=diff.get('max_score'))))
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    steps = parser.add_subparsers(dest='action', required=True)
    steps.add_parser('targets', help='list provisional Windows ranges by Linux symbol ID')
    steps.add_parser('demo', help='make a synthetic Win32 preview without original files')
    make = steps.add_parser('prepare', help='preview one selected method without uploading')
    make.add_argument('symbol')
    origin = make.add_mutually_exclusive_group()
    origin.add_argument('--reference', action='store_true', help='isolate this method from the pinned reference')
    origin.add_argument('--source', type=Path, help='standalone .cpp override, default selects one marked method')
    make.add_argument('--context', type=Path, help='explicit declaration header sent in full')
    for action, help_text in [('request', 'write the reviewed JSON to stdout'),
                              ('created', 'read a scratch creation reply from stdin'),
                              ('score', 'read an advisory compile reply from stdin')]:
        steps.add_parser(action, help=help_text).add_argument('sha256')
    args = parser.parse_args(argv)
    root = Path.cwd().resolve()
    try:
        if args.action == 'targets':
            for sid, target in sorted(scratch_target.targets(Config(root)).items()):
                print(sid, target['size'], 'bytes', target['prototype'])
        elif args.action in ('demo', 'prepare'):
            request = demo() if args.action == 'demo' else prepare(
                Config(root), args.symbol, args.source, args.context, reference=args.reference)
            stamp, directory = save(root, request)
            print('Local preview only. Review the complete public payload before sharing.')
            print(directory/'request.json')
            print('SHA256', stamp)
            if args.action == 'prepare' and not request['context']:
                print('No declarations included. Supply --context for class methods.')
        elif args.action == 'request':
            directory, data = reviewed(root, args.sha256)
            _require(not any((directory/name).exists() for name in ('created.json', 'claim.url')),
                     'scratch already created for this preview')
            sys.stdout.buffer.write(data)
        elif args.action == 'created':
            print('Public scratch', created(root, args.sha256, sys.stdin.buffer.read(_MAX_REPLY+1)))
            print('Private ownership link saved in cache/scratch/'+args.sha256+'/claim.url')
        elif args.action == 'score':
            print(dumps(advisory(root, args.sha256, sys.stdin.buffer.read(_MAX_REPLY+1))), end='')
    except (OSError, ValueError, ReconError, LookupError, TypeError, RecursionError) as error:
        # Never echo the body of an untrusted reply or a claim token.
        parser.error(str(error) if isinstance(error, (ValueError, ReconError)) and
                     not isinstance(error, (UnicodeError, json.JSONDecodeError)) else 'invalid or missing input')


if __name__ == '__main__':
    main()
