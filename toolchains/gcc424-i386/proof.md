# Toolchain proof: gcc424-i386

Lock SHA-256: `ad77a95c5008637237a9dc1f5047040a1329faa7759cf7e92fec72a05a7ec3d1`.

Image: `recon-gcc424-i386:ad77a95c5008`. Rootfs SHA-256: `bce46cdeab44384de77edef3f69ba06b87c583bb2f66699bdfbfde168154baed`.

Identity: PASS. Every lock entry verified (13 packages).

- compiler: PASS; observed `gcc-4.2 (GCC) 4.2.4 (Ubuntu 4.2.4-1ubuntu4)`, expected `gcc-4.2 (GCC) 4.2.4 (Ubuntu 4.2.4-1ubuntu4)`.
- assembler: PASS; observed `GNU assembler (GNU Binutils for Ubuntu) 2.18.0.20080103`, expected `GNU assembler (GNU Binutils for Ubuntu) 2.18.0.20080103`.
- .comment: PASS; observed `['GCC: (GNU) 4.2.4 (Ubuntu 4.2.4-1ubuntu4)']`, expected `GCC: (GNU) 4.2.4 (Ubuntu 4.2.4-1ubuntu4)`.

Compiler-owned code: NOT APPLICABLE.

All ia-32 originals were linked by the 3.3.6 driver; none contains code from this compiler's own libraries.

System pieces and absence claims: PASS.

Relocated i386 fields are masked on both sides. Unknown relocation types fail comparison. Trivial functions (fewer than 16 bytes after exclusions) are listed as equal, trivial and never count as evidence. Only trailing padding runs ending at the function end, a trailing all-zero remainder and bytes masked on either side are excluded; padding inside a function counts as ordinary bytes. Objects require every non-trivial function equal; archives require non-trivial equality and no global difference or ambiguity. Optional archives also reject local, not equal functions. Local names require a unique original definition. Zero-size original extents compare over the installed contribution; any remainder must be recognized padding (equal (padded)), including jump-over NOP fill and 0f 1f forms. Zero bytes are accepted only as an entirely zero remainder, never between padding instructions. The _init/_fini contributions from relocatable .init/.fini sections compare only their installed prefix; fragments are listed. Each original requires presence evidence under usr/lib/gcc-lib/ or usr/lib/gcc/ unless compiler ownership is declared not applicable. Fragments alone are not evidence. Claimed absence is judged by symbol name and requires no non-trivial equal function or ambiguous name. Absent functions are not evidence of equality. Proofs 3 and 4 remain outstanding.

## bf2-linux-ia32

Original SHA-256: `375142257fd35ccef948701755ec133015251664eb8bdf8b5c1ef0b95379d675`.

C++ library linkage: dynamic. Defined matching runtime symbols: none. Dynamic dependencies: libstdc++.so.5.

| Piece | Found | Equal | Different | Local, not equal | Ambiguous | Absent | Equal, trivial | Evidence |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| usr/lib/crt1.o | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |
| usr/lib/crti.o | 2 | 2 | 0 | 0 | 0 | 0 | 1 | 0 |
| usr/lib/crtn.o | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| usr/lib/libc_nonshared.a | 6 | 6 | 0 | 0 | 0 | 15 | 2 | 4 |
| usr/lib/gcc/i486-linux-gnu/4.2/crtbegin.o | 2 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| usr/lib/gcc/i486-linux-gnu/4.2/crtend.o | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a | 1 | 1 | 0 | 0 | 0 | 62 | 1 | 0 |

usr/lib/crt1.o: PASS.

usr/lib/crt1.o, inferred:

- `_start`

usr/lib/crt1.o, equal (padded):

- `_start`

usr/lib/crt1.o, evidence:

- `_start`

usr/lib/crti.o: PASS. Optional without non-trivial evidence: Only prefix fragments of _init / _fini.

usr/lib/crti.o, inferred:

- `_fini`
- `_init`

usr/lib/crti.o, fragments:

- `_fini`
- `_init`

usr/lib/crti.o, equal, trivial:

- `_fini`

usr/lib/crtn.o: PASS. Optional without non-trivial evidence: Section tail has no named function contribution.

usr/lib/libc_nonshared.a: PASS.

usr/lib/libc_nonshared.a, inferred:

- `__i686.get_pc_thunk.bx`

usr/lib/libc_nonshared.a, equal (padded):

- `__i686.get_pc_thunk.bx`

usr/lib/libc_nonshared.a, equal, trivial:

- `__i686.get_pc_thunk.bx`
- `__libc_csu_fini`

usr/lib/libc_nonshared.a, evidence:

- `__libc_csu_init`
- `__stat`
- `atexit`
- `stat`

usr/lib/gcc/i486-linux-gnu/4.2/crtbegin.o: PASS. Claimed absent: The original uses startup code from the 3.3.6 driver.

usr/lib/gcc/i486-linux-gnu/4.2/crtbegin.o, local, not equal:

- `__do_global_dtors_aux`
- `frame_dummy`

usr/lib/gcc/i486-linux-gnu/4.2/crtbegin.o, inferred:

- `__do_global_dtors_aux`
- `frame_dummy`

usr/lib/gcc/i486-linux-gnu/4.2/crtend.o: PASS. Claimed absent: The original uses startup code from the 3.3.6 driver.

usr/lib/gcc/i486-linux-gnu/4.2/crtend.o, local, not equal:

- `__do_global_ctors_aux`

usr/lib/gcc/i486-linux-gnu/4.2/crtend.o, inferred:

- `__do_global_ctors_aux`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a: PASS. Claimed absent: No non-trivial archive function is linked; undefined dynamic 64-bit helpers are reported separately. Undefined 64-bit helpers in .dynsym: __udivdi3, __umoddi3.

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, inferred:

- `__i686.get_pc_thunk.bx`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, equal (padded):

- `__i686.get_pc_thunk.bx`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, equal, trivial:

- `__i686.get_pc_thunk.bx`
## dice-py-linux-ia32

Original SHA-256: `5ada3455f6e2a4db163234cec9beb04f2c52e5991b78ab4abd6b5c84551b8129`.

C++ library linkage: dynamic. Defined matching runtime symbols: none. Dynamic dependencies: libstdc++.so.5.

| Piece | Found | Equal | Different | Local, not equal | Ambiguous | Absent | Equal, trivial | Evidence |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| usr/lib/crti.o | 2 | 2 | 0 | 0 | 0 | 0 | 1 | 0 |
| usr/lib/crtn.o | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| usr/lib/libc_nonshared.a | 4 | 4 | 0 | 0 | 0 | 17 | 2 | 2 |
| usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o | 3 | 1 | 0 | 2 | 0 | 0 | 1 | 0 |
| usr/lib/gcc/i486-linux-gnu/4.2/crtendS.o | 2 | 1 | 0 | 1 | 0 | 0 | 1 | 0 |
| usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a | 2 | 2 | 0 | 0 | 0 | 61 | 2 | 0 |

usr/lib/crti.o: PASS. Optional without non-trivial evidence: Only prefix fragments of _init / _fini.

usr/lib/crti.o, inferred:

- `_fini`
- `_init`

usr/lib/crti.o, fragments:

- `_fini`
- `_init`

usr/lib/crti.o, equal, trivial:

- `_fini`

usr/lib/crtn.o: PASS. Optional without non-trivial evidence: Section tail has no named function contribution.

usr/lib/libc_nonshared.a: PASS.

usr/lib/libc_nonshared.a, inferred:

- `__i686.get_pc_thunk.bx`

usr/lib/libc_nonshared.a, equal, trivial:

- `__i686.get_pc_thunk.bx`
- `__stack_chk_fail_local`

usr/lib/libc_nonshared.a, evidence:

- `fstat64`
- `stat64`

usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o: PASS. Claimed absent: The original uses startup code from the 3.3.6 driver.

usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o, local, not equal:

- `__do_global_dtors_aux`
- `frame_dummy`

usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o, inferred:

- `__do_global_dtors_aux`
- `__i686.get_pc_thunk.bx`
- `frame_dummy`

usr/lib/gcc/i486-linux-gnu/4.2/crtbeginS.o, equal, trivial:

- `__i686.get_pc_thunk.bx`

usr/lib/gcc/i486-linux-gnu/4.2/crtendS.o: PASS. Claimed absent: The original uses startup code from the 3.3.6 driver.

usr/lib/gcc/i486-linux-gnu/4.2/crtendS.o, local, not equal:

- `__do_global_ctors_aux`

usr/lib/gcc/i486-linux-gnu/4.2/crtendS.o, inferred:

- `__do_global_ctors_aux`
- `__i686.get_pc_thunk.bx`

usr/lib/gcc/i486-linux-gnu/4.2/crtendS.o, equal, trivial:

- `__i686.get_pc_thunk.bx`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a: PASS. Claimed absent: No non-trivial archive function is linked; undefined dynamic 64-bit helpers are reported separately. Undefined 64-bit helpers in .dynsym: none.

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, inferred:

- `__i686.get_pc_thunk.bx`
- `__i686.get_pc_thunk.cx`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, equal (padded):

- `__i686.get_pc_thunk.cx`

usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a, equal, trivial:

- `__i686.get_pc_thunk.bx`
- `__i686.get_pc_thunk.cx`
