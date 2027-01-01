# build.sh <source without .c> <output.dll> [-D...] : a module with the machine and the drawing of Kirby 64 beside it
set -e; LL=${LLVM:?set LLVM to the folder of clang.exe}; LL=$(cygpath "$LL"); R=$(cygpath -m "$(cd "$(dirname "$0")/.." && pwd)"); S="$1"; O=$(cygpath -m "$2"); shift 2; T="$O.d"; mkdir -p "$T"
B="--target=x86_64-pc-windows-msvc -O2 -Wall -Wno-unused -Wno-unused-function -ffreestanding -fno-builtin -nostdlibinc"; I="$($LL/clang.exe -print-resource-dir | tr '\\' '/')/include"
$LL/clang.exe $B -isystem $R/src/lib -isystem "$I" -c $R/src/k64.c -o "$T/m.obj"; $LL/clang.exe $B -isystem $R/src/lib -isystem "$I" -c $R/src/k64_draw.c -o "$T/d.obj"
$LL/clang.exe $B -isystem "$I" "$@" -c $R/src_dx/$S.c -o "$T/w.obj"
MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 "$T/w.obj" "$T/m.obj" "$T/d.obj" ${KLIB:?set KLIB to the kernel.lib that the setup makes} "/out:$O"
rm -rf "$T" "${O%.dll}.lib"; ls -la "$O"
