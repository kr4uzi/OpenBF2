"""Layout inference must be rejected when independent i386 evidence disagrees."""

import unittest

from constructor_layouts import augment, derive, representation
from constructor_stores import parse_listing


def field(name, typ, offset=None, array=""):
    return dict(name=name, type=typ, offset=offset, array=array)


class AccessorImage:
    def instructions(self, address):
        return parse_listing("100: movl 0x4(%esp), %eax\n104: movl 0x10(%eax), %eax\n108: retl")


class ConstructorLayoutTest(unittest.TestCase):
    def test_camera_presentation_block_includes_the_owned_vector(self):
        cls = "dice::hfe::world::Camera"
        fields = [field("_words2B4", "unsigned int", 0x2b4, "[3]"),
                  field("_byte2C0", "bool", 0x2c0),
                  field("m_speedShakeTime", "float", 0x2c4),
                  field("m_speedShakeRoll", "float", 0x2c8),
                  field("m_unresolved2CC", "int", 0x2cc),
                  field("m_closeVehicles", "std::vector<IObject*>", 0x2d0),
                  field("_vector2DC", "std::vector<unsigned int>", 0x2dc),
                  field("_words2E8", "unsigned int", 0x2e8, "[2]"),
                  field("_word2F0", "unsigned int", 0x2f0),
                  field("m_updateCameraRecoil", "bool", 0x2f4)]
        class Image:
            def instructions(self, address):
                offset = 0x2dc if address == 0x81dfc00 else 0x2f4
                mnemonic = "movl" if address == 0x81dfc00 else "movzbl"
                return parse_listing(f"100: movl 0x4(%esp), %eax\n104: {mnemonic} 0x{offset:x}(%eax), %eax\n108: retl")
        mapped, reports = augment({cls: fields}, Image())
        self.assertEqual([f["offset"] for f in mapped[cls]], [f["offset"] for f in fields])
        self.assertTrue(reports[cls].startswith("validated"))
        broken = [dict(f, type="unsigned char", array="[16]")
                  if f["name"] == "_vector2DC" else f for f in fields]
        mapped, reports = augment({cls: broken}, Image())
        self.assertTrue(all(f["offset"] is None for f in mapped[cls]))
        self.assertIn("disagrees", reports[cls])

    def test_vehicle_input_tail_has_two_bytes_and_a_complete_input_record(self):
        cls = "dice::hfe::world::PlayerControlObject"
        fields = [field("m_isDucking", "bool", 0x290), field("m_unresolved291", "unsigned char", 0x291),
                  field("m_ammoStatus", "int", 0x294), field("m_driveWheelFirst", "WeakPtr<Thing>", 0x298),
                  field("m_driveWheelSecond", "WeakPtr<Thing>", 0x29c), field("m_unmannedInputTick", "unsigned int", 0x2a0),
                  field("m_unmannedInput", "io::PlayerInput", 0x2a4), field("m_giveUnmannedInput", "bool", 0x3b8),
                  field("_byte3B9", "bool", 0x3b9), field("m_firstGhost", "bool", 0x3ba), field("_pad3BB", "char", 0x3bb)]
        class Image:
            def name(self, address, mangled=False):
                return ""
            def instructions(self, address):
                if address == 0x8181210:
                    return parse_listing("100: movl 0x4(%esp), %eax\n104: movzbl 0x290(%eax), %eax\n108: retl")
                return parse_listing("100: movl 0x4(%esp), %eax\n104: movb %dl, 0x3b8(%eax)\n108: retl")
        mapped, reports = augment({cls: fields}, Image())
        self.assertEqual([f["offset"] for f in mapped[cls]], [f["offset"] for f in fields])
        self.assertTrue(reports[cls].startswith("validated"))
        broken = [dict(f, type="float") if f["name"] == "m_isDucking" else f for f in fields]
        mapped, reports = augment({cls: broken}, Image())
        self.assertTrue(all(f["offset"] is None for f in mapped[cls]))
        self.assertIn("disagrees", reports[cls])

    def test_thrown_layout_requires_the_separate_reload_tick(self):
        cls = "dice::hfe::world::ThrownFireComp"
        fields = [field("m_refCount", "int", 0x128), field("m_fireStrength", "float", 0x12c),
                  field("m_pullbackStartedAtTick", "unsigned int", 0x130),
                  field("m_launchDelayStartedAtTick", "unsigned int", 0x134),
                  field("m_reloadStartedAtTick", "unsigned int", 0x138),
                  field("m_requestingFire", "bool", 0x13c), field("m_reloading", "bool", 0x13d),
                  field("m_thrownProjectileOrigin", "Mat4", 0x140),
                  field("m_fireCompleteAtTick", "unsigned int", 0x180),
                  field("m_pendingFireStop", "bool", 0x184), field("m_thrownTemplate", "Thing*", 0x188)]
        class Image:
            def name(self, address, mangled=False):
                return ""
            def instructions(self, address):
                return parse_listing("100: movl 0x4(%esp), %eax\n104: movl $7, 0x138(%eax)\n108: movb $1, 0x13d(%eax)\n10c: retl")
        mapped, reports = augment({cls: fields}, Image())
        self.assertEqual([f["offset"] for f in mapped[cls]], [f["offset"] for f in fields])
        self.assertTrue(reports[cls].startswith("validated"))
        mapped, reports = augment({cls: fields[:4] + fields[5:]}, Image())
        self.assertTrue(all(f["offset"] is None for f in mapped[cls]))
        self.assertIn("disagrees", reports[cls])

    def test_ragdoll_registry_follows_an_untouched_word(self):
        fields = [field("criteria", "float", 0x7c), field("unaccessed", "unsigned int", 0x80),
                  field("instances", "std::map<Thing*, bool>", 0x84),
                  field("indexes", "int", 0x90, "[128]")]
        self.assertIsNotNone(derive(fields, 0x7c, 0x290)[0])
        self.assertIsNone(derive(fields[:1] + fields[2:], 0x7c, 0x290)[0])

    def test_i386_alignment_and_stl_widths(self):
        fields = [field("flag", "bool", 8), field("text", "std::string"),
                  field("value", "float", 16), field("items", "std::vector<float>")]
        derived, _ = derive(fields, 8, 32, [(0x100, "value", 4)], AccessorImage())
        self.assertEqual([f["offset"] for f in derived], [8, 12, 16, 20])
        self.assertEqual(representation("std::map<int, Thing*>"), (12, 4))
        self.assertEqual(representation("Thing*", "[5]"), (20, 4))
        self.assertEqual(representation("const std::vector<Thing>&"), (4, 4))
        self.assertEqual(representation("std::vector<bool>"), (20, 4))

    def test_disagreement_rejects_whole_block(self):
        for fields, start, extent in (([field("x", "int", 12)], 8, 12),
                                     ([field("x", "Unknown")], 8, 12),
                                     ([field("x", "int")], 8, 16)):
            self.assertIsNone(derive(fields, start, extent)[0])

    def test_accessor_disagreement_rejects_augmented_offsets(self):
        derived, why = derive([field("x", "int")], 8, 12, [(0x100, "x", 4)], AccessorImage())
        self.assertIsNone(derived)
        self.assertIn("accessor", why)

    def test_record_accessor_requires_the_explicit_enclosing_offset(self):
        fields = [field("value", "int")]
        mapped, _ = derive(fields, 0, 4, [(0x100, "value", 4, 0x10)], AccessorImage())
        self.assertEqual(mapped[0]["offset"], 0)
        for adjustment in (0, 0xc, 0x14):
            mapped, why = derive(fields, 0, 4, [(0x100, "value", 4, adjustment)], AccessorImage())
            self.assertIsNone(mapped)
            self.assertIn("accessor", why)

    def test_a_byte_bitfield_precedes_an_independent_bool_byte(self):
        fields = [dict(field("sleep", "unsigned char", 0x9c), bit_width=1),
                  field("transparent", "bool", 0x9d), field("pad", "unsigned char", array="[2]")]
        derived, _ = derive(fields, 0x9c, 0xa0)
        self.assertEqual([f["offset"] for f in derived], [0x9c, 0x9d, 0x9e])
        fields[1] = dict(field("other", "unsigned char"), bit_width=2)
        self.assertIsNone(derive(fields, 0x9c, 0xa0)[0])


if __name__ == "__main__":
    unittest.main()
