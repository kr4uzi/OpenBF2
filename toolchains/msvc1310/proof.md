# Toolchain proof: msvc1310

Lock SHA-256: `10e309687a0d86acc7501e830f2b7c5f56f840d3707cf133078cb5349a05ef5b`.

Image: `recon-msvc1310:1544b8a624fe`. Rootfs SHA-256: `c95a72b0c57b18a95c0f68bd7d91aea99dd1edef73bd9a716fbe24e33123907d`.

Identity: PASS. Every lock entry verified (195 downloads); every media-lock line verified (1746 files).

expect.toml SHA-256: `5e2772f2978c49ac02e383b08ddf06e42f2d889dcfac07111f0043f996e44971`.

media.lock SHA-256: `a996d48ebf909f2d6cd0366b2d89e314629b53aab2c3194ef7a5e10b9c3837b4`.

- cl.exe (stderr): PASS; observed `Microsoft (R) 32-bit C/C++ Optimizing Compiler Version 13.10.3077 for 80x86`, expected `Microsoft (R) 32-bit C/C++ Optimizing Compiler Version 13.10.3077 for 80x86`.
- ml.exe (stderr): PASS; observed `Microsoft (R) Macro Assembler Version 7.10.3077`, expected `Microsoft (R) Macro Assembler Version 7.10.3077`.
- lib.exe (stdout): PASS; observed `Microsoft (R) Library Manager Version 7.10.3077`, expected `Microsoft (R) Library Manager Version 7.10.3077`.
- link.exe (stdout): PASS; observed `Microsoft (R) Incremental Linker Version 7.10.3077`, expected `Microsoft (R) Incremental Linker Version 7.10.3077`.
- c @comp.id: PASS; observed `(95, 3077)`, expected `(95, 3077)`.
- c++ @comp.id: PASS; observed `(96, 3077)`, expected `(96, 3077)`.
- asm @comp.id: PASS; observed `(15, 3077)`, expected `(15, 3077)`.
- bf2-client build-tool records: PASS; observed `[(1, 0), (15, 3077), (25, 9210), (90, 3077), (93, 2067), (93, 2179), (93, 3077), (93, 4035), (94, 3052), (95, 3077), (95, 4035), (96, 3077), (96, 4035), (105, 2067), (147, 21022)]`, expected `[(15, 3077), (90, 3077), (95, 3077), (96, 3077)]`.
- bf2-w32ded build-tool records: PASS; observed `[(1, 0), (15, 3077), (25, 9210), (90, 3077), (93, 2067), (93, 2179), (93, 3077), (94, 3052), (95, 3077), (96, 3077), (105, 2067)]`, expected `[(15, 3077), (90, 3077), (95, 3077), (96, 3077)]`.

Original bf2-client SHA-256: `2f08d8fced27d8512fc0d0681c33a0eb066947af08d156b191744cc89f4ac257`.

Original bf2-w32ded SHA-256: `6707351b6ecb35198725c69f76dff30edb2c0783745a664b349605e197f7edae`.

Compiler-owned code: PASS.

## bf2-client

Original SHA-256: `2f08d8fced27d8512fc0d0681c33a0eb066947af08d156b191744cc89f4ac257`.

Import library: `lib/kernel32.lib`; SHA-256: `4c6f8667c02e990c496b1054429e01f3d7d1160323ac46b7771013ceaa4cb389`.

Entry point: PASS (RVA `0x43d498`).

- ??_Etype_info@@UAEPAXI@Z: ti_inst.obj; size 75; unmasked 55; RVA 0x43d3fc; PASS.
- ??_M@YGXPAXIHP6EX0@Z@Z: ehvecdtr.obj; size 96; unmasked 80; RVA 0x43daac; PASS.
- ?__ArrayUnwind@@YGXPAXIHP6EX0@Z@Z: ehvecdtr.obj; size 93; unmasked 77; RVA 0x43da4e; PASS.
- _WinMainCRTStartup: crtexew.obj; size 511; unmasked 351; RVA 0x43d498; PASS.
- __EH_prolog: ehprolog.obj; size 31; unmasked 31; RVA 0x43d6c0; PASS.
- __SEH_epilog: sehprolg.obj; size 17; unmasked 17; RVA 0x43dbff; PASS.
- __SEH_prolog: sehprolg.obj; size 59; unmasked 55; RVA 0x43dbc4; PASS.
- ___security_init_cookie: seccinit.obj; size 102; unmasked 70; RVA 0x43dc10; PASS.
- __alldiv: lldiv.obj; size 170; unmasked 170; RVA 0x43d950; PASS.
- __alldvrm: lldvrm.obj; size 223; unmasked 223; RVA 0x43d6f0; PASS.
- __allmul: llmul.obj; size 52; unmasked 52; RVA 0x43d7d0; PASS.
- __allshl: llshl.obj; size 31; unmasked 31; RVA 0x43d6a0; PASS.
- __allshr: llshr.obj; size 33; unmasked 33; RVA 0x43da20; PASS.
- __aulldiv: ulldiv.obj; size 104; unmasked 104; RVA 0x43d8d0; PASS.
- __chkstk: chkstk.obj; size 61; unmasked 61; RVA 0x43d3b0; PASS.
- __ftol2: ftol2.obj; size 117; unmasked 117; RVA 0x43d84c; PASS.
- __onexit: atonexit.obj; size 38; unmasked 18; RVA 0x43d454; PASS.
- _report_failure: secchk.obj; size 48; unmasked 32; RVA 0x43d80a; PASS.

Cross-references: equal 9, different 0, imports equal 21, imports different 0, not checked 41.
Import: __imp__GetModuleHandleA@4: expected ('KERNEL32.dll', 'GetModuleHandleA') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetModuleHandleA').
Import: __imp____set_app_type: expected ('MSVCR71.dll', '__set_app_type') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__set_app_type').
Import: __imp____p__fmode: expected ('MSVCR71.dll', '__p__fmode') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__p__fmode').
Import: __imp____p__commode: expected ('MSVCR71.dll', '__p__commode') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__p__commode').
Import: __imp___adjust_fdiv: expected ('MSVCR71.dll', '_adjust_fdiv') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_adjust_fdiv').
Import: __imp____setusermatherr: expected ('MSVCR71.dll', '__setusermatherr') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__setusermatherr').
Import: __imp____getmainargs: expected ('MSVCR71.dll', '__getmainargs') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__getmainargs').
Import: __imp___acmdln: expected ('MSVCR71.dll', '_acmdln') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_acmdln').
Import: __imp__GetStartupInfoA@4: expected ('KERNEL32.dll', 'GetStartupInfoA') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetStartupInfoA').
Import: __imp__exit: expected ('MSVCR71.dll', 'exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', 'exit').
Import: __imp___cexit: expected ('MSVCR71.dll', '_cexit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_cexit').
Import: __imp___ismbblead: expected ('MSVCR71.dll', '_ismbblead') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_ismbblead').
Import: __imp___exit: expected ('MSVCR71.dll', '_exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_exit').
Import: __imp___c_exit: expected ('MSVCR71.dll', '_c_exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_c_exit').
Import: __imp__GetSystemTimeAsFileTime@4: expected ('KERNEL32.dll', 'GetSystemTimeAsFileTime') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetSystemTimeAsFileTime').
Import: __imp__GetCurrentProcessId@0: expected ('KERNEL32.dll', 'GetCurrentProcessId') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetCurrentProcessId').
Import: __imp__GetCurrentThreadId@0: expected ('KERNEL32.dll', 'GetCurrentThreadId') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetCurrentThreadId').
Import: __imp__GetTickCount@0: expected ('KERNEL32.dll', 'GetTickCount') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetTickCount').
Import: __imp__QueryPerformanceCounter@4: expected ('KERNEL32.dll', 'QueryPerformanceCounter') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'QueryPerformanceCounter').
Import: __imp___onexit: expected ('MSVCR71.dll', '_onexit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_onexit').
Import: __imp__ExitProcess@4: expected ('KERNEL32.dll', 'ExitProcess') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'ExitProcess').

Unclaimed pieces: unique 0, ambiguous 2, absent 46, trivial 22.
Unclaimed unique names: none.

## bf2-w32ded

Original SHA-256: `6707351b6ecb35198725c69f76dff30edb2c0783745a664b349605e197f7edae`.

Import library: `lib/kernel32.lib`; SHA-256: `4c6f8667c02e990c496b1054429e01f3d7d1160323ac46b7771013ceaa4cb389`.

Entry point: PASS (RVA `0x356666`).

- ??_Etype_info@@UAEPAXI@Z: ti_inst.obj; size 75; unmasked 55; RVA 0x35657e; PASS.
- ??_M@YGXPAXIHP6EX0@Z@Z: ehvecdtr.obj; size 96; unmasked 80; RVA 0x356c3d; PASS.
- ?__ArrayUnwind@@YGXPAXIHP6EX0@Z@Z: ehvecdtr.obj; size 93; unmasked 77; RVA 0x356bdf; PASS.
- _WinMainCRTStartup: crtexew.obj; size 511; unmasked 351; RVA 0x356666; PASS.
- __EH_prolog: ehprolog.obj; size 31; unmasked 31; RVA 0x356bc0; PASS.
- __SEH_epilog: sehprolg.obj; size 17; unmasked 17; RVA 0x356d53; PASS.
- __SEH_prolog: sehprolg.obj; size 59; unmasked 55; RVA 0x356d18; PASS.
- ___security_init_cookie: seccinit.obj; size 102; unmasked 70; RVA 0x356caa; PASS.
- __alldiv: lldiv.obj; size 170; unmasked 170; RVA 0x356ac0; PASS.
- __alldvrm: lldvrm.obj; size 223; unmasked 223; RVA 0x3568a0; PASS.
- __allmul: llmul.obj; size 52; unmasked 52; RVA 0x356980; PASS.
- __allshl: llshl.obj; size 31; unmasked 31; RVA 0x356870; PASS.
- __aulldiv: ulldiv.obj; size 104; unmasked 104; RVA 0x3569c0; PASS.
- __chkstk: chkstk.obj; size 61; unmasked 61; RVA 0x356b80; PASS.
- __ftol2: ftol2.obj; size 117; unmasked 117; RVA 0x356a34; PASS.
- __onexit: atonexit.obj; size 38; unmasked 18; RVA 0x3565d6; PASS.
- _report_failure: secchk.obj; size 48; unmasked 32; RVA 0x35660e; PASS.

Cross-references: equal 9, different 0, imports equal 21, imports different 0, not checked 41.
Import: __imp__GetModuleHandleA@4: expected ('KERNEL32.dll', 'GetModuleHandleA') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetModuleHandleA').
Import: __imp____set_app_type: expected ('MSVCR71.dll', '__set_app_type') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__set_app_type').
Import: __imp____p__fmode: expected ('MSVCR71.dll', '__p__fmode') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__p__fmode').
Import: __imp____p__commode: expected ('MSVCR71.dll', '__p__commode') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__p__commode').
Import: __imp___adjust_fdiv: expected ('MSVCR71.dll', '_adjust_fdiv') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_adjust_fdiv').
Import: __imp____setusermatherr: expected ('MSVCR71.dll', '__setusermatherr') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__setusermatherr').
Import: __imp____getmainargs: expected ('MSVCR71.dll', '__getmainargs') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '__getmainargs').
Import: __imp___acmdln: expected ('MSVCR71.dll', '_acmdln') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_acmdln').
Import: __imp__GetStartupInfoA@4: expected ('KERNEL32.dll', 'GetStartupInfoA') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetStartupInfoA').
Import: __imp__exit: expected ('MSVCR71.dll', 'exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', 'exit').
Import: __imp___cexit: expected ('MSVCR71.dll', '_cexit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_cexit').
Import: __imp___ismbblead: expected ('MSVCR71.dll', '_ismbblead') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_ismbblead').
Import: __imp___exit: expected ('MSVCR71.dll', '_exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_exit').
Import: __imp___c_exit: expected ('MSVCR71.dll', '_c_exit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_c_exit').
Import: __imp__GetSystemTimeAsFileTime@4: expected ('KERNEL32.dll', 'GetSystemTimeAsFileTime') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetSystemTimeAsFileTime').
Import: __imp__GetCurrentProcessId@0: expected ('KERNEL32.dll', 'GetCurrentProcessId') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetCurrentProcessId').
Import: __imp__GetCurrentThreadId@0: expected ('KERNEL32.dll', 'GetCurrentThreadId') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetCurrentThreadId').
Import: __imp__GetTickCount@0: expected ('KERNEL32.dll', 'GetTickCount') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'GetTickCount').
Import: __imp__QueryPerformanceCounter@4: expected ('KERNEL32.dll', 'QueryPerformanceCounter') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'QueryPerformanceCounter').
Import: __imp___onexit: expected ('MSVCR71.dll', '_onexit') (from lib/msvcrt.lib), observed ('MSVCR71.dll', '_onexit').
Import: __imp__ExitProcess@4: expected ('KERNEL32.dll', 'ExitProcess') (from lib/kernel32.lib), observed ('KERNEL32.dll', 'ExitProcess').

Unclaimed pieces: unique 0, ambiguous 2, absent 47, trivial 22.
Unclaimed unique names: none.

This proof shows that these pieces of this installation's library are present in the originals; identical pieces in other releases are not excluded. The build-tool records carry the release. It does not identify the compiler code generator. Known-source calibration checks the code generator.

Calibration and DICE code probes remain outstanding.

Link check: PASS.

- link check compile exit: PASS; observed `0`, expected `0`.
- link check link exit: PASS; observed `0`, expected `0`.
- link check object @comp.id: PASS; observed `(95, 3077)`, expected `(95, 3077)`.
- link check PE: PASS; observed `PE`, expected `PE`.
- link check linker version: PASS; observed `7.10`, expected `7.10`.
- link check build-tool 90: PASS; observed `[(1, 0), (15, 3077), (90, 3077), (93, 2179), (93, 3077), (95, 3077), (96, 3077)]`, expected `(90, 3077)`.
- link check build-tool 95: PASS; observed `[(1, 0), (15, 3077), (90, 3077), (93, 2179), (93, 3077), (95, 3077), (96, 3077)]`, expected `(95, 3077)`.
- link check debug PDB name: PASS; observed `Z:\work\link-check.pdb`, expected `Z:\work\link-check.pdb`.
- link check PDB exists: PASS; observed `link-check.pdb`, expected `regular file`.
- link check PDB 7 signature: PASS; observed `b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\x00\x00\x00'`, expected `b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\x00\x00\x00'`.
- link check PDB GUID: PASS; observed `9ad82347a3f9a246be5bc883246706b1`, expected `9ad82347a3f9a246be5bc883246706b1`.
- link check PDB age: PASS; observed `1`, expected `1`.

The link check shows a complete compile, debug-information and link chain. It does not show that an original can be linked identically.
