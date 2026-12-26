"""Whole virtual families are proposals. Existing body slots and bindings stay fixed."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from recon import auto_owner_slice as group, auto_reconcile as rec, auto_slots
from recon.config import ReconError
from test_auto_id_linkage import EXTERN, HEADER, image


CPP = 'src/Game/Maker.cpp'
H = 'src/Game/Maker.h'
IDS = 'src/Core/Ids.h'
SOURCE = '''#include "Maker.h"
#include "../Core/Ids.h"
namespace ns {
Maker::~Maker() {}
Product* Maker::make() { return new Product(this); }
int Maker::id() const { return dice::hfe::world::CID_A; }
int Maker::pending() { return 7; }
}
'''
DECL = b'''#ifndef MAKER_H
#define MAKER_H
#include "Base.h"
namespace ns {
class Product;
class Maker {
public:
    virtual ~Maker();
    virtual Product* make();
    virtual int id() const;
    int pending();
};
class Product {
public:
    Product(Maker*);
};
}
#endif
'''


class Family(unittest.TestCase):
    def setUp(self):
        text, _, rejected = auto_slots.map_slots(SOURCE, {'3:1': 'ns::Maker::pending()'})
        self.assertFalse(rejected)
        self.files = {CPP: text.encode(), H: DECL, IDS: HEADER, 'src/Game/Base.h': b''}
        self.owner = SimpleNamespace(path=CPP, rows={'3:1': dict(facts=['binding 3:1', 'checks function 3:5'])})
        self.names = {2: '_ZN2ns5MakerD0Ev', 3: '_ZN2ns5MakerD1Ev',
                      4: '_ZN2ns5Maker4makeEv', 5: '_ZNK2ns5Maker2idEv'}

    def proposals(self, *, changes=None):
        report = dict(checks=[dict(check='functions', state='different', name=n,
                                   reason='symbol binding differs') for n in self.names.values()],
                      weak_symbols=[dict(state='different', symbol=dict(table=3, index=i, name=n))
                                    for i, n in self.names.items()])
        missing = ['3:'+str(i) for i in self.names]
        return list(group.alternatives(self.owner, image(), changes or self.files, self.files,
                                       self.files.keys(), report, missing))

    def test_complete_family_first_then_deferred_definition_with_slots_unchanged(self):
        original = self.files.copy()
        full, fallback = self.proposals()
        self.assertEqual([full['kind'], fallback['kind']], ['inline-family', 'weak-members'])
        for option in (full, fallback):
            cpp = option['changes'][CPP]
            self.assertEqual(cpp.count(b'\n'), original[CPP].count(b'\n'))
            self.assertIn(b'/* recon:slot_3_1 */ { return 7; }', cpp)
            self.assertNotIn(b'Maker::~Maker', cpp)
            self.assertNotIn(b'Maker::make', cpp)
            self.assertNotIn(b'Maker::id', cpp)
            header = option['changes'][H]
            self.assertIn(b'#include "../Core/Ids.h"', header)
            self.assertEqual(header.count(b'virtual ~Maker() {}'), 1)
            self.assertIn(b'int id() const { return dice::hfe::world::CID_A; }', header)
        header = full['changes'][H]
        factory = b'inline Product* Maker::make() { return new Product(this); }'
        self.assertIn(b'namespace ns {\n'+factory, header)
        self.assertLess(header.index(b'Product(Maker*);'), header.index(factory))
        self.assertLess(header.index(factory), header.index(b'#endif'))
        self.assertIn(b'#include "../Core/Ids.h"', header)
        self.assertEqual(full['changes'][IDS], EXTERN)
        self.assertNotIn(IDS, fallback['changes'])
        self.assertNotIn(b'new Product', fallback['changes'][H])
        self.assertIn('Deferred definitions 3:4.', fallback['reason'])
        self.assertEqual(self.files, original)

    def test_destructor_requires_both_variants_and_one_empty_unmarked_body(self):
        for index in (2, 3):
            with self.subTest(index=index), patch.dict(self.names):
                self.names.pop(index)
                self.names[6] = '_ZN2ns5MakerD2Ev'
                self.assertEqual(self.proposals(), [])
        for body in (b'{ release(); }', b'/* recon:slot_3_2 */ {}', b'{}\nMaker::~Maker() {}'):
            with self.subTest(body=body), patch.dict(self.files, {CPP: self.files[CPP].replace(b'{}', body)}):
                self.assertEqual(self.proposals(), [])

    def test_marked_factory_bound_member_and_borrowed_header_never_move(self):
        changes = {CPP: self.files[CPP]}
        self.assertEqual(self.proposals(changes=changes), [])
        with patch.dict(self.files, {CPP: self.files[CPP].replace(b'make()', b'make() /* recon:slot_3_4 */')}):
            self.assertEqual(self.proposals(), [])
        self.owner.rows['3:1']['facts'].append('binding 3:2')
        self.assertEqual(self.proposals(), [])

    def test_unsafe_factory_only_allows_fallback(self):
        for new in (b'new Other(this)', b'new Product(0)'):
            with self.subTest(new=new), patch.dict(self.files, {CPP: self.files[CPP].replace(b'new Product(this)', new)}):
                fallback, = self.proposals()
                self.assertEqual(fallback['kind'], 'weak-members')
                self.assertNotIn(b'Maker::make', fallback['changes'][H])

    def test_factory_never_appended_across_conditional_guards(self):
        self.files[H] = DECL.replace(b'#endif', b'#ifdef EXTRA\n#endif\n#endif')
        self.assertNotIn('inline-family', [row['kind'] for row in self.proposals()])


class Replay(unittest.TestCase):
    def test_queued_identifier_requires_pinned_matching_image_to_reuse_extern(self):
        data = image().data
        config = Mock()
        config.original.return_value.read_bytes.return_value = data
        queued = {CPP: SOURCE.encode(), IDS: HEADER}
        live = {IDS: EXTERN}
        self.addCleanup(rec._linked_image.cache_clear)
        with (patch.dict(rec.stream_tree.PINS, {rec.stream_tree.IDS: sha256(HEADER).hexdigest()}),
              patch.object(rec.serial, 'PROGRAM_SHA', sha256(data).hexdigest())):
            files = queued.copy()
            rec._ids(files, live, config)
            config.original.assert_called_once_with('bf2-linux-ia32')
            self.assertIn(b'extern const unsigned int CID_A;', files[IDS])
            self.assertNotIn(b'IID_B', files[IDS])
            config.original.return_value.read_bytes.return_value = image(value=18).data
            for source in (config, None):
                with self.assertRaisesRegex(ReconError, 'incompatible identifier registry'):
                    rec._ids(queued.copy(), live, source)

    def test_unused_registry_keeps_checked_linkage_and_does_not_import_private_constants(self):
        data = image().data
        config = Mock()
        config.original.return_value.read_bytes.return_value = data
        small = EXTERN.replace(b'  const unsigned int IID_B = 0x21;\n', b'')
        live = {IDS: small}
        source = b'#include "../Core/Ids.h"\n// IID_B\nconst char* name = "CID_A";\n'
        queued = {CPP: source, IDS: HEADER}
        self.addCleanup(rec._linked_image.cache_clear)
        with (patch.dict(rec.stream_tree.PINS, {rec.stream_tree.IDS: sha256(HEADER).hexdigest()}),
              patch.object(rec.serial, 'PROGRAM_SHA', sha256(data).hexdigest())):
            files, _, overlay = rec.prepare(CPP, queued, live, dedicated=True, config=config)
            self.assertEqual(overlay, dict(reused=[IDS], changes={}, conflicts={}))
            self.assertEqual(files[IDS], small)
            self.assertEqual(queued[IDS], HEADER)
            for view in (None, config):
                config.original.return_value.read_bytes.return_value = image(value=18).data
                with self.assertRaisesRegex(ReconError, 'incompatible identifier registry'):
                    rec._ids(queued.copy(), live, view)

    def test_transitive_use_still_requires_the_referenced_constant(self):
        data = image().data
        config = Mock()
        config.original.return_value.read_bytes.return_value = data
        small = EXTERN.replace(b'  const unsigned int IID_B = 0x21;\n', b'')
        queued = {CPP: b'#include "Maker.h"\n', IDS: HEADER, H: b'int flag = dice::hfe::world::IID_B;'}
        self.addCleanup(rec._linked_image.cache_clear)
        with (patch.dict(rec.stream_tree.PINS, {rec.stream_tree.IDS: sha256(HEADER).hexdigest()}),
              patch.object(rec.serial, 'PROGRAM_SHA', sha256(data).hexdigest())):
            rec._ids(queued, {IDS: small}, config)
            self.assertIn(b'IID_B = 0x21;', queued[IDS])
            self.assertNotIn(b'CID_A', queued[IDS])
