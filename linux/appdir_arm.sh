#!/bin/bash
# linux/appdir_arm.sh: lays out the ARM64 AppImage in build/rel/AppDir. Runs in an ARM64 Ubuntu 24.04 (see docs/ARM64.md), after the release build. Nothing of the game goes in.
set -e; D=build/rel/deps O=build/rel/AppDir N=build/rel/out; rm -rf $O; K=$O/k2xpc
mkdir -p $K/{lib,licenses} $K/sdk/{include/kz,game,shaders,arm} $K/tools/{spurecomp,shaders,psarc,versions} $K/toolchain/llvm/{bin,lib} $K/toolchain/python/{bin,lib}
S=llvm-strip-19
cp $N/K2XPC $K/; $S --strip-debug $K/K2XPC; cp $N/ppurecomp $K/tools/; $S --strip-debug $K/tools/ppurecomp; cp tools/ppurecomp/hooks.txt $K/tools/
cp -L $D/sdl/lib/libSDL3.so.0 $D/ffmpeg/lib/libavcodec.so.61 $D/ffmpeg/lib/libavutil.so.59 $K/lib/; $S --strip-unneeded $K/lib/*.so*; patchelf --set-rpath '$ORIGIN' $K/lib/libavcodec.so.61
cp runtime/include/kz/*.h $K/sdk/include/kz/; cp runtime/game/game_module.cpp runtime/game/k2xpc_game.def linux/game/prefix.h $N/gen/exports.cpp $K/sdk/game/; cp runtime/game/shaders/pipelines.k2x $K/sdk/shaders/
cp linux/arm/*.h $K/sdk/arm/; cp -r build/deps/simde/simde $K/sdk/arm/
for f in spurecomp regflow floatrun spu_isa programs analyze; do cp tools/spurecomp/$f.py $K/tools/spurecomp/; done; for f in prepare extract sho; do cp tools/shaders/$f.py $K/tools/shaders/; done; cp tools/psarc/psarc.py $K/tools/psarc/; cp tools/versions/pspatch.py $K/tools/versions/
# a program with the libraries it needs, but for glibc's own
libs() { ldd "$1" | awk '/=> \//{print $3}' | grep -vE '/(libc|libm|libdl|libpthread|librt|ld-linux[^/]*)\.so' | while read -r l; do [ -e "$2/$(basename "$l")" ] || cp -L "$l" "$2/"; done; }
L=/usr/lib/llvm-19; T=$K/toolchain/llvm; cp -L $L/bin/clang $T/bin/clang; cp -L $L/bin/lld $T/bin/ld.lld; for b in clang ld.lld; do libs $L/bin/$([ $b = clang ] && echo clang || echo lld) $T/lib; patchelf --set-rpath '$ORIGIN/../lib' $T/bin/$b; done
for l in $T/lib/*.so*; do patchelf --set-rpath '$ORIGIN' $l; done; mkdir -p $T/lib/clang/19; cp -rL $L/lib/clang/19/include $T/lib/clang/19/
P=$K/toolchain/python; cp -L /usr/bin/python3.12 $P/bin/python3; cp -rL /usr/lib/python3.12 $P/lib/; libs /usr/bin/python3.12 $P/lib; for e in $P/lib/python3.12/lib-dynload/*.so; do libs $e $P/lib; done
(cd $P/lib/python3.12 && rm -rf test idlelib tkinter lib2to3 ensurepip turtledemo turtle.py config-3.12-* pydoc_data unittest sitecustomize.py EXTERNALLY-MANAGED && find . -name __pycache__ -prune -exec rm -rf {} +)
patchelf --set-rpath '$ORIGIN/../lib' $P/bin/python3; for e in $P/lib/python3.12/lib-dynload/*.so; do patchelf --set-rpath '$ORIGIN/../..' $e; done; for l in $P/lib/*.so*; do patchelf --set-rpath '$ORIGIN' $l; done
# the headers of the C and C++ libraries that the game's code asks for, and no others
R=$K/sdk/sysroot; F="-std=c++20 -O2 -march=armv8.4-a -fno-exceptions -fno-rtti -DKZ_GAME_DLL -I$K/sdk/arm -I$K/sdk/include -include $K/sdk/game/prefix.h"
for u in $K/sdk/game/game_module.cpp $K/sdk/game/exports.cpp build/rel/spu_unit.cpp build/rel/ppu_unit.cpp; do case $u in */spu_unit.cpp) printf '#include "kz/spu_ops.h"\n' > $u;; */ppu_unit.cpp) printf '#include "kz/ppu_ops.h"\n' > $u;; esac; clang++-19 $F -M $u | tr ' \\' '\n\n'; done | grep -E '^/' | xargs -n1 realpath -s | grep '^/usr/include/' | sort -u > build/rel/headers.txt
C=$(clang++-19 -v -x c++ -fsyntax-only /dev/null 2>&1 | grep -oE 'c\+\+/[0-9]+' | tail -1); echo "C++ headers: $C"
clang++-19 $F -M build/rel/ppu_unit.cpp | tr ' \\' '\n\n' | grep -E 'include/(aarch64-linux-gnu/)?c\+\+/' | xargs -n1 realpath | sort -u >> build/rel/headers.txt; sort -u -o build/rel/headers.txt build/rel/headers.txt
while read -r h; do case $h in /usr/include/*) t=$R$h; mkdir -p "$(dirname "$t")"; cp -L "$h" "$t";; esac; done < build/rel/headers.txt; echo "headers: $(find $R -type f | wc -l)"
# licences
cp linux/package/licenses/*.txt $K/licenses/; cp linux/package/THIRD_PARTY.arm.txt $K/THIRD_PARTY.txt; cp build/deps/simde/COPYING $K/licenses/SIMDe.txt; cp $D/sdl/share/licenses/SDL3/LICENSE.txt $K/licenses/SDL3.txt
mkdir -p $K/licenses/ubuntu; for l in $(find $K/toolchain -name '*.so*' ! -path '*lib-dynload*' -printf '%f\n' | sort -u) ; do f=$(find /usr/lib/aarch64-linux-gnu /usr/lib/llvm-19/lib -maxdepth 1 -name "$l" | head -1); p=$( (dpkg -S "$f" || dpkg -S "$(readlink -f "$f")" || dpkg -S "/lib${f#/usr/lib}") 2>/dev/null | head -1 | cut -d: -f1); [ -n "$p" ] && cp -L /usr/share/doc/$p/copyright $K/licenses/ubuntu/$p.txt || echo "no licence found: $l"; done
for p in clang-19 lld-19 python3.12-minimal libpython3.12-stdlib libc6-dev libstdc++-14-dev linux-libc-dev; do [ -e /usr/share/doc/$p/copyright ] && cp -L /usr/share/doc/$p/copyright $K/licenses/ubuntu/$p.txt || echo "no licence found: $p"; done
cp linux/package/AppRun.arm $O/AppRun; chmod 755 $O/AppRun; cp linux/package/k2xpc.desktop $O/; cp build/rel/icon.png $O/k2xpc.png; cp $O/k2xpc.png $O/.DirIcon
find $O -name '*.o' -o -name '*.pyc' | head; du -sm $K $K/* | sort -n
