#!/bin/bash
set -eo pipefail
tmp=$(mktemp -d /tmp/turbonall-smoke.XXXXXX)
# Run from the repository after build.sh. Exercise AppKit without starting PTYs.
sed -e '/^int main(/,$d' -e '/    const char \*path=\[startProgram/i\
    return;
' TurboNall.m > "$tmp/test.m"
cat tests/smoke.m >> "$tmp/test.m"
clang -std=gnu99 -O1 -I. -Ilibvterm-0.3.3/include "$tmp/test.m" libvterm-0.3.3/*.o -lz -framework IOKit -framework OpenGL -framework Cocoa -framework ApplicationServices -o "$tmp/TurboNallSmoke"
"$tmp/TurboNallSmoke"
