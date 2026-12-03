"""[CHOSEN, not recovered] Verify selection boundaries without original images."""
import unittest
from unittest.mock import patch
import physics_arithmetic as inventory


class SelectionTests(unittest.TestCase):
    def test_instruction_families_and_single_operation(self):
        result = inventory.counts("fadd fadds faddl faddp fisubl fsubrp fdivrs fmull fsqrt fpatan fsin fcos frndint fistpl fistpll cvttss2si cvtsi2ssl cvtsd2ss fsts fcom movss addss".split())
        self.assertEqual(list(result.values()), [8, 5, 2, 3])
        self.assertEqual(sum(inventory.counts(["fsubs"]).values()), 1)

    def test_elf_ranges_and_zero_count_are_retained(self):
        symbols = "00001000 g F .text 00000004 body\n00001004 g F .text 00000002 next\n"
        asm = "00001000 <body>:\n 1000: d8 c1 fadd %st(1), %st\n 1002: d9 18 fstps (%eax)\n00001004 <next>:\n 1004: d9 18 fstps (%eax)\n"
        ledger = [dict(image="bf2", address=f"0x{address:x}", symbol=name,
                       file="Code/BF2/Physics/PhysicsNode.cpp")
                  for address, name in [(0x1000,"body"),(0x1004,"next")]]
        with patch.object(inventory.subprocess,"check_output",side_effect=[symbols,asm]):
            result = inventory.inventory("unused",ledger)
        self.assertEqual([row["candidate"] for row in result], [1,0])
        self.assertEqual([row["size"] for row in result], [4,2])
        self.assertEqual(result[0]["x87_arithmetic"],1)

    def test_missing_elf_symbol_does_not_borrow_ledger_size(self):
        ledger = [dict(image="bf2",address="0x1000",symbol="missing",size="99",
                       file="Code/BF2/Physics/PhysicsNode.cpp")]
        with patch.object(inventory.subprocess,"check_output",side_effect=["",""]):
            with self.assertRaisesRegex(ValueError,"ELF function size"):
                inventory.inventory("unused",ledger)

    def test_movement_scope_excludes_weapon_and_visual_namesakes(self):
        self.assertTrue(inventory.in_scope("Code/BF2/Physics/GeomUtil.cpp"))
        self.assertTrue(inventory.in_scope("Code/BF2/Game/Objects/Game/Engine.cpp"))
        self.assertTrue(inventory.in_scope("Code/BF2/Game/Objects/Game/GrapplingHookRope.cpp"))
        self.assertTrue(inventory.in_scope("Code/BF2/Game/Objects/TemplateLeaves.h"))
        self.assertTrue(inventory.in_scope("Code/BF2/Game/Objects/Base/SimpleObjectTemplate.cpp"))
        self.assertFalse(inventory.in_scope("Code/BF2/Game/Objects/Fx/WheelEffectBundle.cpp"))
        self.assertFalse(inventory.in_scope("Code/BF2/Game/Objects/Weapons/RecoilComponents/SoldierBasedRecoilComp.cpp"))

    def test_parameter_namespaces_do_not_change_movement_priority(self):
        self.assertEqual(inventory.priority("dice::hfe::world::PhysicsNode::addRotationalSpeed(dice::hfe::Vec3 const&)",
                                            "Code/BF2/Physics/PhysicsNode.cpp"),2)


if __name__ == "__main__":
    unittest.main()
