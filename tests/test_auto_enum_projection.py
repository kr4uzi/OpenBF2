"""Only reviewed world enum drafts may share an IA-32 declaration."""
from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import auto_enum_projection as enums, auto_fragments, comparison, header_drafts


WEAPON = 'Game/Objects/IWeaponObject.h'
TEMPLATE = 'Game/Objects/FireCompTemplate.h'
PROJECTILE = 'Game/Objects/Projectiles/GenericProjectile.h'
SOURCE = 'src/Game/Test.cpp'
FIRE = 'src/Game/Enums/FireRate.h'
TARGET = 'src/Game/Enums/TargetType.h'


def world(code):
    return b'namespace dice { namespace hfe { namespace world {\n'+code+b'\n} } }\n'


def draft(name, code, guard):
    return (b'#ifndef '+guard+b'\n#define '+guard+b'\n'
            +world(b'enum '+name+b' {};\n'+code)+b'#endif\n')


class Project(unittest.TestCase):
    def setUp(self):
        self.values = {
            'src/'+WEAPON: draft(b'FireRate', b'struct Item { FireRate rate; };', b'ITEM_H'),
            'src/'+TEMPLATE: draft(b'FireRate', b'class Template;', b'TEMPLATE_H'),
            'src/'+PROJECTILE: draft(b'TargetType', b'class Projectile;', b'PROJECTILE_H'),
            'src/Game/Test.h': world(b'class Test {\nvirtual TargetType getTargetType() const;\n'
                                     b'virtual void setRate(FireRate rate);\n};'),
            SOURCE: world(b'void Test::setRate(FireRate rate)\n/* recon:slot_1_1 */ {} /* end:slot_1_1 */'),
        }
        self.cache = {}
        for key in (WEAPON, TEMPLATE, PROJECTILE):
            data = self.values['src/'+key]
            name = 'TargetType' if key == PROJECTILE else 'FireRate'
            self.cache[key] = (data, [dict(kind='opaque-enum', name=name)], [])
            self.enterContext(patch.dict(enums._SITES, {key: (sha256(data).hexdigest(), (name,))}))

    def test_shared_type_retains_typed_arguments_fields_and_size_checks(self):
        original = self.values.copy()
        with self.assertRaisesRegex(ValueError, 'unresolved opaque enum use FireRate'):
            header_drafts.check_discovery(self.values, self.cache)
        result = enums.project(self.values, self.cache)
        self.assertEqual(self.values, original)
        self.assertEqual(result[SOURCE], original[SOURCE])
        self.assertEqual(set(result)-set(original), {FIRE, TARGET})
        self.assertEqual(b''.join(result.values()).count(b'enum FireRate {};'), 1)
        self.assertIn(b'FireRate rate;', result['src/'+WEAPON])
        for key in (WEAPON, TEMPLATE):
            self.assertIn(b'#include "../Enums/FireRate.h"\n', result['src/'+key])
        self.assertIn(b'#include "../../Enums/TargetType.h"\n', result['src/'+PROJECTILE])
        for target, name in [(FIRE, b'FireRate'), (TARGET, b'TargetType')]:
            self.assertIn(b'// The original enumerators are unknown.', result[target])
            self.assertIn(b'enum '+name+b' {};', result[target])
            self.assertIn(b'[(sizeof('+name+b') == 4) ? 1 : -1]', result[target])
            comparison.style(result[target].decode(), header=True)
        self.assertEqual(result, enums.project(original, self.cache))
        header_drafts.check_discovery(result, self.cache)

    def test_only_signatures_may_use_the_type_in_implementations(self):
        self.values[SOURCE] = world(b'TargetType Test::getTargetType() const { return target; }')
        self.assertEqual(enums.project(self.values, self.cache)[SOURCE], self.values[SOURCE])
        for use in [world(b'void Test::setRate(FireRate) { setRate(static_cast<FireRate>(2)); }'),
                    world(b'TargetType Test::getTargetType() const { return (TargetType)0; }'),
                    world(b'FireRate x;'), b'void Test::setRate(FireRate) {}']:
            with self.subTest(use=use), self.assertRaises(ValueError):
                enums.project(self.values | {SOURCE: use}, self.cache)

    def test_two_sites_share_fire_state_while_retaining_other_types(self):
        for key in ('Game/Objects/Weapons/FireComponents/FireComp.h', 'Game/Objects/Weapons/GenericFireArm.h'):
            names = enums._SITES[key][1]
            text = world(b'\n'.join(b'enum '+n.encode()+b' {};' for n in names))
            self.values['src/'+key] = text
            self.cache[key] = text, [dict(kind='opaque-enum', name=n) for n in names], []
            self.enterContext(patch.dict(enums._SITES, {key: (sha256(text).hexdigest(), names)}))
        result = enums.project(self.values, self.cache)
        for name in (b'FireState', b'ReloadState', b'AlternateDisplayMode'):
            self.assertEqual(b''.join(result.values()).count(b'enum '+name+b' {};'), 1)
        self.assertEqual(b''.join(result.values()).count(b'/Enums/FireState.h"'), 2)

    def test_isolated_method_retry_excludes_entire_unsupported_bodies(self):
        path = 'Game/Test.cpp'
        raw = world(b'void Test::setRate(FireRate rate) { apply(rate); }\n'
                    b'void Test::reset() { setRate(static_cast<FireRate>(1)); }')
        selected = {'1:1': 'dice::hfe::world::Test::setRate(dice::hfe::world::FireRate)',
                    '1:2': 'dice::hfe::world::Test::reset()'}
        marked, slots, _, spans = auto_fragments.extract(path, raw, selected)
        rejected = enums.rejected_methods(path, marked, spans)
        self.assertEqual(rejected, {'1:2': 'unreviewed enum use in src/Game/Test.cpp'})
        self.assertEqual(enums.rejected_methods('src/'+path, marked, spans), rejected)
        retry, kept, _, _ = auto_fragments.extract(path, raw, {k: v for k, v in selected.items() if k not in rejected})
        self.assertEqual(kept.keys(), slots.keys()-rejected.keys())
        self.assertIn('apply(rate);', retry)
        self.assertNotIn('reset()', retry)
        with self.assertRaisesRegex(ValueError, 'invalid enum method span'):
            enums.rejected_methods(path, marked, {'1:2': spans['1:1']})

    def test_unreviewed_header_uses_or_duplicate_declarations_fail(self):
        for use in [world(b'enum FireRate {};'), world(b'class C {\nTargetType value;\n};'),
                    b'namespace other { enum TargetType {}; }']:
            with self.subTest(use=use), self.assertRaises(ValueError):
                enums.project(self.values | {'src/Other.h': use}, self.cache)
        for key in [FIRE, TARGET.lower()]:
            with self.subTest(key=key), self.assertRaises(ValueError):
                enums.project(self.values | {key: b''}, self.cache)

    def test_changed_inputs_missing_or_incorrect_edit_metadata_fail(self):
        data, edits, _ = self.cache[WEAPON]
        changed = data.replace(b'FireRate rate;', b'FireRate rate2;')
        with self.assertRaises(ValueError):
            enums.project(self.values | {'src/'+WEAPON: changed}, self.cache | {WEAPON: (changed, edits, [])})
        for item in [None, (changed, edits, []), (data, [], []), (data, edits, ['unsafe'])]:
            with self.subTest(item=item), self.assertRaises(ValueError):
                enums.project(self.values, self.cache | {WEAPON: item})

    def test_pins_do_not_override_namespace_checks(self):
        data, edits, _ = self.cache[WEAPON]
        changed = data.replace(b'namespace world', b'namespace hud')
        with patch.dict(enums._SITES, {WEAPON: (sha256(changed).hexdigest(), ('FireRate',))}):
            with self.assertRaisesRegex(ValueError, 'ambiguous enum'):
                enums.project(self.values | {'src/'+WEAPON: changed}, self.cache | {WEAPON: (changed, edits, [])})

    def test_unrelated_opaque_checks_still_apply(self):
        other = draft(b'Unknown', b'Unknown value;', b'OTHER_H')
        self.values['src/Other.h'] = other
        self.cache['Other.h'] = (other, [dict(kind='opaque-enum', name='Unknown')], [])
        with self.assertRaisesRegex(ValueError, 'unresolved opaque enum use Unknown'):
            enums.project(self.values, self.cache)
