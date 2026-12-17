"""A failed compiler attempt stays frozen while a derived draft is measured."""
from hashlib import sha256
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto, auto_discover, auto_iterator, auto_plan
from recon.config import ReconError
from recon.util import atomic_bytes, atomic_json, digest


HEADER = """namespace demo {
class Registry
{
public:
    int size() const;
    void clear();
private:
    std::map<std::string, Entry*, demo::Compare> m_items;
};
}
"""
SOURCE = """namespace demo {
void Registry::clear() {
    for (std::map<std::string, Entry*, demo::Compare>::iterator it = m_items.begin(); it != m_items.end(); ++it)
        delete it->second;
}
int Registry::size() const
/* recon:slot_3_12 */ {
    int count = 0; // auto it
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
        ++count;
    return count;
} /* end:slot_3_12 */
}
"""


class Iterator(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=root)
        self.key = '3:2'
        self.base = auto_plan.folder(self.view())
        self.path = 'src/Demo.cpp'
        self.files = {self.path: SOURCE.encode(), 'src/Demo.h': HEADER.encode()}
        for name, data in self.files.items():
            atomic_bytes(self.base/'baseline'/name, data)
        self.plan = dict(version=3, units={self.key: self.path}, pilot=[],
                         remainder=[dict(prototype='demo::Registry::size() const', symbol='3:12')],
                         files={k: sha256(v).hexdigest() for k, v in self.files.items()})
        self.reason = ("queue build failed 3:2 compiler exit 1\n/checkout/src/Demo.cpp:9: error: "
                       "ISO C++ forbids declaration of `it' with no type")
        self.blocked = dict(status='blocked', plan=digest(self.plan), reason=self.reason)
        atomic_json(self.base/'plan.json', self.plan)
        atomic_json(self.base/'blocked.json', self.blocked)

    def view(self):
        return auto_discover.owner_view(self.config, self.key)

    def test_separate_folder_reuses_markers_and_preserves_failed_inputs_and_pause(self):
        before = {p: p.read_bytes() for p in self.base.rglob('*') if p.is_file()}
        view = self.view()
        plan, replacement = view.iterator_retry
        self.assertEqual(replacement, SOURCE.replace(
            '(auto it', '(std::map<std::string, Entry*, demo::Compare>::const_iterator it').encode())
        self.assertEqual(plan['iterator_retry'], dict(plan=digest(self.plan), failure=digest(self.blocked)))
        self.assertEqual(plan['files'], self.plan['files'] | {self.path: sha256(replacement).hexdigest()})
        folder = auto_plan.folder(view)
        self.assertFalse(folder.exists())
        self.assertEqual(folder.parent, self.base.parent)
        self.assertNotEqual(folder, self.base)
        atomic_json(folder/'plan.json', plan)
        atomic_json(folder/'run.json', {})
        self.assertEqual(auto_plan.folder(self.view()), folder)
        self.assertEqual(before, {p: p.read_bytes() for p in self.base.rglob('*') if p.is_file()})
        self.assertFalse(auto.paused(view))
        (self.base/'pause').touch()
        self.assertTrue(auto.paused(view))

    def test_reject_unrelated_diagnostics_and_ambiguous_declarations(self):
        for raw, header, reason in (
                (SOURCE, HEADER, self.reason.replace(':9:', ':8:')),
                (SOURCE, HEADER, self.reason.replace("`it'", "`other'")),
                (SOURCE.replace('size() const', 'size()'), HEADER, self.reason),
                (SOURCE.replace('int count', 'auto count'), HEADER, self.reason),
                (SOURCE.replace('m_items.begin()', 'm_other.begin()', 1), HEADER, self.reason),
                (SOURCE, HEADER.replace('Registry', 'Different'), self.reason),
                (SOURCE, HEADER.replace('Compare', 'Other'), self.reason)):
            with self.subTest(raw=raw, header=header, reason=reason):
                self.assertIsNone(auto_iterator.adapt(raw, header, self.plan, reason))
        atomic_json(self.base/'blocked.json', dict(self.blocked, reason='ordinary rejection'))
        self.assertEqual(auto_plan.folder(self.view()), self.base)

    def test_refuse_measured_or_modified_original(self):
        atomic_json(self.base/'run.json', {})
        with self.assertRaisesRegex(ReconError, 'changed failed'):
            self.view()
        (self.base/'run.json').unlink()
        (self.base/'baseline'/self.path).write_bytes(b'edited')
        with self.assertRaisesRegex(ReconError, 'changed failed'):
            self.view()

    def test_derivation_cannot_hide_a_stale_or_orphaned_retry(self):
        view = self.view()
        folder = auto_plan.folder(view)
        atomic_json(folder/'plan.json', dict(view.iterator_retry[0], files={}))
        with self.assertRaisesRegex(ReconError, 'changed compiler'):
            self.view()
        atomic_json(folder/'plan.json', view.iterator_retry[0])
        atomic_json(self.base/'blocked.json', dict(self.blocked, reason=self.reason+' modified'))
        with self.assertRaisesRegex(ReconError, 'changed compiler'):
            self.view()
        (self.base/'blocked.json').unlink()
        with self.assertRaisesRegex(ReconError, 'orphaned'):
            self.view()

    def test_trigger_loop_uses_pinned_container_and_method_qualifiers(self):
        path = 'Animation/example.cpp'
        loop = 'for (auto it = trigger->m_children.begin(); it != trigger->m_children.end(); ++it)'
        code = ('void C::clear() { '+loop+' reset(); }\n'
                'int C::size() const { '+loop+' count(); return 1; }\n// '+loop+'\n')
        files = {path: code.encode(), 'example.h': b'container'}
        pins = {k: sha256(v).hexdigest() for k, v in files.items()}
        with patch.dict(auto_iterator._TRIGGER_PINS, {path: pins}):
            expected = code.replace('auto', 'std::vector<Trigger*>::iterator', 1)
            expected = expected.replace('auto', 'std::vector<Trigger*>::const_iterator', 1)
            self.assertEqual(auto_iterator.trigger_iterators(path, files), expected.encode())
            files['example.h'] = b'different container'
            self.assertEqual(auto_iterator.trigger_iterators(path, files), code.encode())

    def test_retry_refuses_symlinks(self):
        path = self.base/'blocked.json'
        original = self.config.root/'external'
        path.rename(original)
        path.symlink_to(original)
        with self.assertRaisesRegex(ReconError, 'linked'):
            self.view()
