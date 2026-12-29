# Where everything comes from

## In this repository

| Part | Origin | Licence |
|---|---|---|
| `src/`, `include/`, `tools/`, `docs/`, `build.py`, `play.py`, except as below | written for this project; many files follow the Banjo-Kazooie decompilation and say which part of it | GPL-3.0 ([LICENSE](LICENSE)) |
| `src/kazooie_enemies/decomp/` | copied from the [Banjo-Kazooie decompilation](https://github.com/n64decomp/banjo-kazooie), with small changes | CC0-1.0 ([text](licenses/CC0-1.0.txt)) |
| `patches/banjo-tooie-recompiled.patch` | changes to [Banjo-Tooie: Recompiled](https://github.com/Vidanox/BanjoTooieRecompiled); its unchanged lines are from there | GPL-3.0 |
| `patches/lib/rt64.patch` | changes to [RT64](https://github.com/rt64/rt64); its unchanged lines are from there | MIT, as RT64 |
| `src/kazooie_randomizer/tables.cpp` | worked out from the [Banjo-Tooie world for Archipelago](https://github.com/jjjj12212/Archipelago-BanjoTooie) by g0goTBC, Austin and jjjj12212, and from the Banjo-Kazooie decompilation | MIT (text in the file), CC0-1.0 |
| `docs/logo.png`, `docs/badge.png`, `assets/icon.ico` | this project's fan logos, lettered in the style of Rare's original logos | see below |

The logos only imitate that style for a fan project. The GPL doesn't cover any rights that
Rare or Microsoft have in the original logos and names. This project isn't affiliated with
or approved by them.

`assets/menu.png` is the launcher picture of Banjo-Tooie: Recompiled (GPL-3.0) with this
project's logo in place of its own. What is said above about the logos holds for it too, and
for the characters it shows.

CC0 lets anyone reuse the decompilers' work, also inside a GPL project. It only covers
their own rights: the decompilation reconstructs the original game's code, and its authors
can't give away rights that the game's owners may have in that. Every project built on a
decompilation shares this limit.

## Downloaded by `build.py`, not in this repository

| Project | Licence |
|---|---|
| [Banjo-Tooie: Recompiled](https://github.com/Vidanox/BanjoTooieRecompiled) | GPL-3.0 |
| [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) | GPL-3.0 |
| [N64Recomp](https://github.com/N64Recomp/N64Recomp) | MIT |
| [RT64](https://github.com/rt64/rt64) | MIT |
| [RecompFrontend](https://github.com/N64Recomp/RecompFrontend) | GPL-3.0, added by its authors in October 2026 directly on top of the version used here, with no other change |
| [SDL2](https://github.com/libsdl-org/SDL) (on Windows) | zlib |

### What Banjo-Tooie: Recompiled took from others

| Project | What | Licence |
|---|---|---|
| [BanjoRecomp](https://github.com/BanjoRecomp/BanjoRecomp) | the structure it follows, code in its `main.cpp`, and its menu assets | GPL-3.0 |
| [Banjo-Tooie decompilation](https://github.com/Mr-Wiseguy/banjo-tooie) | the symbol and relocation tables in its `decomp/` | no licence file |
| [PromptFont](https://shinmera.com/projects/promptfont) by Yukari "Shinmera" Hafner, with parts by Severin Meyer | button icons | SIL Open Font License 1.1 |
| [Lato](https://www.latofonts.com/) by Łukasz Dziedzic | font | SIL Open Font License 1.1 |
| [Noto Emoji](https://github.com/googlefonts/noto-emoji) by Google | font | SIL Open Font License 1.1 |
| Suplexmentary Comic NC by NipCen (Jayvee D. Enaguas) | menu font, not used by KazooieTooie | "All rights reserved" |

### Libraries that come with those projects

Not all of them end up in the finished program. Some are only used on one system or while building.

| Comes with | Library and licence |
|---|---|
| N64Recomp | [ELFIO](https://github.com/serge1/ELFIO) (MIT), [{fmt}](https://github.com/fmtlib/fmt) (MIT), [rabbitizer](https://github.com/Decompollaborate/rabbitizer) (MIT), [sljit](https://github.com/zherczeg/sljit) (BSD-2-Clause), [toml++](https://github.com/marzer/tomlplusplus) (MIT) |
| N64ModernRuntime | [concurrentqueue](https://github.com/cameron314/concurrentqueue) (BSD-2-Clause or Boost), [JSON for Modern C++](https://github.com/nlohmann/json) (MIT), [miniz](https://github.com/richgel999/miniz) (MIT), [o1heap](https://github.com/N64Recomp/o1heap) (MIT), [sse2neon](https://github.com/DLTcollab/sse2neon) (MIT), [xxHash](https://github.com/Cyan4973/xxHash) (BSD-2-Clause) |
| RecompFrontend | [FreeType](https://github.com/ubawurinna/freetype-windows-binaries) (FreeType License or GPL-2.0), [GamepadMotionHelpers](https://github.com/JibbSmart/GamepadMotionHelpers) (MIT), [LunaSVG](https://github.com/sammycage/lunasvg) (MIT), [RmlUi](https://github.com/mikke89/RmlUi) (MIT), [SlotMap](https://github.com/SergeyMakeev/SlotMap) (MIT) |
| RT64 | [ddspp](https://github.com/redorav/ddspp) (MIT), [Dear ImGui](https://github.com/ocornut/imgui) (MIT), [hlsl++](https://github.com/redorav/hlslpp) (MIT), [Im3d](https://github.com/john-chapman/im3d) (MIT), [ImPlot](https://github.com/epezent/implot) (MIT), JSON for Modern C++ (MIT), miniz (MIT), [Native File Dialog Extended](https://github.com/btzy/nativefiledialog-extended) (zlib), plainargs (public domain), [plume](https://github.com/renderbag/plume) (MIT), [re-spirv](https://github.com/rt64/re-spirv) (MIT), [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross) (Apache-2.0), [stb](https://github.com/nothings/stb) (MIT or public domain), xxHash (BSD-2-Clause), [Zstandard](https://github.com/facebook/zstd) (BSD-3-Clause or GPL-2.0) |
| RT64, with terms of their own | [DirectX Shader Compiler](https://github.com/microsoft/DirectXShaderCompiler) (as [binaries](https://github.com/rt64/dxc-bin)), [Intel XeSS](https://github.com/intel/xess), utf8conv by Giovanni Dicanio, and plugin headers from [Mupen64Plus](https://github.com/mupen64plus/mupen64plus-core) (GPL-2.0) and Project64 |
| plume and re-spirv | [D3D12 Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/D3D12MemoryAllocator) (MIT), [SPIRV-Headers](https://github.com/KhronosGroup/SPIRV-Headers) (MIT), [volk](https://github.com/zeux/volk) (MIT), [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator) (MIT), [Vulkan-Headers](https://github.com/KhronosGroup/Vulkan-Headers) (Apache-2.0 or MIT) |

### The finished program

The Windows download holds the program, `SDL2.dll`, `dxcompiler.dll`, `dxil.dll`, the fonts and
menu pictures, and the licence texts of what is compiled in. Know that:
- the whole is under GPL-3.0. Its source is this repository at the tag of that release, with what `build.py` downloads;
- it contains `RecompiledFuncs/`, which Banjo-Tooie: Recompiled generated from the game and publishes itself, in its source and its downloads. The GPL can't cover rights that the game's owners have in that;
- the menu font `Suplexmentary Comic NC.ttf` may not be passed on, so the menu uses Lato and the download leaves that file out. If you share a program you built, take it out of `assets/`.
