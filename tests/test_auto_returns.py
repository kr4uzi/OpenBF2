"""Only trial virtual return hypotheses backed by both original definitions."""
from hashlib import sha256
from types import SimpleNamespace
import unittest

from recon import auto_returns as returns


class VirtualReturn(unittest.TestCase):
    def setUp(self):
        path = self.path = 'src/Game/GameEvents/AnEvent.cpp'
        self.files = {returns.BASE: 'class GameEvent { virtual void executeClient(); };\n'
                      'class PostRemoteEvent : public GameEvent { virtual void executeClient(); };',
                      path[:-4]+'.h': 'class AnEvent : public GameEvent { virtual void executeClient(); };',
                      path: 'void AnEvent::executeClient() /* recon:slot */ { } /* end:slot */'}
        self.item = dict(prototype='dice::hfe::AnEvent::executeClient()', unit='3:1', symbol='3:2', size=10, address=21)
        self.plan = dict(units={'3:1': path}, description=dict(units={'3:1': dict(bodies={'3:2': 'slot'})}))
        self.row = dict(state='different', dependencies={
            '/checkout/'+k: dict(path='/checkout/'+k, sha256=sha256(v.encode()).hexdigest())
            for k, v in self.files.items()})
        self.image = SimpleNamespace(functions={
            f'_ZN4dice3hfe{len(cls)}{cls}13executeClientEv':
            [SimpleNamespace(table=3, index=i, section=1, value=19+i, size=10)]
            for i, cls in enumerate(['GameEvent', 'AnEvent'], 1)},
            section=lambda n: SimpleNamespace(flags=6, address=0),
            bytes=lambda *args: returns.TRUE)

    def proposal(self):
        return returns.propose(self.plan, self.image, self.files, self.row, self.item)

    def test_proposes_whole_family_and_keeps_type_uncertain(self):
        proposal = self.proposal()
        self.assertIn('bool AnEvent::executeClient()', proposal['definition'])
        self.assertIn('{ return true; }', proposal['definition'])
        self.assertEqual(proposal['changes'][returns.BASE].count('virtual bool executeClient'), 2)
        self.assertTrue(proposal['unresolved'])
        self.assertIn('void AnEvent', self.files[self.path])

    def test_rejects_unrelated_or_stale_declarations_and_nonempty_body(self):
        original = self.files[self.path]
        self.files[self.path] = original.replace('{ }', '{ f(); }')
        self.assertIsNone(self.proposal())
        self.files[self.path] = original
        self.files[returns.BASE] += ' '
        self.assertIsNone(self.proposal())

    def test_rejects_missing_base_wrong_bytes_or_wrong_identity(self):
        self.item['address'] += 1
        self.assertIsNone(self.proposal())
        self.item['address'] -= 1
        self.image.bytes = lambda *args: bytes(10)
        self.assertIsNone(self.proposal())
        self.image.bytes = lambda *args: returns.TRUE
        self.image.functions.pop('_ZN4dice3hfe9GameEvent13executeClientEv')
        self.assertIsNone(self.proposal())

    def test_false_override_requires_matching_definition_and_ready_source(self):
        self.item['size'] = len(returns.FALSE)
        self.image.functions['_ZN4dice3hfe7AnEvent13executeClientEv'][0].size = len(returns.FALSE)
        self.image.bytes = lambda _, address, size: returns.TRUE if address == 20 else returns.FALSE
        self.assertIn('{ return false; }', self.proposal()['definition'])
        plan = dict(remainder=[self.item])
        self.assertTrue(returns.pending(plan, {'3:2': self.row}))
        self.assertFalse(returns.pending(plan, {'3:2': dict(state='exact')}))
        self.image.bytes = lambda *args: returns.FALSE
        self.assertIsNone(self.proposal())

    def test_intermediate_requires_pinned_declaration_and_constant(self):
        path = self.path.replace('.cpp', '.h')
        parent = path.replace('AnEvent', 'ParentEvent')
        self.files[parent] = self.files[path].replace('AnEvent', 'ParentEvent')
        self.files[path] = self.files[path].replace('public GameEvent', 'public ParentEvent')
        for name in (path, parent):
            key = '/checkout/'+name
            self.row['dependencies'][key] = dict(path=key, sha256=sha256(self.files[name].encode()).hexdigest())
        self.assertIsNone(self.proposal())
        self.image.functions['_ZN4dice3hfe11ParentEvent13executeClientEv'] = [
            SimpleNamespace(table=3, index=3, section=1, value=22, size=10)]
        self.assertIn('virtual bool executeClient', self.proposal()['changes'][parent])
        self.files[parent] += ' '
        self.assertIsNone(self.proposal())
