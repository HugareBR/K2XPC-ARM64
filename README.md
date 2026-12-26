# K2XPC for ARM64 Linux

A native ARM64 Linux build of [K2XPC](https://github.com/dodoflump/K2XPC) by dodoflump, which plays **Killzone 2** from your own copy of the game.
No FEX, no Proton, no PS3 emulator.

**Unofficial and in beta: expect bugs.** Please report problems of this build here, not to the K2XPC project.

> Nothing of the game is included. You need your own copy.

## What you need

- An ARM64 Linux device with a **Snapdragon 8 Gen 1 or newer** (ARMv8.4) and a Vulkan driver (Mesa Turnip on Adreno), with glibc 2.38 or newer.
- Your own Killzone 2 files, exactly as K2XPC needs them: the game, update 1.29 with its decrypted `EBOOT.elf`, and update 1.28's data.
  See [What you need](https://github.com/dodoflump/K2XPC#what-you-need) in the K2XPC README.
  `.iso` files cannot be opened on Linux: copy the files out of them first. K2XPC does not decrypt anything.
- About 300 MB of free space, plus the game files.

## Install

1. Download `K2XPC-aarch64.AppImage` from the [Releases page](../../releases/latest) and make it executable: `chmod +x K2XPC-aarch64.AppImage`
2. Start it once. It makes `~/K2XPC` with the folder `UPDATE AND GAME DATA HERE`.
3. Put your game files there, or use **CHOOSE FOLDER** if they are somewhere else (an SD card, for example).
4. Press **BUILD GAME CODE**. It runs once and takes about 7 minutes on a Snapdragon 8 Elite. Keep the device plugged in and awake.
5. Press **PLAY**. **ADD TO STEAM** puts it in your Steam library for Game Mode.

Saves and settings are in `~/K2XPC/userdata`: back up that folder. With `--play` as launch option the game starts without the setup screen.
**CHECK FOR UPDATES** in the setup screen looks for new versions in this repository.

## Tested on

| Device | System | Result |
|---|---|---|
| AYN Odin 3 (Snapdragon 8 Elite, Adreno 830) | Armada | One 10-minute session in the campaign, mostly steady at 30 fps with the frame limit at 30 |

Not tested: other devices, the whole campaign, Skirmish and the DLC map packs. If it feels slow, lower the resolution and LEVEL OF DETAIL in PC SETTINGS.

## Source

This repository is the source of K2XPC 1.1.0 with the ARM64 changes on top, in commits of their own. What was changed and how to build it: [docs/ARM64.md](docs/ARM64.md).
The original README is [README-K2XPC.md](README-K2XPC.md).

## Credits

- [dodoflump](https://github.com/dodoflump/K2XPC): K2XPC, which is nearly all of this
- [sub0x0ne](https://github.com/sub0x0ne/K2XMac): K2XMac, the source of the ARM vector and floating point code
- [SIMDe](https://github.com/simd-everywhere/simde), SDL 3, FFmpeg, FreeType, LLVM and Python; all licences are inside the AppImage (`k2xpc/licenses`)

K2XPC and K2XMac have no licence file: their code belongs to their authors, and this repository gives no rights to it. If you are one of them and want something changed or taken down, please open an issue.

Killzone is a trademark of Sony Interactive Entertainment. This project is not connected with Sony or Guerrilla Games.
