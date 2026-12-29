#!/bin/bash
# build.sh <output folder> : star_whispy.dll
#   LLVM  the bin folder with clang and lld-link      GEN  the folder with the headers made from your own game files (see README.md)
set -eu
LLVM=${LLVM:-/c/Games/KirbyRedream/deps/llvm/bin}; GEN=$(cygpath -m "${GEN:-/c/Games/StarAllies/fight}")
S=$(cygpath -m "$(cd "$(dirname "$0")" && pwd)/src"); mkdir -p "$1"; O=$(cygpath -m "$1")
export MSYS2_ARG_CONV_EXCL='*'
"$LLVM/lld-link.exe" -lib -def:"$S/k.def" -machine:x64 -out:"$O/k.lib"
"$LLVM/clang.exe" --target=x86_64-pc-windows-msvc ${DEFS:-} -O2 -Wall -Wno-unused -ffreestanding -nostdlibinc -isystem "$("$LLVM/clang.exe" -print-resource-dir)/include" -I "$GEN" -c "$S/star_whispy.c" -o "$O/sw.obj"
"$LLVM/lld-link.exe" /dll /noentry /nodefaultlib /machine:x64 "$O/sw.obj" "$O/k.lib" /out:"$O/star_whispy.dll"
