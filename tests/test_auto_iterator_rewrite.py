"""Move only loop-local vector declarations within their own scopes."""
import unittest
from recon.auto_transform import variants


class IteratorTests(unittest.TestCase):
    body = b'''{
    if (!group)
        return;
    for (std::vector<Node>::iterator p = group->nodes.begin();
         p != group->nodes.end(); ++p)
    {
        for (std::vector<Value*>::iterator v = p->values.begin(); v != p->values.end(); ++v)
            (*v)->visit(); // preserve
    }
}'''

    def split(self, body):
        return [v.body for v in variants(body) if v.family == 'vector-iterator']

    def test_move_nested_iterators_within_each_block(self):
        changed, = self.split(self.body)
        self.assertIn(b'iterator p; for (p = group->nodes.begin()', changed)
        self.assertIn(b'iterator v; for (v = p->values.begin()', changed)
        self.assertIn(b'// preserve', changed)
        self.assertEqual(changed.count(b'\n'), self.body.count(b'\n'))
        self.assertFalse(self.split(changed))

    def test_avoid_lifetime_changes_and_hidden_control_flow(self):
        for old, new in ((b'if (!group)', b'int p; if (!group)'),
                         (b'return;', b'if (ok)'),
                         (b'return;', b'BF_ASSERT(ok);'),
                         (b'(*v)->visit();', b'(*v)->visit(); use(v);'),
                         (b'group->nodes.end', b'other->nodes.end'),
                         (b'iterator p', b'iterator /* note */ p'),
                         (b'group->nodes.begin', b'p->nodes.begin')):
            with self.subTest(new=new):
                self.assertFalse(self.split(self.body.replace(old, new)))

    def test_unknown_iterator_and_standalone_comment(self):
        self.assertFalse(self.split(self.body.replace(b'std::vector', b'Bag')))
        self.assertFalse(self.split(b'{ /* for (std::vector<Node>::iterator p = a.begin(); p != a.end(); ++p) */ }'))
