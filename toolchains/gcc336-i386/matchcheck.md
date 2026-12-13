# Match check: gcc336-i386

Lock SHA-256: `7b2d39c0a2694dea592f8c234abcc55c3c54d179ece0e4b89865a7a79e1b8607`.

Image: `recon-gcc336-i386:7b2d39c0a269`. Rootfs SHA-256: `0d737996ad1977035e1020e9095b3a4dea158fd959b85808112428da94573bfa`.

Judge SHA-256: `512dfe86eb9332cf116858e364cffede13e0098fdb4162306cc9a47ba345d2c4`.

base.cpp SHA-256: `2dc220d492c23325d21d51ad55bbc256aaff5b3d32c8e87b2dc3845882f657f6`.

constant.cpp SHA-256: `9c120e6a40369e34844acd3e567658635a264d0d057d8bc19090df930ac22a1b`.

callee.cpp SHA-256: `332c310b4f72bb28cca43321fff596543b5aff54fb296db28e0a28891004c1d7`.

order.cpp SHA-256: `c97462213af093099f95ae7035a05df3ed53b12d659b2b07bf195e9895a03d8a`.

neighbour.cpp SHA-256: `d630b9d9208a071b272207a78c9906aff80f7ff681f26561c64f68227164a487`.

unit/alpha.cpp SHA-256: `19064189121682f586a94dd7a5701b7332cde789e59f7634988310a2f9b93e84`.

unit/beta.cpp SHA-256: `e0f331617dc088cd15824d5b751e4488f2f08ae025c7f462f772548d65774584`.

unit/gamma.cpp SHA-256: `04c68160dcae538fbe9170c8408d4a1b813ff13fb5a661865c9af4ec60850f2e`.

unit/omega.cpp SHA-256: `8c942a058a5bd925bbd350e5676b890c9fa65c92b54196e6987a902b7d281170`.

unit/shared.h SHA-256: `4146bd071c544bacbdc08c218701954a6f22cb6f36bc28d0e2bc637dcd79ea44`.

unit/template.h SHA-256: `f09b358ef5ea10869992b2bba62031b85cf32ddc67c720a8810762c0f8b1941c`.


## Unit matching


### Base order 0

- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
- Boundaries: closed.
- Omitted report alpha.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report beta.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report gamma.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report omega.cpp: open; allocated-symbol coverage: allocated symbol has no tested definition.

### Base order 1

- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- Boundaries: closed.
- Omitted report alpha.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report beta.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report gamma.cpp: open; allocated-symbol coverage: allocated file record has no report or other object, allocated symbol has no tested definition.
- Omitted report omega.cpp: open; allocated-symbol coverage: allocated symbol has no tested definition.
Order 0 function_order; boundaries open (.text: open (unlocated allocated contribution); .text 0x80480a0..0x80481a0: open):
- alpha.cpp: incomplete; exact 50, different 1, missing 0, extra 0, unverified 2, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; order functions: different (first out-of-order name: _Z8unit_onei); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 missing_function; boundaries open (.text: open (unlocated allocated contribution); .text 0x80480a0..0x80481a0: open):
- alpha.cpp: incomplete; exact 47, different 0, missing 1, extra 0, unverified 3, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; functions _Z8unit_onei: missing (no unique candidate function); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span); coverage .text+0x6f: unverified (uncovered program code).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 missing_global_data; boundaries open (.data 0x8049514..0x8049520: open (program symbol occupies uncovered range)):
- alpha.cpp: complete; exact 51, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary alpha_gap_after: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 extra_function; boundaries open (.text: open (unlocated allocated contribution); .text 0x80480a0..0x80481a0: open):
- alpha.cpp: incomplete; exact 52, different 0, missing 0, extra 1, unverified 2, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; functions _Z10unit_extrai: extra (no program function for candidate definition); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 table; boundaries open (.data 0x80494f0..0x8049518: open (contribution comparison is not exact)):
- alpha.cpp: incomplete; exact 50, different 2, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; data unit_table: different (data relocation target differs); data .data: different (data relocation target differs).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 data_order; boundaries open (.data 0x8049520..0x8049554: open (contribution comparison is not exact)):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 51, different 5, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; order .data: different (first out-of-order name: unit_data_one); data unit_data_two: different (object spacing differs within section contribution); data unit_data_one: different (object spacing differs within section contribution); data .data: different (section contribution bases disagree (spacing or references)); data .data: different (data content differs).
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 data_spacing; boundaries open (.data 0x8049520..0x8049548: open (contribution comparison is not exact); .data 0x8049548..0x8049554: open (program symbol occupies uncovered range)):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 50, different 8, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; data data_end: different (address disproves candidate alignment); data beta_anchors: different (address disproves candidate alignment); data unit_data_two: different (object spacing differs within section contribution); data beta_anchors: different (object spacing differs within section contribution); data data_end: different (object spacing differs within section contribution); data beta_gap_after: different (object spacing differs within section contribution); data .data: different (section contribution bases disagree (spacing or references)); data .data: different (data content differs).
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 missing_bss_tail; boundaries open (.text 0x80480a0..0x804819b: open (contribution comparison is not exact); .bss 0x804957c..0x8049580: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 49, different 2, missing 1, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; bss bss_end: missing (program object of this unit absent from candidate); functions _Z10alpha_datav: different (uninitialised data: requires unit verification); coverage .text: different (code contribution contains a nonexact function).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 missing_header; boundaries open (.text 0x80483ef..0x8048410: open (program symbol occupies uncovered range); .rodata 0x80484d0..0x80484dc: open):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 38, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 virtual_order; boundaries open (.rodata 0x80484bc..0x80484d0: open (program symbol occupies uncovered range)):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 51, different 1, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; types _ZTV11UnitVirtual: unverified (kept weak data differs with undecided ownership); data .gnu.linkonce.r._ZTV11UnitVirtual: different (data relocation target differs); header types _ZTV11UnitVirtual: different (data relocation target differs).
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 static_object; boundaries open (.text 0x804835b..0x80483f0: open (program symbol occupies uncovered range); .text 0x804840b..0x8048430: open (program symbol occupies uncovered range); .ctors 0x80494e0..0x80494e4: open; .dtors 0x80494e4..0x80494e8: open; .bss 0x8049584..0x8049588: open (program symbol occupies uncovered range)):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: incomplete; exact 25, different 0, missing 6, extra 0, unverified 1, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary; startup _Z41__static_initialization_and_destruction_0ii: missing (no unique candidate function); startup _GLOBAL__I__Z10unit_gammai: missing (no unique candidate function); startup _GLOBAL__D__Z10unit_gammai: missing (no unique candidate function); bss unit_static: missing (program object of this unit absent from candidate); startup .ctors: missing (unit array entries absent from candidate); startup .dtors: missing (unit array entries absent from candidate); coverage .text+0x2bb: unverified (uncovered program code).
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 string; boundaries open (.text 0x80481c0..0x80482cf: open (contribution comparison is not exact); .rodata.str1.1: open (unlocated allocated contribution); .rodata 0x80484b0..0x80484c0: open):
- alpha.cpp: complete; exact 52, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 50, different 3, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; functions _Z11unit_stringv: different; rodata .rodata.str1.1+0x0: different; coverage .text: different (code contribution contains a nonexact function); coverage .rodata.str1.1+0x0: unverified (allocated contribution has no established program span).
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 0 inline; boundaries open (.text 0x80481ad..0x80481c0: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 50, different 2, missing 0, extra 0, unverified 0, boundary 2; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; headers _Z11unit_inlinei: different; coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function).
- beta.cpp: complete; exact 53, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; header headers _Z11unit_inlinei: different; header coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function).
- gamma.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary beta_gap_after: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary; header headers _Z11unit_inlinei: different; header coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function).
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
Order 1 function_order; boundaries open (.text: open (unlocated allocated contribution); .text 0x804828b..0x8048390: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 48, different 1, missing 0, extra 0, unverified 2, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; order functions: different (first out-of-order name: _Z8unit_onei); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span).
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 missing_function; boundaries open (.text: open (unlocated allocated contribution); .text 0x804828b..0x8048390: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 45, different 0, missing 1, extra 0, unverified 3, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; functions _Z8unit_onei: missing (no unique candidate function); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span); coverage .text+0x25f: unverified (uncovered program code).
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 missing_global_data; boundaries open (.data 0x8049534..0x8049540: open (program symbol occupies uncovered range)):
- alpha.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_after: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 extra_function; boundaries open (.text: open (unlocated allocated contribution); .text 0x804828b..0x8048390: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 50, different 0, missing 0, extra 1, unverified 2, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; functions _Z10unit_extrai: extra (no program function for candidate definition); coverage .text: unverified (code contribution has no unique base); coverage .text+0x0: unverified (allocated contribution has no established program span).
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 table; boundaries open (.data 0x8049510..0x8049538: open (contribution comparison is not exact)):
- alpha.cpp: incomplete; exact 48, different 2, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; data unit_table: different (data relocation target differs); data .data: different (data relocation target differs).
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 data_order; boundaries open (.data 0x8049540..0x8049574: open (contribution comparison is not exact)):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 54, different 5, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; order .data: different (first out-of-order name: unit_data_one); data unit_data_two: different (object spacing differs within section contribution); data unit_data_one: different (object spacing differs within section contribution); data .data: different (section contribution bases disagree (spacing or references)); data .data: different (data content differs).
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 data_spacing; boundaries open (.data 0x8049540..0x8049568: open (contribution comparison is not exact); .data 0x8049568..0x8049574: open):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 53, different 8, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; data data_end: different (address disproves candidate alignment); data beta_anchors: different (address disproves candidate alignment); data unit_data_two: different (object spacing differs within section contribution); data beta_anchors: different (object spacing differs within section contribution); data data_end: different (object spacing differs within section contribution); data beta_gap_after: different (object spacing differs within section contribution); data .data: different (section contribution bases disagree (spacing or references)); data .data: different (data content differs).
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 missing_bss_tail; boundaries open (.text 0x8048290..0x804838b: open (contribution comparison is not exact); .bss 0x8049580..0x8049584: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 47, different 2, missing 1, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; bss bss_end: missing (program object of this unit absent from candidate); functions _Z10alpha_datav: different (uninitialised data: requires unit verification); coverage .text: different (code contribution contains a nonexact function).
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 missing_header; boundaries open (.text 0x80481af..0x80481d0: open (program symbol occupies uncovered range); .rodata 0x80484b0..0x80484bc: open):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: complete; exact 42, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 virtual_order; boundaries open (.rodata 0x80484c8..0x80484d8: open):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 54, different 1, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; types _ZTV11UnitVirtual: unverified (kept weak data differs with undecided ownership); data .gnu.linkonce.r._ZTV11UnitVirtual: different (data relocation target differs); header types _ZTV11UnitVirtual: different (data relocation target differs).
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 static_object; boundaries open (.text 0x804811b..0x80481b0: open (program symbol occupies uncovered range); .text 0x80481eb..0x8048210: open (program symbol occupies uncovered range); .ctors 0x80494d8..0x80494dc: open; .dtors 0x80494e0..0x80494e4: open; .bss 0x8049574..0x8049578: open):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 56, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary.
- gamma.cpp: incomplete; exact 29, different 0, missing 6, extra 0, unverified 1, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary; startup _Z41__static_initialization_and_destruction_0ii: missing (no unique candidate function); startup _GLOBAL__I__Z10unit_gammai: missing (no unique candidate function); startup _GLOBAL__D__Z10unit_gammai: missing (no unique candidate function); bss unit_static: missing (program object of this unit absent from candidate); startup .ctors: missing (unit array entries absent from candidate); startup .dtors: missing (unit array entries absent from candidate); coverage .text+0x7b: unverified (uncovered program code).
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 string; boundaries open (.text 0x8048390..0x804849f: open (contribution comparison is not exact); .rodata.str1.1: open (unlocated allocated contribution); .rodata 0x80484bc..0x80484c8: open (uncovered program bytes)):
- alpha.cpp: complete; exact 50, different 0, missing 0, extra 0, unverified 0, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 53, different 3, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; functions _Z11unit_stringv: different; rodata .rodata.str1.1+0x0: different; coverage .text: different (code contribution contains a nonexact function); coverage .rodata.str1.1+0x0: unverified (allocated contribution has no established program span).
- gamma.cpp: complete; exact 49, different 0, missing 0, extra 0, unverified 0, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.
Order 1 inline; boundaries open (.text 0x80481dd..0x80481f0: open (program symbol occupies uncovered range)):
- alpha.cpp: incomplete; exact 48, different 1, missing 0, extra 0, unverified 1, boundary 9; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_virtual: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function); header headers _Z11unit_inlinei: different.
- beta.cpp: incomplete; exact 54, different 1, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary alpha_gap_after: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function); header headers _Z11unit_inlinei: different.
- gamma.cpp: incomplete; exact 47, different 1, missing 0, extra 0, unverified 1, boundary 10; boundary _Z13private_firsti: boundary; boundary _Z11match_entryv: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); coverage .gnu.linkonce.t._Z11unit_inlinei: different (code contribution contains a nonexact function); header headers _Z11unit_inlinei: different.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_zero: boundary.

## Layout truth

### Order 0

| Kind | Basis | Right | Wrong | Undecided |
|---|---|---:|---:|---:|
| functions | record | 13 | 0 | 0 |
| functions | anchored | 12 | 0 | 0 |
| functions | bounded | 1 | 0 | 0 |
| functions | ambiguous | 0 | 0 | 5 |
| weak | record | 0 | 0 | 0 |
| weak | anchored | 0 | 0 | 0 |
| weak | bounded | 3 | 0 | 0 |
| weak | ambiguous | 0 | 0 | 4 |
- _Z12alpha_beforei: ambiguous, undecided; truth alpha.cpp.
- _Z9unit_onlyIiEiT_: ambiguous, undecided; truth gamma.cpp.
- _ZN15UnitOnlyVirtualIiE4callEi: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticC1Ev: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticD1Ev: ambiguous, undecided; truth gamma.cpp.
- _Z13private_firsti: ambiguous, undecided; truth omega.cpp.
- _Z11match_entryv: ambiguous, undecided; truth omega.cpp.
- _Z10omega_datav: ambiguous, undecided; truth omega.cpp.
- _Z12private_lasti: ambiguous, undecided; truth omega.cpp.

### Order 1

| Kind | Basis | Right | Wrong | Undecided |
|---|---|---:|---:|---:|
| functions | record | 13 | 0 | 0 |
| functions | anchored | 12 | 0 | 0 |
| functions | bounded | 0 | 0 | 0 |
| functions | ambiguous | 0 | 0 | 6 |
| weak | record | 0 | 0 | 0 |
| weak | anchored | 0 | 0 | 0 |
| weak | bounded | 0 | 0 | 0 |
| weak | ambiguous | 0 | 0 | 7 |
- _Z9unit_onlyIiEiT_: ambiguous, undecided; truth gamma.cpp.
- _ZN15UnitOnlyVirtualIiE4callEi: ambiguous, undecided; truth gamma.cpp.
- _ZNK7UnitBoxIiE3getEv: ambiguous, undecided; truth gamma.cpp.
- _Z11unit_inlinei: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticC1Ev: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticD1Ev: ambiguous, undecided; truth gamma.cpp.
- _Z13private_firsti: ambiguous, undecided; truth omega.cpp.
- _Z11match_entryv: ambiguous, undecided; truth omega.cpp.
- _Z10omega_datav: ambiguous, undecided; truth omega.cpp.
- _Z12private_lasti: ambiguous, undecided; truth omega.cpp.
- _Z12alpha_beforei: ambiguous, undecided; truth alpha.cpp.
- _Z11alpha_afteri: ambiguous, undecided; truth alpha.cpp.
- _ZN11UnitVirtualC1Ev: ambiguous, undecided; truth beta.cpp.

## Mini target

- mini base functions exact, units complete, joint closed: PASS.
- mini second build cached with identical digests: PASS.
- mini base ledger check exits 0: PASS.
- mini changed function near below 100, unit different, other rows unchanged: PASS.
- mini changed ledger check exits 1 and names unit_one: PASS.
- mini absent source todo and joint partial naming record: PASS.
- mini compile error failed, other units cached: PASS.
- mini header change rebuilds exactly its users: PASS.
Commands (offline kit container; outputs are never executed):

- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o base.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o constant.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o callee.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o order.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o neighbour.o`
- `g++-3.3 -nostdlib -Wl,-e,match_entry base.o -o program`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o gamma.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o omega.o`
- `g++-3.3 -nostdlib -Wl,-e,_Z11match_entryv -Wl,-Map,layout0.map alpha.o beta.o gamma.o omega.o -o unit-program0`
- `g++-3.3 -nostdlib -Wl,-e,_Z11match_entryv -Wl,-Map,layout1.map gamma.o omega.o alpha.o beta.o -o unit-program1`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o function_order-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o missing_function-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o missing_global_data-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o extra_function-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o table-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o data_order-beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o data_spacing-beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o missing_bss_tail-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o missing_header-gamma.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o virtual_order-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o virtual_order-beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o virtual_order-gamma.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o virtual_order-omega.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o static_object-gamma.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o string-beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o inline-alpha.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o inline-beta.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o inline-gamma.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o inline-omega.o`

Judge command for each object: `match function --program program --object VARIANT.o --all`.

- base compile: PASS.
- constant compile: PASS.
- callee compile: PASS.
- order compile: PASS.
- neighbour compile: PASS.
- link: PASS.
- unit compile alpha.cpp: PASS.
- unit compile beta.cpp: PASS.
- unit compile gamma.cpp: PASS.
- unit compile omega.cpp: PASS.
- unit link 0: PASS.
- unit link 1: PASS.
- function_order compile alpha.cpp: PASS.
- missing_function compile alpha.cpp: PASS.
- missing_global_data compile alpha.cpp: PASS.
- extra_function compile alpha.cpp: PASS.
- table compile alpha.cpp: PASS.
- data_order compile beta.cpp: PASS.
- data_spacing compile beta.cpp: PASS.
- missing_bss_tail compile alpha.cpp: PASS.
- missing_header compile gamma.cpp: PASS.
- virtual_order compile alpha.cpp: PASS.
- virtual_order compile beta.cpp: PASS.
- virtual_order compile gamma.cpp: PASS.
- virtual_order compile omega.cpp: PASS.
- static_object compile gamma.cpp: PASS.
- string compile beta.cpp: PASS.
- inline compile alpha.cpp: PASS.
- inline compile beta.cpp: PASS.
- inline compile gamma.cpp: PASS.
- inline compile omega.cpp: PASS.
- base verdicts: PASS.
- constant verdicts: PASS.
- callee verdicts: PASS.
- order verdicts: PASS.
- neighbour verdicts: PASS.
- order 0 unit base alpha.cpp: PASS.
- order 0 unit base beta.cpp: PASS.
- order 0 unit base gamma.cpp: PASS.
- order 0 unit base omega.cpp: PASS.
- order 0 function_order unaffected units: PASS.
- order 0 function_order named check: PASS.
- order 0 missing_function unaffected units: PASS.
- order 0 missing_function omission gate: PASS.
- order 0 missing_function named check: PASS.
- order 0 missing_global_data unaffected units: PASS.
- order 0 missing_global_data omission gate: PASS.
- order 0 missing_global_data named check: PASS.
- order 0 extra_function unaffected units: PASS.
- order 0 extra_function named check: PASS.
- order 0 table unaffected units: PASS.
- order 0 table named check: PASS.
- order 0 data_order unaffected units: PASS.
- order 0 data_order named check: PASS.
- order 0 data_spacing unaffected units: PASS.
- order 0 data_spacing named check: PASS.
- order 0 missing_bss_tail unaffected units: PASS.
- order 0 missing_bss_tail omission gate: PASS.
- order 0 missing_bss_tail named check: PASS.
- order 0 missing_header unaffected units: PASS.
- order 0 missing_header weak function and vtable omission gate: PASS.
- order 0 missing_header named check: PASS.
- order 0 virtual_order unaffected units: PASS.
- order 0 virtual_order named check: PASS.
- order 0 static_object unaffected units: PASS.
- order 0 static_object named check: PASS.
- order 0 string unaffected units: PASS.
- order 0 string named check: PASS.
- order 0 inline alpha.cpp: PASS.
- order 0 inline beta.cpp: PASS.
- order 0 inline gamma.cpp: PASS.
- order 0 inline unaffected units: PASS.
- order 0 inline named check: PASS.
- order 1 unit base alpha.cpp: PASS.
- order 1 unit base beta.cpp: PASS.
- order 1 unit base gamma.cpp: PASS.
- order 1 unit base omega.cpp: PASS.
- order 1 function_order unaffected units: PASS.
- order 1 function_order named check: PASS.
- order 1 missing_function unaffected units: PASS.
- order 1 missing_function omission gate: PASS.
- order 1 missing_function named check: PASS.
- order 1 missing_global_data unaffected units: PASS.
- order 1 missing_global_data omission gate: PASS.
- order 1 missing_global_data named check: PASS.
- order 1 extra_function unaffected units: PASS.
- order 1 extra_function named check: PASS.
- order 1 table unaffected units: PASS.
- order 1 table named check: PASS.
- order 1 data_order unaffected units: PASS.
- order 1 data_order named check: PASS.
- order 1 data_spacing unaffected units: PASS.
- order 1 data_spacing named check: PASS.
- order 1 missing_bss_tail unaffected units: PASS.
- order 1 missing_bss_tail omission gate: PASS.
- order 1 missing_bss_tail named check: PASS.
- order 1 missing_header unaffected units: PASS.
- order 1 missing_header weak function and vtable omission gate: PASS.
- order 1 missing_header named check: PASS.
- order 1 virtual_order unaffected units: PASS.
- order 1 virtual_order named check: PASS.
- order 1 static_object unaffected units: PASS.
- order 1 static_object named check: PASS.
- order 1 string unaffected units: PASS.
- order 1 string named check: PASS.
- order 1 inline alpha.cpp: PASS.
- order 1 inline beta.cpp: PASS.
- order 1 inline gamma.cpp: PASS.
- order 1 inline unaffected units: PASS.
- order 1 inline named check: PASS.
- layout truth 0: PASS.
- layout truth 1: PASS.
- unit boundaries 0: PASS.
- unit boundaries 1: PASS.
- order 0 omitted report alpha.cpp allocated-symbol coverage: PASS.
- order 0 omitted report beta.cpp allocated-symbol coverage: PASS.
- order 0 omitted report gamma.cpp allocated-symbol coverage: PASS.
- order 0 omitted report omega.cpp allocated-symbol coverage: PASS.
- order 1 omitted report alpha.cpp allocated-symbol coverage: PASS.
- order 1 omitted report beta.cpp allocated-symbol coverage: PASS.
- order 1 omitted report gamma.cpp allocated-symbol coverage: PASS.
- order 1 omitted report omega.cpp allocated-symbol coverage: PASS.
- order 0 function_order unchanged reports: PASS.
- order 0 missing_function unchanged reports: PASS.
- order 0 missing_global_data unchanged reports: PASS.
- order 0 extra_function unchanged reports: PASS.
- order 0 table unchanged reports: PASS.
- order 0 data_order unchanged reports: PASS.
- order 0 data_spacing unchanged reports: PASS.
- order 0 missing_bss_tail unchanged reports: PASS.
- order 0 missing_header unchanged reports: PASS.
- order 0 virtual_order unchanged reports: PASS.
- order 0 static_object unchanged reports: PASS.
- order 0 string unchanged reports: PASS.
- order 0 inline unchanged reports: PASS.
- order 1 function_order unchanged reports: PASS.
- order 1 missing_function unchanged reports: PASS.
- order 1 missing_global_data unchanged reports: PASS.
- order 1 extra_function unchanged reports: PASS.
- order 1 table unchanged reports: PASS.
- order 1 data_order unchanged reports: PASS.
- order 1 data_spacing unchanged reports: PASS.
- order 1 missing_bss_tail unchanged reports: PASS.
- order 1 missing_header unchanged reports: PASS.
- order 1 virtual_order unchanged reports: PASS.
- order 1 static_object unchanged reports: PASS.
- order 1 string unchanged reports: PASS.
- order 1 inline unchanged reports: PASS.

## base

exact 16.

## constant

different 1, exact 15.
- `match_constant`: different, 90.91%.

## callee

different 1, exact 15.
- `match_call`: different, 55.56%.

## order

different 1, exact 15.
- `match_order`: different, 66.67%.

## neighbour

different 1, exact 15.
- `match_private`: different, 77.78%.

Match check: PASS.
