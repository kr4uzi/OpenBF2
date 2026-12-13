# Match check: gcc424-i386

Lock SHA-256: `ad77a95c5008637237a9dc1f5047040a1329faa7759cf7e92fec72a05a7ec3d1`.

Image: `recon-gcc424-i386:ad77a95c5008`. Rootfs SHA-256: `bce46cdeab44384de77edef3f69ba06b87c583bb2f66699bdfbfde168154baed`.

Judge SHA-256: `dfc40e691514c2ce50c0110531937ab03c93da472bebb21de7664434e271be68`.

base.cpp SHA-256: `2dc220d492c23325d21d51ad55bbc256aaff5b3d32c8e87b2dc3845882f657f6`.

constant.cpp SHA-256: `9c120e6a40369e34844acd3e567658635a264d0d057d8bc19090df930ac22a1b`.

callee.cpp SHA-256: `332c310b4f72bb28cca43321fff596543b5aff54fb296db28e0a28891004c1d7`.

order.cpp SHA-256: `c97462213af093099f95ae7035a05df3ed53b12d659b2b07bf195e9895a03d8a`.

neighbour.cpp SHA-256: `d630b9d9208a071b272207a78c9906aff80f7ff681f26561c64f68227164a487`.

unit/alpha.cpp SHA-256: `19064189121682f586a94dd7a5701b7332cde789e59f7634988310a2f9b93e84`.

unit/beta.cpp SHA-256: `dc020d35abbc95aaa94ce48f8a4f67ca24aa81c9ceaf360cd910c3a0fde3e9e3`.

unit/gamma.cpp SHA-256: `cf8537746926633c277d1a8df05236c19921f5c30b69ab3d96c96e046e184a50`.

unit/omega.cpp SHA-256: `8c942a058a5bd925bbd350e5676b890c9fa65c92b54196e6987a902b7d281170`.

unit/shared.h SHA-256: `4146bd071c544bacbdc08c218701954a6f22cb6f36bc28d0e2bc637dcd79ea44`.

unit/template.h SHA-256: `ca3d5371def1075fcbfeb49291aa72f74b580acb45a42fec558a60e33e983e54`.


## Unit matching


### Base order 0

- alpha.cpp: complete; exact 46, different 0, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.
- Boundaries: closed.

### Base order 1

- alpha.cpp: complete; exact 44, different 0, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- Boundaries: closed.

Order 0 function_order; boundaries closed:
- alpha.cpp: incomplete; exact 45, different 1, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; order functions: different (first out-of-order name: _Z8unit_onei).
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 missing_function; boundaries closed:
- alpha.cpp: incomplete; exact 41, different 1, missing 1, extra 0, unverified 1, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; functions _Z8unit_onei: missing (no unique candidate function); functions _Z10unit_alphai: different; coverage .text+0x28: unverified (uncovered program code).
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 missing_global_data; boundaries open:
- alpha.cpp: incomplete; exact 45, different 4, missing 0, extra 0, unverified 0, boundary 7; boundary alpha_gap_after: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; data unit_table: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data alpha_gap_before: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data unit_sink: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data alpha_anchors: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run).
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 extra_function; boundaries closed:
- alpha.cpp: incomplete; exact 46, different 1, missing 0, extra 1, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; functions _Z10unit_extrai: extra (no program function for candidate definition); functions _Z10unit_alphai: different.
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 table; boundaries closed:
- alpha.cpp: incomplete; exact 45, different 1, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; data unit_table: different (data relocation target differs).
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 data_order; boundaries closed:
- alpha.cpp: complete; exact 46, different 0, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 44, different 1, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary; order .data: different (first out-of-order name: unit_data_one).
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 virtual_order; boundaries closed:
- alpha.cpp: complete; exact 46, different 0, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 44, different 0, missing 0, extra 0, unverified 1, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary; types _ZTV11UnitVirtual: unverified (kept weak data differs with undecided ownership); header types _ZTV11UnitVirtual: different (data relocation target differs).
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 static_object; boundaries closed:
- alpha.cpp: complete; exact 46, different 0, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary.
- gamma.cpp: incomplete; exact 16, different 0, missing 6, extra 0, unverified 1, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary; startup _Z41__static_initialization_and_destruction_0ii: missing (no unique candidate function); startup _GLOBAL__I__Z10unit_gammai: missing (no unique candidate function); startup _GLOBAL__D__Z10unit_gammai: missing (no unique candidate function); data unit_static: missing (program object of this unit absent from candidate); startup .ctors: missing (unit array entries absent from candidate); startup .dtors: missing (unit array entries absent from candidate); coverage .text+0x2cd: unverified (uncovered program code).
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 string; boundaries closed:
- alpha.cpp: complete; exact 46, different 0, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 43, different 2, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary; functions _Z11unit_stringv: different; rodata .rodata.str1.1+0x0: different.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 0 inline; boundaries closed:
- alpha.cpp: incomplete; exact 45, different 1, missing 0, extra 0, unverified 0, boundary 6; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; headers _Z11unit_inlinei: different.
- beta.cpp: complete; exact 45, different 0, missing 0, extra 0, unverified 0, boundary 3; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; boundary gamma_anchors: boundary; header headers _Z11unit_inlinei: different.
- gamma.cpp: complete; exact 29, different 0, missing 0, extra 0, unverified 0, boundary 8; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary unit_virtual: boundary; header headers _Z11unit_inlinei: different.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 0.

Order 1 function_order; boundaries closed:
- alpha.cpp: incomplete; exact 43, different 1, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; order functions: different (first out-of-order name: _Z8unit_onei).
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 missing_function; boundaries closed:
- alpha.cpp: incomplete; exact 39, different 1, missing 1, extra 0, unverified 1, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; functions _Z8unit_onei: missing (no unique candidate function); functions _Z10unit_alphai: different; coverage .text+0x1e8: unverified (uncovered program code).
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 missing_global_data; boundaries open:
- alpha.cpp: incomplete; exact 43, different 4, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_after: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; data unit_table: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data alpha_gap_before: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data unit_sink: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run); data alpha_anchors: different (misplaced object: claim is not an adjoining prefix, suffix or contiguous run).
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 extra_function; boundaries closed:
- alpha.cpp: incomplete; exact 44, different 1, missing 0, extra 1, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; functions _Z10unit_extrai: extra (no program function for candidate definition); functions _Z10unit_alphai: different.
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 table; boundaries closed:
- alpha.cpp: incomplete; exact 43, different 1, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; data unit_table: different (data relocation target differs).
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 data_order; boundaries closed:
- alpha.cpp: complete; exact 44, different 0, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 46, different 1, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; order .data: different (first out-of-order name: unit_data_one).
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 virtual_order; boundaries closed:
- alpha.cpp: complete; exact 44, different 0, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 46, different 0, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; types _ZTV11UnitVirtual: unverified (kept weak data differs with undecided ownership); header types _ZTV11UnitVirtual: different (data relocation target differs).
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 static_object; boundaries closed:
- alpha.cpp: complete; exact 44, different 0, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: complete; exact 47, different 0, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary.
- gamma.cpp: incomplete; exact 18, different 0, missing 6, extra 0, unverified 1, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary; startup _Z41__static_initialization_and_destruction_0ii: missing (no unique candidate function); startup _GLOBAL__I__Z10unit_gammai: missing (no unique candidate function); startup _GLOBAL__D__Z10unit_gammai: missing (no unique candidate function); data unit_static: missing (program object of this unit absent from candidate); startup .ctors: missing (unit array entries absent from candidate); startup .dtors: missing (unit array entries absent from candidate); coverage .text+0x7d: unverified (uncovered program code).
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 string; boundaries closed:
- alpha.cpp: complete; exact 44, different 0, missing 0, extra 0, unverified 0, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary.
- beta.cpp: incomplete; exact 45, different 2, missing 0, extra 0, unverified 0, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; functions _Z11unit_stringv: different; rodata .rodata.str1.1+0x0: different.
- gamma.cpp: complete; exact 31, different 0, missing 0, extra 0, unverified 0, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

Order 1 inline; boundaries closed:
- alpha.cpp: incomplete; exact 43, different 0, missing 0, extra 0, unverified 1, boundary 13; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary beta_gap_before: boundary; boundary unit_data_one: boundary; boundary unit_data_two: boundary; boundary beta_anchors: boundary; boundary beta_gap_after: boundary; boundary unit_virtual: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); header headers _Z11unit_inlinei: different.
- beta.cpp: incomplete; exact 46, different 0, missing 0, extra 0, unverified 1, boundary 2; boundary _Z11alpha_afteri: boundary; boundary _Z10unit_alphai: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); header headers _Z11unit_inlinei: different.
- gamma.cpp: incomplete; exact 30, different 0, missing 0, extra 0, unverified 1, boundary 14; boundary _Z13private_firsti: boundary; boundary _Z10omega_datav: boundary; boundary _Z12private_lasti: boundary; boundary _Z11match_entryv: boundary; boundary _Z12alpha_beforei: boundary; boundary data_begin: boundary; boundary omega_anchors: boundary; boundary data_end: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary; headers _Z11unit_inlinei: unverified (kept weak function differs with undecided ownership); header headers _Z11unit_inlinei: different.
- omega.cpp: complete; exact 16, different 0, missing 0, extra 0, unverified 0, boundary 7; boundary _Z12alpha_beforei: boundary; boundary alpha_gap_before: boundary; boundary unit_sink: boundary; boundary unit_table: boundary; boundary alpha_anchors: boundary; boundary alpha_gap_after: boundary; boundary unit_zero: boundary.

## Layout truth

### Order 0

| Kind | Basis | Right | Wrong | Undecided |
|---|---|---:|---:|---:|
| functions | record | 13 | 0 | 0 |
| functions | anchored | 11 | 0 | 0 |
| functions | bounded | 2 | 0 | 0 |
| functions | ambiguous | 0 | 0 | 5 |
| weak | record | 0 | 0 | 0 |
| weak | anchored | 0 | 0 | 0 |
| weak | bounded | 3 | 0 | 0 |
| weak | ambiguous | 0 | 0 | 2 |
- _Z12alpha_beforei: ambiguous, undecided; truth alpha.cpp.
- _ZN10UnitStaticC1Ev: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticD1Ev: ambiguous, undecided; truth gamma.cpp.
- _Z13private_firsti: ambiguous, undecided; truth omega.cpp.
- _Z10omega_datav: ambiguous, undecided; truth omega.cpp.
- _Z12private_lasti: ambiguous, undecided; truth omega.cpp.
- _Z11match_entryv: ambiguous, undecided; truth omega.cpp.

### Order 1

| Kind | Basis | Right | Wrong | Undecided |
|---|---|---:|---:|---:|
| functions | record | 13 | 0 | 0 |
| functions | anchored | 11 | 0 | 0 |
| functions | bounded | 0 | 0 | 0 |
| functions | ambiguous | 0 | 0 | 7 |
| weak | record | 0 | 0 | 0 |
| weak | anchored | 0 | 0 | 0 |
| weak | bounded | 0 | 0 | 0 |
| weak | ambiguous | 0 | 0 | 5 |
- _Z11unit_inlinei: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticC1Ev: ambiguous, undecided; truth gamma.cpp.
- _ZN10UnitStaticD1Ev: ambiguous, undecided; truth gamma.cpp.
- _ZNK7UnitBoxIiE3getEv: ambiguous, undecided; truth gamma.cpp.
- _Z13private_firsti: ambiguous, undecided; truth omega.cpp.
- _Z10omega_datav: ambiguous, undecided; truth omega.cpp.
- _Z12private_lasti: ambiguous, undecided; truth omega.cpp.
- _Z11match_entryv: ambiguous, undecided; truth omega.cpp.
- _Z12alpha_beforei: ambiguous, undecided; truth alpha.cpp.
- _Z11alpha_afteri: ambiguous, undecided; truth alpha.cpp.
- _Z10unit_alphai: ambiguous, undecided; truth alpha.cpp.
- _ZN11UnitVirtualC1Ev: ambiguous, undecided; truth beta.cpp.
Commands (offline kit container; outputs are never executed):

- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o base.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o constant.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o callee.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o order.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o neighbour.o`
- `g++-4.2 -nostdlib -Wl,-e,match_entry base.o -o program`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o beta.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o gamma.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o omega.o`
- `g++-4.2 -nostdlib -Wl,-e,_Z11match_entryv -Wl,-Map,layout0.map alpha.o beta.o gamma.o omega.o -o unit-program0`
- `g++-4.2 -nostdlib -Wl,-e,_Z11match_entryv -Wl,-Map,layout1.map gamma.o omega.o alpha.o beta.o -o unit-program1`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o function_order-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o missing_function-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o missing_global_data-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o extra_function-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o table-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o data_order-beta.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o virtual_order-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o virtual_order-beta.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o virtual_order-gamma.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o virtual_order-omega.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o static_object-gamma.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o string-beta.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c alpha.cpp -o inline-alpha.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c beta.cpp -o inline-beta.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c gamma.cpp -o inline-gamma.o`
- `g++-4.2 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -fno-use-cxa-atexit -fno-asynchronous-unwind-tables -fno-unwind-tables -c omega.cpp -o inline-omega.o`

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
- order 0 function_order unchanged reports: PASS.
- order 0 missing_function unchanged reports: PASS.
- order 0 missing_global_data unchanged reports: PASS.
- order 0 extra_function unchanged reports: PASS.
- order 0 table unchanged reports: PASS.
- order 0 data_order unchanged reports: PASS.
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
