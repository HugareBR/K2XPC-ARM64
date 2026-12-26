# K2XPC on ARM64 Linux

The Linux version (STEAMDECK.md) built natively for ARM64: no FEX, Box64 or Proton. The PPU and SPU recompilers are the same; what they write is compiled for ARM.

| Part | Where |
|---|---|
| x86 vector code on ARM: SIMDe, floating point and shifts, taken from K2XMac by sub0x0ne | `linux/arm`, `runtime/include/kz/arm_fp.h`, `arm_spu_dp.h`, `spu_ops.h` |
| Memory order: the game's loads and stores are acquire and release, DMA has fences, `isync` is a fence | `ppu_ops.h`, `reservation.h`, `spu_context.h`, `spu.cpp`, `tools/ppurecomp/emit.cpp` |
| Fibers and faults | `linux/src/winlite.cpp` |
| The game module's trampolines | `linux/game/exports.py` |
| Depth bias on Adreno | `runtime/src/gpu/state.cpp` |
| Decrypted `.iso` files, shown as a read-only folder through FUSE | `linux/include/iso_open.inc`, `tests/iso/test.cpp` |

Everything is built with `-march=armv8.4-a`: Snapdragon 8 Gen 1 and newer. `AppRun` says so on an older processor.

Versions have four numbers: the first three are K2XPC's, the fourth counts the ARM64 releases (`linux/ninja_arm.py`).

## Building the AppImage

On ARM64 Ubuntu 24.04, from the root of the tree, with clang-19, lld-19, llvm-19, ninja, cmake, glslc, patchelf, python3-pil and the development files of FreeType, fontconfig, libpng, Vulkan and what SDL 3 wants:

1. `build/deps`: `simde` (0.8.2) and `spirv/include` (SPIRV-Headers vulkan-sdk-1.4.341.0).
2. `build/rel/deps`: `sdl` (SDL 3.4.20, shared), `vkinc` (Vulkan headers 1.4.341), `ffmpeg` (7.1.1). FFmpeg gets the line `OBJS += aom_film_grain.o` at the end of `libavcodec/Makefile` and
   `./configure --cc=clang-19 --disable-everything --disable-programs --disable-doc --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale --disable-swresample --disable-postproc --disable-autodetect --disable-static --enable-shared --enable-decoder=h264 --enable-parser=h264`
3. `KZ_RELEASE=1 KZ_OUT=build/rel/out python3 linux/ninja_arm.py && ninja -f build/rel/out/build.ninja`
4. `python3 linux/tools/icon.py runtime/res/k2xpc_1024.png build/rel/icon.png 256; bash linux/appdir_arm.sh`
5. `mksquashfs build/rel/AppDir a.squashfs -all-root -comp zstd -Xcompression-level 19 -b 256K -no-xattrs`, behind the AppImage project's `runtime-aarch64`.

The AppImage brings clang, lld, Python and the few C and C++ headers the game's code asks for (`sdk/sysroot`), so nothing has to be installed.
