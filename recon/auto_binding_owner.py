"""Re-derive one unused enum extension before the normal console owner comparison."""
from hashlib import sha256
import re

from match import ELF
from . import (auto_binding_boundary, auto_binding_enum, auto_binding_inputs, auto_binding_subset, auto_binding_virtual,
               auto_console, auto_console_inventory, auto_enum_projection, auto_enum_streams, auto_headers,
               auto_owners, auto_plan, auto_reconcile, build, source, type_inventory)
from .config import ReconError
from .util import digest, file_hash


def rules(plan):
    modules = (auto_binding_boundary, auto_binding_enum, auto_binding_inputs, auto_binding_virtual,
               auto_enum_projection, auto_enum_streams, auto_reconcile, type_inventory)
    return digest([file_hash(__file__), [file_hash(m.__file__) for m in modules],
                   plan['revision'], plan['reference'], plan['console_headers'], plan['console_interval']])


def _unused(live, header, declaration, program):
    """The original type may appear only in its one empty definition. No new name may collide."""
    name, = re.findall(r'^enum (\w+)\n', declaration, re.ASCII)
    names = re.findall(r'^    (\w+) = \d+', declaration, re.ASCII | re.M)
    if not names or len(set(names+[name])) != len(names)+1:
        return False
    empty = 'enum '+name+' {};'
    if live[header].count(empty.encode()) != 1:
        return False
    words = re.compile(rb'\b(?:'+b'|'.join(t.encode() for t in names+[name])+rb')\b')
    if words.search(program.encode()):
        return False
    for path, data in live.items():
        if path == header:
            data = data.replace(empty.encode(), b'')
        if words.search(data) and words.search(source.masked(data.decode()).encode()):
            return False
    return True


def _header(owner, live, profile):
    """Use the verified queue files and the supplied production snapshot, including on recovery."""
    plan, key, path = owner.plan, owner.key, owner.path
    if (plan.get('provisional_owner') != key or plan.get('console_family') != key
            or owner.state['files'] != plan['files'] or '-DDEDICATED=1' not in profile['spec']['options']
            or not owner.exact or not plan.get('console_interval')):
        return
    root = auto_plan.folder(owner.view)/'current'
    files = {p: build.tree_path(root, p).read_bytes() for p in plan['files']}
    if auto_owners.hashes(files) != plan['files']:
        return
    staged, extra, overlay = auto_reconcile.prepare(path, files, live, dedicated=True, config=owner.view)
    if (extra or staged != files or len(overlay['conflicts']) != 1 or overlay['changes']):
        return
    header, = overlay['conflicts']
    if (overlay['conflicts'][header] != 'incompatible existing header' or header not in live
            or set(overlay['reused']) != files.keys()-{path, header}):
        return
    reference = plan['console_subset']['reference']
    filename = plan['description']['units'][key]['name']
    target = auto_binding_subset.destination(reference, filename)
    if not target or 'src/'+target != path:
        return
    origin = auto_binding_inputs.repository(owner.view)
    preimages = {'src/'+n: data for n, data in auto_binding_inputs.restore(origin, plan['console_headers']).items()}
    if (preimages.keys() != files.keys()-{path} or preimages[header] != live[header]
            or any(data != files[p] for p, data in preimages.items() if p != header)):
        return
    revision, headers = type_inventory.headers(origin, sources=[reference])
    image = ELF.read(owner.view.original(auto_console.PROGRAM))
    if (revision != plan['revision'] or sha256(headers[reference]).hexdigest() != plan['reference']
            or sha256(image.data).hexdigest() != profile['program_sha256']):
        return
    family = auto_console_inventory.inventory(owner.view, image, units={key})[key]
    if family['file'] != filename or auto_console._SOURCES[family['anchor']] != reference:
        return
    enums, operators, symbols = auto_binding_enum.generate(image, family, headers, reference, target[:-4]+'.h')
    text = files[path].decode()
    if not symbols or plan['console_interval'][-len(symbols):] != symbols or text.count(operators) != 1:
        return
    available = {p[4:]: data for p, data in live.items() if p.startswith('src/') and p.endswith('.h')}
    edits, local = auto_binding_boundary._enums(available, enums)
    if edits != {header[4:]: files[header]} or local.strip() and text.count(local) != 1:
        return
    declaration, = [v for v in enums.values() if v.encode() in files[header] and v.encode() not in live[header]]
    if not _unused(live, header, declaration, text.replace(operators, '')):
        return
    auto_headers._prepare(header, live[header], live, files, dedicated=True, reuse=True)
    auto_headers._prepare(header, files[header], live, files, dedicated=True, reuse=False)
    return header, files[header]


class IntervalOwner(auto_owners.Owner):
    """All ordinary checks run again on the proposed shared declaration, before any build."""

    def proposal(self, live, desc, profile, scope):
        try:
            return super().proposal(live, desc, profile, scope)
        except ReconError as error:
            if not str(error).startswith('owner: header conflicts '):
                raise
            try:
                pending = _header(self, live, profile)
            except auto_owners.ERRORS:
                pending = None
            if not pending:
                raise
        header, data = pending
        changes, mapping, reused = super().proposal(live | {header: data}, desc, profile, scope)
        auto_owners.require(changes.keys() == {self.path} and header in reused, 'changed shared enum projection')
        # Retain this as a real header edit so all existing consumers have to replay.
        return changes | {header: data}, mapping, sorted(set(reused)-{header})


def specialize(owner):
    if not getattr(owner, 'plan', {}).get('console_interval'):
        return owner
    return IntervalOwner(owner.view, owner.state, owner.plan, owner.key, owner.items, owner.rows)
