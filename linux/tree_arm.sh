#!/bin/bash
# linux/tree_arm.sh: lays out build/arm/root, from which K2XPC runs (KZ_TOOLS_ROOT is not needed: it looks beside itself). The compiler and Python are the system's.
set -e; R=build/arm/root; mkdir -p $R/lib $R/sdk/{include/kz,game,shaders,arm} $R/tools/{spurecomp,shaders,psarc,versions} $R/toolchain/llvm/bin $R/toolchain/python/bin
cp -u build/arm/K2XPC $R/; cp -u build/arm/ppurecomp tools/ppurecomp/hooks.txt $R/tools/; cp -uL build/deps/ffmpeg/lib/lib*.so.* $R/lib/
cp -u runtime/include/kz/*.h $R/sdk/include/kz/; cp -u runtime/game/game_module.cpp runtime/game/k2xpc_game.def linux/game/prefix.h $R/sdk/game/; cp -u build/arm/gen/exports.cpp $R/sdk/game/; cp -u runtime/game/shaders/pipelines.k2x $R/sdk/shaders/
cp -u linux/arm/*.h $R/sdk/arm/; cp -ru build/deps/simde/simde $R/sdk/arm/
for f in spurecomp regflow floatrun spu_isa programs analyze; do cp -u tools/spurecomp/$f.py $R/tools/spurecomp/; done; for f in prepare extract sho; do cp -u tools/shaders/$f.py $R/tools/shaders/; done; cp -u tools/psarc/psarc.py $R/tools/psarc/; cp -u tools/versions/pspatch.py $R/tools/versions/
ln -sf /usr/bin/clang /usr/bin/ld.lld $R/toolchain/llvm/bin/; ln -sf /usr/bin/python3 $R/toolchain/python/bin/python3
