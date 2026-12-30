#!/bin/sh
# Biên dịch MeoChuot.exe trên Linux. Cần gói g++-mingw-w64-x86-64.
# ./build.sh [file ra] [meo]     thêm "meo": bản chỉ có mèo đen, không kèm hai bé rồng
set -e
cd "$(dirname "$0")"
out="${1:-MeoChuot.exe}"; tmp="$(mktemp -d)"; co=""; [ "$2" = meo ] && co="-DCHI_MEO"
x86_64-w64-mingw32-windres $co app.rc -O coff -o "$tmp/app.o"
for f in webp/src/*/*.c; do x86_64-w64-mingw32-gcc -O2 -Iwebp -c "$f" -o "$tmp/$(echo "$f" | tr / _).o"; done
x86_64-w64-mingw32-g++ -O2 -s -Wall $co -municode -mwindows -static main.cpp "$tmp"/*.o -o "$out" \
  -lgdiplus -lole32 -lgdi32 -lshcore -ldwmapi -ladvapi32 -lshell32
rm -rf "$tmp"
