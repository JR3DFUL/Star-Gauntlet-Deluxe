# build.sh <output.dll> [-D...] : the fights of Dream Land 2 in Deluxe. src/ is one compile unit, star_whispy.c with -DDL2 the other. -DSHIP: without test parts
set -e; LL=/c/Games/KirbyRedream/deps/llvm/bin; O=$(cygpath -m "$1"); shift; R=C:/Games/DreamLand2; T="$O.d"; mkdir -p "$T"
F="--target=x86_64-pc-windows-msvc -O2 -Wall -Wno-unused -Wno-unused-function -ffreestanding -fno-builtin -nostdlibinc -isystem $($LL/clang.exe -print-resource-dir | tr '\\' '/')/include"
printf '#include "%s/src/gb.c"\n#include "%s/src/dl2.c"\n' $R $R > "$T/machine.c"
$LL/clang.exe $F -c "$T/machine.c" -o "$T/m.obj"
$LL/clang.exe $F -DDL2 "$@" -c $R/src_world/host/star_whispy.c -o "$T/w.obj"
MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 "$T/w.obj" "$T/m.obj" ${KLIB:-C:/Games/DreamLand1/work_p/k/k.lib} "/out:$O"
rm -rf "$T" "${O%.dll}.lib"; ls -la "$O"
