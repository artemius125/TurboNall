#!/bin/bash
set -e
d=TurboNal.app/Contents
mkdir -p "$d/Resources/ru.lproj" "$d/MacOS" "$d/Resources"
lib=libvterm-0.3.3
if [ ! -f "$lib/vterm.o" ]; then
 (cd "$lib"; clang -std=c99 -O2 -Iinclude -c src/*.c)
fi
clang -std=gnu99 -O2 -I"$lib/include" TurboNal.m "$lib"/*.o -lz -framework IOKit -framework OpenGL -framework Cocoa -framework ApplicationServices -o TurboNal.new
mv TurboNal.new "$d/MacOS/TurboNal"
cp Mono.ttf OFL.txt Nerd-LICENSE "$d/Resources/"
cp "$lib/LICENSE" "$d/Resources/libvterm-LICENSE"
cp Info.plist "$d/"
if [ -f TurboNal.icns ]; then cp TurboNal.icns "$d/Resources/"; fi
