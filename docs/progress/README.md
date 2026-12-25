# Reconstruction dashboards

**43 binaries** · 1 with function measurements · 0 with linked-image comparisons · 73,524,203 executable section bytes

| Target set | Binaries measured | Verified bytes | Executable bytes | Verified share | Windows object estimate |
| --- | ---: | ---: | ---: | ---: | ---: |
| Retail | 1 / 23 | 1,459,086 | 39,588,246 | 3.69% | 3,607 |
| Editor and plugins | 0 / 20 | 0 | 33,935,957 | 0.00% | 4,050 |

The `_r` reference builds contribute no targets, bytes or objects to these totals.

Select a binary to see its measurements, original identity and open checks. A dash means the comparison is unavailable. The project bar uses executable section bytes. Individual function percentages use unique function bytes.

[Measurement rules and commands](../progress.md) · [Public counts](data.json) · [Project](../../README.md)

## Translation units

![Unit verdicts and inventory](progress_units.svg)

The 39 Windows binaries report 7,657 C/C++ objects. These estimates stay outside the completion ratio. Unit counts are unknown for 2 binaries.

**Measured partial units** · 485. A partial unit has at least one exact function from mapped production source. Partial units receive no completion credit.

The [`_r` builds](../../targets/editor-units.json) provide reference evidence for 11 retail binaries. Source identities remain unresolved for all 2,037 reference objects.

## Linux IA-32

| Binary | File bytes | Executable bytes | Exact function symbols | Exact function bytes | Translation units | Raw image agreement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [libaidll.so](aidll-linux-ia32.md) | 6,461,321 | 3,293,388 | — | — | 483 scopes, unmeasured | — |
| [bf2](bf2-linux-ia32.md) | 16,042,193 | 8,610,604 | 17,810 / 48,734 | 1,459,086 / 8,281,113 (17.62%) | 5 / 786 complete, 485 partial | — |

## Windows IA-32

| Binary | File bytes | Executable bytes | Exact function symbols | Exact function bytes | Translation units | Raw image agreement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [AIDLL_w32ded.dll](aidll-w32ded.md) | 2,977,792 | 2,534,369 | — | — | 431 objects (estimate) | — |
| [Bf2_w32ded.exe](bf2-w32ded.md) | 4,980,736 | 3,677,235 | — | — | 663 objects (estimate) | — |
| [Memory_w32ded.dll](memory-w32ded.md) | 40,960 | 13,130 | — | — | 19 objects (estimate) | — |
| [BF2VoipServer_w32ded.exe](voip-server-w32ded.md) | 618,496 | 518,804 | — | — | 65 objects (estimate) | — |
| [BF2VoipServer_w32ded.dll](voip-server-w32ded-dll.md) | 655,360 | 525,292 | — | — | 63 objects (estimate) | — |
| [AIDLL.dll](aidll-client.md) | 1,507,328 | 1,216,995 | — | — | 431 objects (estimate) | — |
| [BF2.exe](bf2-client.md) | 6,556,160 | 4,706,843 | — | — | 1,031 objects (estimate) | — |
| [Memory.dll](memory-client.md) | 40,960 | 13,130 | — | — | 19 objects (estimate) | — |
| [BF2VoipServer.exe](voip-server.md) | 196,608 | 138,117 | — | — | 65 objects (estimate) | — |
| [BF2VoipServer.dll](voip-server-dll.md) | 204,288 | 131,322 | — | — | 63 objects (estimate) | — |
| [BF2Audio.dll](bf2-audio.md) | 307,200 | 226,154 | — | — | 51 objects (estimate) | — |
| [CoreDLL.dll](core-dll.md) | 3,584 | 748 | — | — | 8 objects (estimate) | — |
| [PCRegExp.dll](pc-regexp.md) | 77,824 | 43,354 | — | — | 21 objects (estimate) | — |
| [RendDX9.dll](renddx9.md) | 2,555,392 | 1,937,876 | — | — | 237 objects (estimate) | — |
| [SwiffPlayer.dll](swiff-player.md) | 1,036,288 | 876,541 | — | — | 123 objects (estimate) | — |
| [TextureAtlasBuilder.dll](texture-atlas-builder.md) | 270,336 | 106,388 | — | — | 22 objects (estimate) | — |
| [BF2ServerLauncher.exe](bf2-server-launcher.md) | 905,216 | 695,040 | — | — | 128 objects (estimate) | — |
| [BF2VoiceSetup.exe](bf2-voice-setup.md) | 196,608 | 115,588 | — | — | 70 objects (estimate) | — |
| [FireWallDLL.dll](firewall-dll.md) | 49,152 | 28,036 | — | — | 97 objects (estimate) | — |

## Linux AMD64

| Binary | File bytes | Executable bytes | Exact function symbols | Exact function bytes | Translation units | Raw image agreement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [libaidll.so](aidll-linux-amd64.md) | 7,022,706 | 2,709,998 | — | — | Unknown | — |
| [bf2](bf2-linux-amd64.md) | 18,108,271 | 7,469,294 | — | — | Unknown | — |

## Windows IA-32 editor

| Binary | File bytes | Executable bytes | Exact function symbols | Exact function bytes | Translation units | Raw image agreement |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [BF2Editor.exe](bf2-editor.md) | 1,380,352 | 969,962 | — | — | 150 objects (estimate) | — |
| [EditorAIDLL.dll](editor-aidll.md) | 3,014,656 | 2,585,537 | — | — | 421 objects (estimate) | — |
| [BF2EditorAudio.dll](editor-audio.md) | 315,392 | 235,466 | — | — | 49 objects (estimate) | — |
| [EditorEngine.dll](editor-engine.md) | 10,641,408 | 8,572,367 | — | — | 879 objects (estimate) | — |
| [EditorMemory.dll](editor-memory.md) | 40,960 | 16,346 | — | — | 19 objects (estimate) | — |
| [P4Wrapper.dll](editor-p4-wrapper.md) | 430,080 | 189,277 | — | — | 284 objects (estimate) | — |
| [EditorPCRegExp.dll](editor-pc-regexp.md) | 65,536 | 37,540 | — | — | 18 objects (estimate) | — |
| [AnimationEditor.dll](editor-plugin-animation.md) | 1,286,144 | 981,391 | — | — | 135 objects (estimate) | — |
| [Backup.dll](editor-plugin-backup.md) | 880,640 | 700,351 | — | — | 85 objects (estimate) | — |
| [ConsoleUI.dll](editor-plugin-console-ui.md) | 958,464 | 745,439 | — | — | 91 objects (estimate) | — |
| [Import.dll](editor-plugin-import.md) | 901,120 | 710,287 | — | — | 86 objects (estimate) | — |
| [LevelEditor.dll](editor-plugin-level.md) | 1,548,288 | 1,152,127 | — | — | 151 objects (estimate) | — |
| [MaterialEditor.dll](editor-plugin-material.md) | 1,167,360 | 896,687 | — | — | 124 objects (estimate) | — |
| [ObjectEditor.dll](editor-plugin-object.md) | 1,490,944 | 1,118,911 | — | — | 144 objects (estimate) | — |
| [ProfilerUI.dll](editor-plugin-profiler-ui.md) | 1,052,672 | 810,991 | — | — | 113 objects (estimate) | — |
| [SinglePlayerEditor.dll](editor-plugin-single-player.md) | 9,932,800 | 8,065,823 | — | — | 870 objects (estimate) | — |
| [TerrainEditor.dll](editor-plugin-terrain.md) | 1,359,872 | 1,019,231 | — | — | 139 objects (estimate) | — |
| [EditorRendDX9.dll](editor-renddx9.md) | 6,057,984 | 4,828,993 | — | — | 224 objects (estimate) | — |
| [EditorTextureAtlasBuilder.dll](editor-texture-atlas-builder.md) | 282,624 | 116,836 | — | — | 22 objects (estimate) | — |
| [BF2EditorVoipServer.dll](editor-voip-server.md) | 266,240 | 182,395 | — | — | 46 objects (estimate) | — |
