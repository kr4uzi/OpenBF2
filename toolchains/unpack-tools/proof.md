# Toolchain proof: unpack-tools

Lock SHA-256: `ca377b8391d5ef56e7e3f3b87efb4d552661be916d47a12cd537c5aa3574106a`.

Image: `recon-unpack-tools:27ac701efdc1`. Rootfs SHA-256: `ec83d562485840ee18acaf7970cda8ec32829ea22351d141c495f4c51b098a11`.

Identity: PASS. Every lock entry verified (24 downloads).

expect.toml SHA-256: `a769daf64f35fda1cceda96573450befb450e2094e7b96f9cb1999df8ff7cd41`.

- msiextract: PASS; observed `0.106`, expected `0.106`.
- cabextract: PASS; observed `cabextract version 1.11`, expected `cabextract version 1.11`.
- 7z: PASS; observed `7-Zip 25.01 (x86) : Copyright (c) 1999-2025 Igor Pavlov : 2025-08-03`, expected `7-Zip 25.01 (x86)`.

Compiler-owned code: NOT APPLICABLE (tool image).
