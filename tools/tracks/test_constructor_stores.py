"""Hand-read x86 fixtures; no game image is executed or required."""

import unittest

from constructor_stores import extract, parse_listing, constructor


class FixtureImage:
    by_address = {0x200: [{"name": "_ZN4LeafC1Ev"}]}

    def constant(self, address, width):
        return {(0x88844b8, 4): 0x42c80000, (0x900, 16): 0x123456789abcdef}.get((address, width))

    def name(self, address):
        return {0x200: "Leaf::Leaf()"}.get(address, "")

    def instructions(self, address):
        return parse_listing({
            0x100: """
100: movl 0x4(%esp), %ebx
104: leal 0x20(%ebx), %eax
108: movl %eax, (%esp)
10c: calll 0x200 <Leaf>
111: retl
""",
            0x200: """
200: movl 0x4(%esp), %eax
204: movl $0x3f800000, (%eax)
20a: movb $0x0, 0x4(%eax)
20e: retl
"""}[address])


class ConstructorStoresTest(unittest.TestCase):
    def test_sib_no_index_alignment_instruction_preserves_receiver(self):
        events = self.stores("100: movl 0x4(%esp), %esi\n104: leal (%esi,%eiz), %esi\n108: movl $7, 0x20(%esi,%eiz)\n10c: retl")
        self.assertEqual(events[0]["kind"], "store")
        self.assertEqual(events[0]["offset"], 0x20)
        self.assertFalse(events[0]["indexed"])
        events = self.stores("100: movl 0x4(%esp), %esi\n104: leal (%esi,%eax), %esi\n108: movl $7, 0x20(%esi)\n10c: retl")
        self.assertEqual(events[0]["kind"], "unattributed store")

    def test_exchange_instructions_kill_both_register_values(self):
        for mnemonic in ("xchgl", "xaddl", "cmpxchgl"):
            events = self.stores("""
100: movl 0x4(%esp), %eax
104: movl 0x8(%esp), %ebx
108: MNEMONIC %eax, %ebx
10c: movl $1, 0x8(%eax)
110: movl $2, 0x8(%ebx)
114: retl
""".replace("MNEMONIC", mnemonic))
            self.assertTrue(all(e["kind"] == "unattributed store" for e in events))

    def test_integer_x87_store_has_its_full_eight_byte_extent(self):
        events = self.stores("100: movl 0x4(%esp), %eax\n104: fildll 0x900\n108: fistpll 0x10(%eax)\n10c: retl")
        self.assertEqual(events[0]["width"], 8)
        self.assertIsNone(events[0]["value"])

    def test_constant_call_argument_and_leaf_forwarding(self):
        calls = self.stores("""
100: subl $0x10, %esp
104: movl 0x14(%esp), %eax
108: movl %eax, (%esp)
10c: movl $0x3f000000, 0x4(%esp)
110: calll 0x200 <setDelay>
114: retl
""")
        self.assertEqual(calls[0]["argument_word"], 0x3f000000)
        insns = parse_listing("""
200: movl 0x4(%esp), %eax
204: flds 0x8(%esp)
208: fsts 0x20(%eax)
20c: fmuls 0x900
210: fstps 0x24(%eax)
214: retl
""")
        events = extract(insns, argument_word=calls[0]["argument_word"])
        self.assertEqual(events[0]["value"], 0x3f000000)
        self.assertIsNone(events[1]["value"])

    def test_accessor_reads_use_the_receiver_provenance(self):
        insns = parse_listing("""
100: movl 0x4(%esp), %eax
104: movl 0x8(%esp), %edx
108: movl 0x14(%edx), %ecx
10c: flds 0x20(%eax)
110: retl
""")
        self.assertEqual(extract(insns), [])
        reads = extract(insns, include_reads=True)
        self.assertEqual([(e["kind"], e["offset"], e["width"]) for e in reads],
                         [("load", 0x20, 4)])

    def test_indexed_accessor_identifies_an_array_base_without_an_element(self):
        reads = extract(parse_listing("""
100: movl 0x4(%esp), %eax
104: movl 0x8(%esp), %edx
108: movl 0x90(%eax,%edx,4), %eax
10c: retl
"""), include_reads=True)
        self.assertEqual([(e["offset"], e["width"], e["indexed"], e["value"]) for e in reads],
                         [(0x90, 4, True, None)])

    def stores(self, text):
        return extract(parse_listing(text), FixtureImage())

    def test_vector_literal_and_unknown_upper_lanes(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: movaps 0x900, %xmm0
108: movups %xmm0, 0x10(%ebx)
10c: movss 0x88844b8, %xmm0
110: movss %xmm0, 0x20(%ebx)
114: movaps %xmm0, 0x30(%ebx)
118: retl
""")
        self.assertEqual(events[0]["value"], 0x123456789abcdef)
        self.assertEqual(events[0]["width"], 16)
        self.assertEqual(events[1]["value"], 0x42c80000)
        self.assertIsNone(events[2]["value"])

    def test_tail_call_after_frame_teardown(self):
        # EngineSoundTemplate ends with a jump to reset(), not a call/return.
        for epilogue in ("popl %ebp", "leave"):
            with self.subTest(epilogue=epilogue):
                events = self.stores("""
100: pushl %ebp
101: movl %esp, %ebp
104: movl 0x8(%ebp), %eax
108: movb $0x0, (%eax)
10b: movl %eax, 0x8(%ebp)
10e: EPILOGUE
110: jmp 0x300 <reset>
""".replace("EPILOGUE", epilogue))
                self.assertEqual(events[-1]["kind"], "tail call")
                self.assertEqual(events[-1]["offset"], 0)
                self.assertEqual(events[-1]["target"], 0x300)
                self.assertFalse(events[-1]["conditional"])

    def test_engine_constants(self):
        # ELF EngineTemplate C2 0x082a3ce0: hand-read excerpts, preserving
        # register assignments and the read-only 100.0f load at 0x082a3dca.
        events = self.stores("""
82a3ce0: pushl %ebp
82a3ce1: movl %esp, %ebp
82a3cee: movl 0x8(%ebp), %ebx
82a3d1b: movl $0x3f800000, %eax
82a3d20: movl %eax, 0x21c(%ebx)
82a3da3: movl $0x3f800000, 0x3e0(%ebx)
82a3dca: flds 0x88844b8
82a3e4a: fsts 0x58c(%ebx)
82a3ef5: movl $0x4144051f, %eax
82a3efa: movl %eax, 0x62c(%ebx)
82a4200: retl
""")
        self.assertEqual([(e["offset"], e["width"], e["value"]) for e in events],
                         [(0x21c, 4, 0x3f800000), (0x3e0, 4, 0x3f800000),
                          (0x58c, 4, 0x42c80000), (0x62c, 4, 0x4144051f)])
        self.assertEqual(events[0]["offset_hex"], "0x21c")
        self.assertEqual(events[-1]["bits"], "0x4144051f")

    def test_other_base_is_not_this(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: movl 0x8(%esp), %edi
108: movl $0x7, 0x10(%edi)
10c: movl $0x8, 0x10(%ebx)
110: retl
""")
        self.assertEqual(events[0]["kind"], "unattributed store")
        self.assertIsNone(events[0]["offset"])
        self.assertEqual(events[1]["offset"], 0x10)

    def test_conditional_and_join(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: testl %eax, %eax
108: je 0x120
10c: movl $0x1, 0x10(%ebx)
110: movl $0x2, %eax
114: jmp 0x124
120: movl $0x3, %eax
124: movl %eax, 0x14(%ebx)
128: retl
""")
        self.assertTrue(events[0]["conditional"])
        self.assertFalse(events[1]["conditional"])
        self.assertIsNone(events[1]["value"])

    def test_indexed_loop_is_not_unrolled(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: xorl %eax, %eax
108: movl $0x0, 0x10(%ebx,%eax,4)
110: incl %eax
114: cmpl $0x3, %eax
118: jle 0x108
11c: retl
""")
        self.assertEqual(len(events), 1)
        self.assertTrue(events[0]["loop"])
        self.assertTrue(events[0]["indexed"])
        self.assertEqual(events[0]["offset"], 0x10)

    def test_call_clobbers_volatile_pointer(self):
        events = self.stores("""
100: movl 0x4(%esp), %eax
104: calll 0x200
108: movl $0x1, 0x10(%eax)
10c: retl
""")
        self.assertEqual(events[0]["kind"], "unattributed store")

    def test_x87_pop_restores_previous_constant(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: fld1
106: fldz
108: fstps 0x10(%ebx)
10c: fstps 0x14(%ebx)
110: retl
""")
        self.assertEqual([e["value"] for e in events], [0, 0x3f800000])

    def test_repeated_string_store_is_a_range(self):
        events = self.stores("""
100: movl 0x4(%esp), %edi
104: xorl %eax, %eax
108: rep stosl %eax, %es:(%edi)
10c: retl
""")
        self.assertEqual(len(events), 1)
        self.assertEqual(events[0]["offset"], 0)
        self.assertEqual(events[0]["width"], 4)
        self.assertTrue(events[0]["loop"])
        self.assertTrue(events[0]["conditional"])

    def test_partial_register_literal_and_call_clobber(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: movb $0x1, %al
108: movb %al, 0x10(%ebx)
10c: calll 0x200
110: movb %al, 0x11(%ebx)
114: retl
""")
        self.assertEqual(events[0]["value"], 1)
        self.assertIsNone(events[-1]["value"])

    def test_partial_argument_read_is_not_an_object_pointer(self):
        events = self.stores("""
100: movzbl 0x4(%esp), %ebx
104: movl $0x7, 0x10(%ebx)
108: retl
""")
        self.assertEqual(events[0]["kind"], "unattributed store")

    def test_partial_stack_write_invalidates_the_word(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: subl $0x10, %esp
108: movl $0x12345678, (%esp)
10c: movb $0x1, (%esp)
110: movl (%esp), %eax
114: movl %eax, 0x10(%ebx)
118: retl
""")
        self.assertIsNone(events[0]["value"])

    def test_loop_pointer_keeps_provenance_without_inventing_offsets(self):
        events = self.stores("""
100: movl 0x4(%esp), %edi
104: movl $0x0, (%edi)
108: addl $0x4, %edi
10c: decl %eax
110: jne 0x104
114: retl
""")
        self.assertEqual(events[0]["kind"], "store")
        self.assertIsNone(events[0]["offset"])
        self.assertTrue(events[0]["loop"])
        self.assertTrue(events[0]["indexed"])

    def test_factory_allocation_preserves_prepared_nonvolatile_literal(self):
        events = extract(parse_listing("""
100: pushl %ebp
101: movl %esp, %ebp
104: cmpl $0x0, 0xc(%ebp)
108: je 0x110
10c: retl
110: movl $0x1e, %esi
114: calll 0x300 <_Znwj@plt>
118: movl %eax, %ebx
11c: movl %esi, 0x164(%ebx)
120: retl
"""), factory=True)
        self.assertEqual(events[0]["offset"], 0x164)
        self.assertEqual(events[0]["value"], 30)
        self.assertFalse(events[0]["conditional"])

    def test_factory_requires_unique_allocation(self):
        with self.assertRaises(ValueError):
            extract(parse_listing("100: retl"), factory=True)

    def test_callee_output_is_not_a_cached_stack_literal(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: subl $0x10, %esp
108: movl $0x7, 0x4(%esp)
10c: leal 0x4(%esp), %eax
110: movl %eax, (%esp)
114: calll 0x300
118: movl 0x4(%esp), %eax
11c: movl %eax, 0x10(%ebx)
120: retl
""")
        self.assertIsNone(events[-1]["value"])

    def test_arithmetic_result_is_reported_as_computed(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: movl $0x5, %eax
108: addl $0x7, %eax
10c: movl %eax, 0x10(%ebx)
110: retl
""")
        self.assertIsNone(events[0]["value"])
        self.assertEqual(events[0]["value_kind"], "computed")

    def test_readonly_constant_through_an_address_register(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: movl $0x88844b8, %eax
108: flds (%eax)
10c: fstps 0x10(%ebx)
110: retl
""")
        self.assertEqual(events[0]["bits"], "0x42c80000")

    def test_string_store_invalidates_stack_constants(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: subl $0x10, %esp
108: movl $0x7, 0x4(%esp)
10c: leal 0x4(%esp), %edi
110: xorl %eax, %eax
114: rep stosl %eax, %es:(%edi)
118: movl 0x4(%esp), %eax
11c: movl %eax, 0x10(%ebx)
120: retl
""")
        self.assertIsNone(events[-1]["value"])

    def test_unknown_write_may_alias_a_cached_stack_word(self):
        events = self.stores("""
100: movl 0x4(%esp), %ebx
104: subl $0x10, %esp
108: movl $0x7, (%esp)
10c: movl $0x9, (%edi)
110: movl (%esp), %eax
114: movl %eax, 0x10(%ebx)
118: retl
""")
        self.assertEqual(events[0]["kind"], "unattributed store")
        self.assertIsNone(events[-1]["value"])

    def test_one_level_leaf(self):
        events = constructor(FixtureImage(), 0x100)
        self.assertEqual(events[0]["kind"], "call")
        self.assertEqual(events[0]["offset"], 0x20)
        self.assertEqual([(e["offset"], e["value"]) for e in events[1:]],
                         [(0x20, 0x3f800000), (0x24, 0)])
        self.assertTrue(all(e["kind"] == "member store" for e in events[1:]))


if __name__ == "__main__":
    unittest.main()
