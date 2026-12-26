# K2XPC for ARM64 Linux

**English** · [Português](README.pt-BR.md)

A native ARM64 Linux build of [K2XPC](https://github.com/dodoflump/K2XPC) by dodoflump, which plays **Killzone 2** from your own copy of the game.
No FEX, no Proton, no PS3 emulator.

**Unofficial and in beta: expect bugs.** Please report problems of this build here, not to the K2XPC project.

> Nothing of the game is included, downloaded or decrypted. You need your own copy.

## What you need

- An ARM64 Linux device with a **Snapdragon 8 Gen 1 or newer** (ARMv8.4) and a Vulkan driver (Mesa Turnip on Adreno), with glibc 2.38 or newer.
- About 300 MB of free space, plus the game files.
- Your own Killzone 2: Europe (BCES00081), USA (BCUS98116) or Asia (BCAS20066), in the formats below.

## Supported files

Everything has to be **decrypted already**, with your own tools.

| What | Supported format | Needed? |
|---|---|---|
| The game | A **folder** that holds `PS3_GAME`, or a decrypted **`.iso`** (since 1.1.0.1) | Yes |
| Update 1.29 | A folder with `USRDIR/EBOOT.elf` | Yes |
| Update 1.28's data | `added_data_ps3.psarc` and `patch_data_ps3` | Yes (the Asian version uses its own) |
| DLC map packs | `dlc_1_data_ps3.psarc`, `dlc_2_data_ps3.psarc`, `dlc_3_data_ps3.psarc` | Optional |

| Not supported | What to do |
|---|---|
| Encrypted `.iso` | Decrypt it first |
| `.pkg` | Extract it first |
| `.zip`, `.rar`, `.7z` | Unpack them first |
| `EBOOT.BIN` | Decrypt it and save it as `EBOOT.elf` |
| `.edat` that is still encrypted | Decrypt it to `.psarc` |

Do not unpack the `.psarc` files: they are used as they are. An `.iso` is read directly, without being unpacked, so it takes no extra space. It needs FUSE (`fusermount3`), which nearly every Linux has.

An example of the folder. The names of the outer folders do not matter:

```
UPDATE AND GAME DATA HERE/
├── my game.iso                 (or a folder with PS3_GAME in it)
└── BCUS98116/
    └── USRDIR/
        ├── EBOOT.elf
        ├── added_data_ps3.psarc
        ├── patch_data_ps3
        └── dlc_1_data_ps3.psarc    (optional)
```

## Install

1. Download `K2XPC-aarch64.AppImage` from the [Releases page](../../releases/latest) and make it executable: `chmod +x K2XPC-aarch64.AppImage`
2. Start it once. It makes `~/K2XPC` with the folder `UPDATE AND GAME DATA HERE`.
3. Put your game files there and press **SCAN AGAIN**, or use **CHOOSE FOLDER** if they are somewhere else (an SD card, for example). The screen shows what was found and what is missing.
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
