# build.sh <output.dll> [-D...] : the original Kirby in Deluxe's world (dl1_walk.c), with the Game Boy core and the original's outside compiled on their own
LL=${LLVM:-/c/Games/KirbyRedream/deps/llvm/bin}; O=$(cygpath -m "$1"); shift; cd "$(dirname "${BASH_SOURCE[0]}")"; L=""
for f in ../src/gb.c ../src/dl1.c dl1_walk.c; do n=$O.$(basename $f .c).obj; $LL/clang.exe --target=x86_64-pc-windows-msvc "$@" -O2 -Wall -Wno-unused -Wno-unused-function -ffreestanding -fno-builtin -nostdlibinc -isystem "$($LL/clang.exe -print-resource-dir)/include" -c $f -o "$n" || exit 1; L="$L $n"; done
MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 $L ${KLIB:-C:/Games/DreamLand1/work_p/k/k.lib} "/out:$O" && rm -f $L "${O%.dll}.lib" && ls -la "$O"
