# Function match check: gcc336-i386

Lock SHA-256: `7b2d39c0a2694dea592f8c234abcc55c3c54d179ece0e4b89865a7a79e1b8607`.

Image: `recon-gcc336-i386:7b2d39c0a269`. Rootfs SHA-256: `0d737996ad1977035e1020e9095b3a4dea158fd959b85808112428da94573bfa`.

Judge SHA-256: `bada449dc139078d6783189915dec609c42177124f0c892801c37b1fdf51a508`.

base.cpp SHA-256: `2dc220d492c23325d21d51ad55bbc256aaff5b3d32c8e87b2dc3845882f657f6`.

constant.cpp SHA-256: `9c120e6a40369e34844acd3e567658635a264d0d057d8bc19090df930ac22a1b`.

callee.cpp SHA-256: `332c310b4f72bb28cca43321fff596543b5aff54fb296db28e0a28891004c1d7`.

order.cpp SHA-256: `c97462213af093099f95ae7035a05df3ed53b12d659b2b07bf195e9895a03d8a`.

neighbour.cpp SHA-256: `d630b9d9208a071b272207a78c9906aff80f7ff681f26561c64f68227164a487`.

Commands (offline kit container; outputs are never executed):

- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o base.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o constant.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o callee.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o order.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c fixture.cpp -o neighbour.o`
- `g++-3.3 -nostdlib -Wl,-e,match_entry base.o -o program`

Judge command for each object: `match function --program program --object VARIANT.o --all`.

- base compile: PASS.
- constant compile: PASS.
- callee compile: PASS.
- order compile: PASS.
- neighbour compile: PASS.
- link: PASS.
- base verdicts: PASS.
- constant verdicts: PASS.
- callee verdicts: PASS.
- order verdicts: PASS.
- neighbour verdicts: PASS.

## base

- `_Z9incrementi`: exact, 100.00%.
- `match_call`: exact, 100.00%.
- `match_callee_a`: exact, 100.00%.
- `match_callee_b`: exact, 100.00%.
- `match_constant`: exact, 100.00%.
- `match_entry`: exact, 100.00%.
- `match_float`: exact, 100.00%.
- `match_inline_a`: exact, 100.00%.
- `match_inline_b`: exact, 100.00%.
- `match_neighbour_touch`: exact, 100.00%.
- `match_order`: exact, 100.00%.
- `match_private`: exact, 100.00%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

## constant

- `_Z9incrementi`: exact, 100.00%.
- `match_call`: exact, 100.00%.
- `match_callee_a`: exact, 100.00%.
- `match_callee_b`: exact, 100.00%.
- `match_constant`: different, 90.91%.
- `match_entry`: exact, 100.00%.
- `match_float`: exact, 100.00%.
- `match_inline_a`: exact, 100.00%.
- `match_inline_b`: exact, 100.00%.
- `match_neighbour_touch`: exact, 100.00%.
- `match_order`: exact, 100.00%.
- `match_private`: exact, 100.00%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

## callee

- `_Z9incrementi`: exact, 100.00%.
- `match_call`: different, 55.56%.
- `match_callee_a`: exact, 100.00%.
- `match_callee_b`: exact, 100.00%.
- `match_constant`: exact, 100.00%.
- `match_entry`: exact, 100.00%.
- `match_float`: exact, 100.00%.
- `match_inline_a`: exact, 100.00%.
- `match_inline_b`: exact, 100.00%.
- `match_neighbour_touch`: exact, 100.00%.
- `match_order`: exact, 100.00%.
- `match_private`: exact, 100.00%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

## order

- `_Z9incrementi`: exact, 100.00%.
- `match_call`: exact, 100.00%.
- `match_callee_a`: exact, 100.00%.
- `match_callee_b`: exact, 100.00%.
- `match_constant`: exact, 100.00%.
- `match_entry`: exact, 100.00%.
- `match_float`: exact, 100.00%.
- `match_inline_a`: exact, 100.00%.
- `match_inline_b`: exact, 100.00%.
- `match_neighbour_touch`: exact, 100.00%.
- `match_order`: different, 66.67%.
- `match_private`: exact, 100.00%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

## neighbour

- `_Z9incrementi`: exact, 100.00%.
- `match_call`: exact, 100.00%.
- `match_callee_a`: exact, 100.00%.
- `match_callee_b`: exact, 100.00%.
- `match_constant`: exact, 100.00%.
- `match_entry`: exact, 100.00%.
- `match_float`: exact, 100.00%.
- `match_inline_a`: exact, 100.00%.
- `match_inline_b`: exact, 100.00%.
- `match_neighbour_touch`: exact, 100.00%.
- `match_order`: exact, 100.00%.
- `match_private`: different, 77.78%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

Match check: PASS.
