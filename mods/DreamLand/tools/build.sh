# builds the tools (work/): gblab.dll, gbtest.exe, gbrun.exe
C=/c/Games/KirbyRedream/deps/llvm/bin/clang.exe; cd /c/Games/DreamLand1; W="-O2 -Wall -Wno-unused -D_CRT_SECURE_NO_WARNINGS"
for t in ${@:-gblab gbtest gbrun dl1bot}; do case $t in gblab) $C $W -shared tools/gblab.c -o work/gblab.dll;; *) [ -f tools/$t.c ] && $C $W tools/$t.c -o work/$t.exe;; esac; done
