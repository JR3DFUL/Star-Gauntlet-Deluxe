# build.sh <output.dll> [-D...] : the bosses of Kirby's Dream Land 3 (1997) in Deluxe. src/ (the original's machine and module) is one compile unit, host/dl3_host.c the other. -DSHIP: without test parts. With a name that ends in .obj: only the first unit, to see what it needs from outside
set -e; LL=/c/Games/KirbyRedream/deps/llvm/bin; R=$(cygpath -m "$(cd "$(dirname "$0")/.." && pwd)"); O=$(cygpath -m "$1"); shift; T="$O.d"; mkdir -p "$T"
F="--target=x86_64-pc-windows-msvc -O2 -Wall -Wno-unused -Wno-unused-function -ffreestanding -fno-builtin -nostdlibinc -isystem $($LL/clang.exe -print-resource-dir | tr '\\' '/')/include"
printf '#include "%s/src/snes.c"\n#include "%s/src/dl3.c"\n' $R $R > "$T/machine.c"
$LL/clang.exe $F -c "$T/machine.c" -o "$T/m.obj"
case "$O" in *.obj) mv "$T/m.obj" "$O"; rm -rf "$T"; $LL/llvm-nm.exe "$O" | grep " [UDBdb] " || echo "nothing from outside, nothing that changes"; ls -la "$O"; exit;; esac
$LL/clang.exe $F "$@" -c $R/src_world/host/dl3_host.c -o "$T/w.obj"
MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 "$T/w.obj" "$T/m.obj" ${KLIB:-C:/Games/DreamLand1/work_p/k/k.lib} "/out:$O"
rm -rf "$T" "${O%.dll}.lib"; ls -la "$O"
