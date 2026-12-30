# build.sh <output.dll> [-D...] : the boss hub
LL=/c/Games/KirbyRedream/deps/llvm/bin; O=$(cygpath -m "$1"); shift; cd "$(dirname "${BASH_SOURCE[0]}")"
$LL/clang.exe --target=x86_64-pc-windows-msvc "$@" -O2 -Wall -Wno-unused -ffreestanding -fno-builtin -nostdlibinc -isystem "$($LL/clang.exe -print-resource-dir)/include" -c hub.c -o $O.obj && MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 $O.obj C:/Games/StarAllies/fight/k.lib "/out:$O" && rm -f $O.obj "${O%.dll}.lib" && ls -la "$O"
