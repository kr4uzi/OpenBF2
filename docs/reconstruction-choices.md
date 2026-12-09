# Reconstruction choices

## Uncompressed mipmaps for single-level DXT1 menu pictures

`[CHOSEN, not recovered]` The owner approved an uncompressed destination for this Windows
x64 port path. `Geom/SwiffRender.cpp`'s texture registry uses
`D3DXCreateTextureFromFileInMemoryEx` only with real D3DX on 64-bit Windows, after a
successful image-info query reports DXT1, at most one stored mip level, and width or
height greater than one. It requests A8R8G8B8, managed storage, default dimensions and
filters, and a full mip chain. All other cases retain the simple loader. In particular,
failure of the image-info query still proceeds to that loader and does not introduce a
new failure return or change the later use of image dimensions.

The trigger is Strike at Karkand's `Info/gpm_cq_16_menuMap.png`: despite its extension it
is a 1024x1024 DDS/DXT1 picture with one stored level. Generating the ten missing levels
through the x64 `d3dx9_25.dll` encoder faults at module offset `+0x1667AF`
(`movss xmm0,[r10+rcx*4]`, with `rcx` zero-extended from `0xFFFFFFFF`). Devils Perch's
picture has an identical header and loads successfully; a header match alone does not
explain the fault. The fault does not depend on the game process or on the graphics
device: a minimal program that makes the same four-argument call on this file in a fresh
process (default floating-point control state) faults at the same offset with a hardware
device and with Direct3D's null reference device, while the Devils Perch file loads there
and the 32-bit library loads both files (eleven DXT1 levels). The workaround avoids the
64-bit library's DXT1 encoding.

Retail RendDX9 calls the image-info helper at `0x101BA291`, ignores its result, then calls
the four-argument loader at `0x101BA29C..0x101BA2A0` through `0x101C4AD4`
(IAT `0x101DB4B4`). That loader generates the full chain in the source format where
supported. The deliberate difference is the uncompressed destination format: a
1024x1024 full chain occupies about 5.3 MiB rather than 0.7 MiB in DXT1, excluding
driver overhead. Filtered pixels can differ because the generated levels are no longer
recompressed to DXT1; the top level can differ slightly too, because D3DX decodes it once
instead of the graphics hardware sampling DXT1 blocks. Dimensions, ownership and the
full-chain request stay the same.
There is no protocol or file-format change. 32-bit Windows, graphics seam builds,
macOS and Linux are unaffected.

The pure selection rule lives in `Geom/SwiffTextureLoadPolicy.h` and is checked without
Direct3D by `bf2_swiff_texture_load_policy_check`, registered with CTest and the Windows
`bf2_run_checks` target; it passes on Windows x86 and x64. Validated on Windows x64 with
the real D3DX: without this choice the client ends at `d3dx9_25.dll+0x1667AF` while
loading Strike at Karkand (16 players); with it the level loads, the client joins and a
soldier spawns. The x86 import table is unchanged.

Still exposed, because the cause inside the library is unknown and none of these has been
observed to fault:

- single-level DXT3 and DXT5 pictures through the same loader;
- DXT1 pictures that store more than one level but not the full chain: their missing levels
  are still generated through the retail call;
- texture atlas regeneration from loose source pictures and other renderer loads through
  `D3DXCreateTextureFromFileExA` with a full mip chain; normal play loads cached atlases.

Tracked in [issue 88](https://github.com/kr4uzi/OpenBF2/issues/88).

## Native light perspective arithmetic

Windows keeps the original library call (the seam build, `BF2_GFX_SEAM=ON`, replays it as the other subset platforms do); the accepted measurement and decision are recorded under [Windows light perspective library](native-client-numerics.md#windows-light-perspective-library).
