# build.sh <output folder> : star_whispy.dll
LL=/c/Games/KirbyRedream/deps/llvm/bin; F=${FIGHT:-C:/Games/StarAllies/fight}; O=$(cygpath -m $1); cd "$F"
$LL/clang.exe --target=x86_64-pc-windows-msvc $DEFS -O2 -Wall -Wno-unused -ffreestanding -nostdlibinc -isystem "$($LL/clang.exe -print-resource-dir)/include" -c $F/star_whispy.c -o $O/sw.obj && MSYS2_ARG_CONV_EXCL='*' $LL/lld-link.exe /dll /noentry /nodefaultlib /machine:x64 $O/sw.obj C:/Games/StarAllies/fight/k.lib /out:$O/star_whispy.dll && ls -la $1/star_whispy.dll
