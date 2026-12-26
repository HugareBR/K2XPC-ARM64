"""linux/ninja_arm.py: writes build/arm/build.ninja, the native ARM64 Linux build (docs/ARM64.md). Run from the root of the tree on an ARM64 Linux with clang, lld, SDL 3, FreeType, fontconfig, libpng and glslc."""
import glob, os, re, subprocess, sys
W = 'dialogs display_sync ds4 launcher profile ps3pad sampler'.split(); O = os.environ.get('KZ_OUT', 'build/arm'); REL = 'KZ_RELEASE' in os.environ; D = 'build/rel/deps' if REL else 'build/deps'; CC = '-19' if REL else ''; os.makedirs(O + '/gen', exist_ok=True)
VERSION = re.search(r'"FileVersion",\s*"([0-9]+\.[0-9]+\.[0-9]+)', open('runtime/res/k2xpc.rc', encoding='utf-8', errors='ignore').read())[1] + '.1'  # the fourth number counts the ARM64 releases of one K2XPC version
subprocess.check_call([sys.executable, 'linux/game/exports.py', 'runtime/game/k2xpc_game.def', O + '/gen', 'aarch64'])
pk = subprocess.check_output(['pkg-config', '--cflags', 'freetype2', 'fontconfig', 'libpng'] + ([] if REL else ['sdl3']), text=True).strip() + (f' -isystem {D}/sdl/include -isystem {D}/vkinc' if REL else '')
CF = (f'-Ilinux/arm -isystem build/deps/simde -isystem {D}/ffmpeg/include -isystem build/deps/spirv/include {pk} -include linux/include/keywords.h -std=c++20 -O2 -g1 -fno-pie -fno-autolink -march=armv8.4-a -ffp-contract=off -fno-strict-aliasing -ffunction-sections -fdata-sections -pthread -Wall '
      '-Wno-format -Wno-unused -Wno-misleading-indentation -Wno-parentheses -Wno-dangling-else -Wno-unknown-pragmas -Wno-ignored-pragmas -Wno-missing-braces -Wno-sign-compare -Wno-reorder-ctor -Wno-char-subscripts -Wno-logical-op-parentheses -Wno-unknown-warning-option -Wno-macro-redefined '
      f'-DKZ_RUNTIME -DK2XPC_LINUX -DK2XPC_VERSION=\\"{VERSION}\\" -Ilinux/include/winlite -Ilinux/include -Iruntime/include -I{O}/gpu')
o = open(O + '/build.ninja', 'w'); p = lambda *a: print(*a, file=o); p('cf =', CF)
p('rule cc\n  command = clang++' + CC + ' $cf $x -MD -MF $out.d -c $in -o $out\n  depfile = $out.d\n  deps = gcc\n  description = $in')
p('rule as\n  command = clang' + CC + ' -c $in -o $out')
p('rule link\n  command = clang++' + CC + ' -fuse-ld=lld' + (' -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL' if REL else '') + ' -no-pie -rdynamic -Wl,--no-dependent-libraries -Wl,--gc-sections -Wl,-z,stack-size=16777216 -Wl,-rpath,\'$$ORIGIN/lib\' -Wl,-rpath-link,' + D + '/ffmpeg/lib $in $libs -o $out\n  description = $out')
p('rule glsl\n  command = cmake -DGLSLC=glslc -DSRC=runtime/src/gpu/glsl -DOUT=$out -P runtime/src/gpu/glsl/make.cmake\n  description = shaders')
p(f'build {O}/gpu/util_shaders.inc: glsl |', ' '.join(glob.glob('runtime/src/gpu/glsl/*')))
os.makedirs(O + '/gpu', exist_ok=True)
def cc(src, x='', to=None):
    ob = f'{O}/obj/{to or src}.o'; p(f'build {ob}: cc {src} |', f'{O}/gpu/util_shaders.inc' if '/gpu/' in src else '')
    if x: p('  x =', x)
    return ob
OB = {f: cc(f) for f in sorted(glob.glob('runtime/src/*.cpp') + glob.glob('runtime/src/gpu/*.cpp')) + sorted(glob.glob('linux/src/*.cpp')) if not (f.startswith('runtime/src/') and f[12:-4] in W)}
LIBS = f'-L{D}/ffmpeg/lib -L{D}/sdl/lib -lavcodec -lavutil -lSDL3 -l:libfreetype.a -l:libpng16.a -l:libbrotlidec.a -l:libbrotlicommon.a -l:libbz2.a -l:libz.a -lvulkan -ldl -lpthread' if REL else '-Lbuild/deps/ffmpeg/lib -lavcodec -lavutil -lSDL3 -lfreetype -lfontconfig -lpng16 -lz -lvulkan -ldl -lpthread'
def link(out, objs, libs=LIBS): p(f'build {out}: link', ' '.join(objs)); p('  libs =', libs)
p(f'build {O}/obj/trampolines.o: as {O}/gen/trampolines.S')
main = cc('runtime/src/main.cpp', '-DK2XPC_GUI', 'main_k2xpc'); rest = [v for k, v in OB.items() if not k.endswith('/main.cpp')]
gpu = [v for k, v in OB.items() if '/gpu/' in k] + [OB['linux/src/' + n] for n in ('winlite.cpp', 'window_thread.cpp', 'canvas.cpp', 'pads.cpp')] + [OB['runtime/src/port_text.cpp']]
link(O + '/K2XPC', [main, O + '/obj/trampolines.o'] + rest)
link(O + '/ppurecomp', [cc(f'tools/ppurecomp/{n}.cpp') for n in ('main', 'emit', 'regs')], '-lpthread')
T = '-Iruntime/src'; host = cc('tests/rsx/host.cpp', T)
link(O + '/rsx_tests', [cc(f'tests/rsx/{n}.cpp', T) for n in ('test', 'programs', 'eval')] + [host] + gpu); link(O + '/post_tests', [cc('tests/post/test.cpp', T), host] + gpu)
p(f'build app: phony {O}/K2XPC {O}/ppurecomp'); p(f'build tests: phony {O}/rsx_tests {O}/post_tests'); p('default app'); o.close()
