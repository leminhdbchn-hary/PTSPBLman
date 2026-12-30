#!/bin/sh
# Biên dịch MeoChuot.exe trên Linux. Cần gói g++-mingw-w64-x86-64.
set -e
cd "$(dirname "$0")"
out="${1:-MeoChuot.exe}"; res="$(mktemp)"
x86_64-w64-mingw32-windres app.rc -O coff -o "$res"
x86_64-w64-mingw32-g++ -O2 -s -Wall -municode -mwindows -static main.cpp "$res" -o "$out" \
  -lgdiplus -lole32 -lgdi32 -lshcore -ldwmapi -ladvapi32 -lshell32
rm -f "$res"
