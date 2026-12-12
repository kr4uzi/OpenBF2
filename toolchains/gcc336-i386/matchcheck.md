# Function match check: gcc336-i386

Lock SHA-256: `7b2d39c0a2694dea592f8c234abcc55c3c54d179ece0e4b89865a7a79e1b8607`.

Image: `recon-gcc336-i386:7b2d39c0a269`. Rootfs SHA-256: `0d737996ad1977035e1020e9095b3a4dea158fd959b85808112428da94573bfa`.

Judge SHA-256: `1ab6d1e20c8679498e6d208ad49b05ee634979ace99af9542d65747132dfed23`.

base.cpp SHA-256: `f16717c386499627b3053abdad6be8fb754525875ddc298365666052ebcb32a5`.

constant.cpp SHA-256: `8b934aa3aba184733b2d7f8d56a70e9425c008e9c12fc591bce3c44959ece012`.

callee.cpp SHA-256: `85981027cc5536d408c113f4d6778dd7eed69377b570e936835e487183dff1bb`.

order.cpp SHA-256: `920f4c9af442cdb031eb2ff269ce44801a7af3bc6dec134b704979299adec012`.

Commands (offline kit container; outputs are never executed):

- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c base.cpp -o base.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c constant.cpp -o constant.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c callee.cpp -o callee.o`
- `g++-3.3 -O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic -fno-common -c order.cpp -o order.o`
- `g++-3.3 -nostdlib -Wl,-e,match_entry base.o -o program`

Judge command for each object: `match function --program program --object VARIANT.o --all`.

- base compile: PASS.
- constant compile: PASS.
- callee compile: PASS.
- order compile: PASS.
- link: PASS.
- base verdicts: PASS.
- constant verdicts: PASS.
- callee verdicts: PASS.
- order verdicts: PASS.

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
- `match_order`: exact, 100.00%.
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
- `match_order`: exact, 100.00%.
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
- `match_order`: exact, 100.00%.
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
- `match_order`: different, 66.67%.
- `match_static`: exact, 100.00%.
- `match_switch`: exact, 100.00%.
- `match_text`: exact, 100.00%.
- `match_virtual`: exact, 100.00%.

Match check: PASS.
