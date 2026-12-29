#!/bin/bash
set -eo pipefail
export LANG=en_US.UTF-8
bash build.sh
tmp=$(mktemp -d /tmp/turbonal.XXXXXX)
cp tests/oc.dat Mono.ttf "$tmp/"
sed -e '/^int main(/,$d' -e '/    const char \*path=\[startProgram/i\
    return;
' -e '/^#include "Render.h"/i\
#include "tests/OriginalDraw.h"
' TurboNall.m > "$tmp/test.m"
cat Verify.m >> "$tmp/test.m"
clang -std=gnu99 -O2 -I. -Ilibvterm-0.3.3/include "$tmp/test.m" libvterm-0.3.3/*.o -lz -framework IOKit -framework OpenGL -framework Cocoa -framework ApplicationServices -o "$tmp/verify"
(cd "$tmp"; ./verify |tee results; grep -q 'mismatched frames [1-9]' results && exit 1; exit 0)
echo "$tmp"
