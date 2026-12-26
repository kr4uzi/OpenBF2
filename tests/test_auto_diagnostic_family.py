from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_diagnostic_family as family, auto_diagnostics, auto_discover, auto_source_quality


def portal():
    text = '#include "AITemplateCover.h"\n'
    for sid, (method, member, _, _) in family._PORTALS.items():
        tag = family._slot(sid)
        body = '    return m_portals->m_'+member+'[portal];'
        if sid == '33:53136':
            body = '    char buffer[320];\n'+body
        if sid == '33:51561':
            body = '    if (0) { char buf[320]; buf[0] = 0; return (float)buf[0]; }\n'+body
        result = 'float' if member.startswith('xz') else 'const Vec3&'
        text += (result+' AITemplateCover::'+method+'(unsigned int portal) const\n'
                 '/* recon:'+tag+' */ {\n'+body+'\n} /* end:'+tag+' */\n')
    return text


class DiagnosticFamily(unittest.TestCase):
    def test_portals_use_one_real_predicate(self):
        sites = dict(zip(family._PORTALS, [365, 372, 379, 386]))
        code = family.propose(family.COVER, portal(), sites)
        auto_source_quality.marked(code.encode())
        self.assertNotIn('[320]', code)
        self.assertEqual(code.count('BF_ASSERT(m_portals);'), 4)
        self.assertEqual(code.count('Core/Debug.h'), 1)
        for sid, line in sites.items():
            body = family._body(sid).splitlines()[-1]
            self.assertIn(' // BF2_r.exe line '+str(line)+'\n'+body, code)
        self.assertEqual(code, family.propose(family.COVER, code, sites))

    def test_portals_ignore_unknown_edits_and_repeated_slots(self):
        for text in (portal().replace('->m_normals', '->m_centers'), portal()*2,
                     portal().replace('::getPortalNormal', '::other'),
                     portal().replace('buffer[320]', 'buffer[256]')):
            self.assertIsNone(family.propose(family.COVER, text, dict.fromkeys(family._PORTALS, 10)))

    def test_lookup_preserves_iterator_and_removes_padding(self):
        text = '''std::string AITemplatePlugInManager::getWorkingFileAndPath(AITemplatePlugIn* object) const
/* recon:slot_33_24223 */ {
    std::map<AITemplatePlugIn*, std::string>::const_iterator it = m_workingFiles.find(object);
    char buffer[336];
    (void)buffer;
    return it->second;
} /* end:slot_33_24223 */
'''
        new = family.propose(family.MANAGER, text, {family._LOOKUP: 146})
        self.assertNotIn('buffer', new)
        self.assertIn('BF_ASSERT(it != m_workingFiles.end()); // BF2_r.exe line 146', new)
        self.assertEqual(new.count('find(object)'), 1)

    def test_absent_or_conflicting_image_is_not_an_assertion(self):
        with patch.object(family, 'lines', side_effect=ValueError):
            data = b'BF_ASSERT(it);'
            self.assertEqual(family.annotate(None, family.MANAGER, data), data)

    def test_only_unchanged_mapped_files_are_refreshed(self):
        cfg = SimpleNamespace(original_folder=True)
        files = {'a': b'a', 'b': b'changed', 'c': b'other'}
        desc = {'units': {p: dict(kind='source', source=p) for p in 'ab'}}
        with patch.object(auto_diagnostics.auto_assert_lines, 'edits', return_value={'a': b'new'}) as edits:
            result = auto_diagnostics.refresh(cfg, dict(files,b=b'b'), files, desc)
        self.assertEqual(result, dict(files, a=b'new'))
        edits.assert_called_once_with(cfg, {'a': b'a'})
        self.assertEqual(files['a'], b'a')

    def test_group_replay_obeys_trial_limit_and_recovery(self):
        from recon import auto_sibling_replay
        q = SimpleNamespace(state={'snapshot': '1'}, interrupted=False, replay=[], plan={},
                            policy=SimpleNamespace(owners=None), rows={'a': {'state':'exact'}},
                            base={'results': {'a': {'state':'different'}}})
        skip = SimpleNamespace(state={'snapshot':'2'}, interrupted=True)
        with patch.object(family, 'replay', return_value={'status':'accepted'}) as repair, \
             patch.object(auto_sibling_replay, 'replay') as siblings:
            got = auto_discover._family_replays({'a': skip, 'b': q, 'c':q}, None, 1)
        self.assertEqual(got, [dict(unit='b',status='accepted')])
        repair.assert_called_once_with(q, None)
        siblings.assert_not_called()
