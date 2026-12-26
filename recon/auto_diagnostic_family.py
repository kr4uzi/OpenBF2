"""Recover related release checks using guarded diagnostic calls in the paired build."""
from hashlib import sha256
import re

from . import (auto, auto_assert_lines, auto_owners, auto_plan, auto_reconcile, auto_repair,
               auto_schedule, auto_serialization, auto_stream_header, build, comparison, editor_index, source)
from .config import ReconError
from .util import atomic_json, digest, file_hash


_ROOT = 'src/AI/AIInterface/BFKnowledge/'
COVER = _ROOT+'AITemplateCover.cpp'
MANAGER = _ROOT+'AITemplatePlugInManager.cpp'
_DEBUG = auto_serialization.DEBUG
_LIVE = auto_stream_header.SHORT
_INCLUDE = '#include "../../../Core/Debug.h"'
# The target image is pinned. Map array accesses by member displacement and stride,
# not the lexical order of methods or an assumed correspondence of source lines.
_PORTALS = {
    '33:49291': ('getPortalCenter', 'centers', 0x73d151, '8b45088d14408b46188b48088d04915e8be55dc20400'),
    '33:53136': ('getPortalNormal', 'normals', 0x73d1d1, '8b45088d14408b46188b480c8d04915e8be55dc20400'),
    '33:64687': ('getPortalXZExtentR', 'xzExtentR', 0x73d251, '8b56188b028b4d08d904885e8be55dc20400'),
    '33:51561': ('getPortalXZExtentL', 'xzExtentL', 0x73d2d1, '8b56188b42048b4d08d904885e8be55dc20400'),
}
_LOOKUP = '33:24223'
_FIELDS = {COVER: _PORTALS, MANAGER: {_LOOKUP: ('getWorkingFileAndPath', 'workingFiles', 0x723584,
                                               '8b750883c710578bceff15c406fc005f8bc65e8be55dc20800')}}


def lines(config, path):
    pe = auto_assert_lines._image(config)
    paths = [row for row in editor_index._paths(pe).values() if row['path'] == path[4:]]
    record, = paths
    fixups = editor_index.highlow(pe)
    sites = {}
    for sid, (_, _, field, post) in _FIELDS[path].items():
        site = editor_index._assertion(pe, fixups, record, field)
        guard = site['guard_rva']
        before = ('837e180075' if path == COVER else '8b7dfc3b7e1875')
        expr = 'm_portalInfo' if path == COVER else 'templIt != m_template2FileMap.end()'
        if ((site['ctor_rva'], site['dtor_rva']) != (0x56ef0, 0x57530) or site['expression'] != expr
                or pe.read_range(guard-len(before)//2+1, len(before)//2).hex() != before
                or pe.read_range(site['resume_rva'], len(post)//2).hex() != post):
            raise ValueError('unexpected assertion guard or access')
        sites[sid] = site['line']
    return sites


def _body(sid):
    if sid == _LOOKUP:
        return ('    std::map<AITemplatePlugIn*, std::string>::const_iterator it = m_workingFiles.find(object);\n'
                '    BF_ASSERT(it != m_workingFiles.end());\n    return it->second;')
    return '    BF_ASSERT(m_portals);\n    return m_portals->m_'+_PORTALS[sid][1]+'[portal];'


def _slot(sid):
    return 'slot_'+sid.replace(':', '_')


def _annotate(text, path, sites):
    for sid in _FIELDS[path]:
        body = '/* recon:'+_slot(sid)+' */ {\n'+_body(sid)+'\n} /* end:'+_slot(sid)+' */'
        if text.count(body) == 1:
            line = ' // '+auto_assert_lines.IMAGE+' line '+str(sites[sid])
            text = text.replace(body, body.replace(');\n    return', ');'+line+'\n    return'))
    return text


def annotate(config, path, data):
    if path not in _FIELDS or b'BF_ASSERT(' not in data:
        return data
    try:
        return _annotate(data.decode(), path, lines(config, path)).encode()
    except auto_assert_lines._ERRORS:
        return data


def propose(path, text, sites):
    """Allow only the observed access and the known failed attempts to synthesize its frame."""
    for sid, (method, member, _, _) in _FIELDS[path].items():
        tag = _slot(sid)
        start, end = '/* recon:'+tag+' */ {', '} /* end:'+tag+' */'
        if text.count(start) != 1 or text.count(end) != 1:
            return
        prefix, _, rest = text.partition(start)
        prior, _, suffix = rest.partition(end)
        cls = path.rsplit('/', 1)[1][:-4]
        signature = 'AITemplatePlugIn* object' if sid == _LOOKUP else 'unsigned int portal'
        if not prefix.rstrip().endswith(cls+'::'+method+'('+signature+') const'):
            return
        body = ''.join(source.masked(prior).split())
        wanted = ''.join(_body(sid).split())
        if sid == _LOOKUP:
            valid = {'returnm_workingFiles.find(object)->second;',
                     wanted.replace('BF_ASSERT(it!=m_workingFiles.end());','charbuffer[336];(void)buffer;')}
        else:
            ret = 'returnm_portals->m_'+member+'[portal];'
            valid = {ret, 'charbuffer[320];'+ret, 'if(0){charbuf[320];buf[0]=0;return(float)buf[0];}'+ret}
        if body not in valid | {wanted}:
            return
        text = prefix+start+'\n'+_body(sid)+'\n'+end+suffix
    if _INCLUDE not in text.splitlines():
        if 'Core/Debug.h' in text:
            return
        text = _INCLUDE+'\n'+text
    return _annotate(text, path, sites)


def replay(q, image):
    """One bounded group trial, including the actual production assertion header."""
    unit = getattr(q.view, 'pool_unit', None)
    path = q.plan['units'].get(unit)
    if path not in _FIELDS or q.interrupted or q.replay or auto_schedule.INTERRUPTED.intersection(q.state):
        return
    try:
        # Never roll a measured stream-returning queue back to the older declaration.
        live_pins = {_LIVE, auto_stream_header.STREAM_SHORT}
        pin = q.state['files'].get(_DEBUG)
        if pin in (auto_stream_header.STREAM_LONG, auto_stream_header.STREAM_SHORT):
            live_pins.remove(_LIVE)
        if (auto.paused(q.view) or q.plan['profile']['program_sha256'] != auto_serialization.PROGRAM_SHA
                or q.plan.get('pilot') or q.plan.get('experiments') or list(q.plan['units']) != [unit]
                or pin not in (auto_reconcile._DEBUG, auto_stream_header.STREAM_LONG, *live_pins)):
            return
        tree = q.root/'current'
        data = (tree/path).read_bytes()
        if data.count(b'// BF2_r.exe line ') >= len(_FIELDS[path]) and _INCLUDE.encode() in data:
            return
        items = {i['symbol']: i for i in q.plan['remainder']}
        ids = list(_FIELDS[path])
        if not _FIELDS[path].keys() <= items.keys() or any(
                q.plan['description']['units'][unit]['bodies'][sid] != _slot(sid) or
                build.record_key(image.tables[33][int(sid[3:])]) != sid for sid in ids):
            return
        owner = auto_owners.Owner(q.view, q.state, q.plan, unit, items, q.rows)
        owner.verify()
        debug = (q.view.root/_DEBUG).read_bytes()
        if (sha256(debug).hexdigest() not in live_pins or sha256(data).hexdigest() != q.state['files'][path]
                or file_hash(tree/_DEBUG) != q.state['files'][_DEBUG]):
            return
        code = propose(path, data.decode(), lines(q.view, path))
        if not code or code.encode() == data:
            return
        edits = {path: code.encode(), _DEBUG: debug}
        key = digest(['diagnostic-family', digest(q.plan), owner.dependencies, auto_owners.hashes(edits)])
        if key in q.state.get('type_trials', {}):
            return
        item = items[ids[0]]
        candidate = auto.Candidate(q.view, q.plan, item, q.rows[ids[0]])
    except auto_assert_lines._ERRORS:
        return
    proposal = dict(kind='diagnostic-family', type=path.split('/')[-1][:-4],
                    changes={_DEBUG: debug.decode()}, symbols=ids)
    trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, key, item, proposal, candidate, edits)
    if trial['status'] != 'accepted':
        q.state.setdefault('type_trials', {})[key] = trial
        atomic_json(q.root/'run.json', q.state)
    q.refresh()
    return trial
