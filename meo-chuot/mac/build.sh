#!/bin/sh
# Dựng MeoChuot.app (chip Apple và Intel) trên máy Mac có Xcode Command Line Tools: ./build.sh [thư mục ra] [meo]
# thêm "meo": MeoDen.app, bản chỉ có mèo đen
set -e
ra="${1:-$(dirname "$0")}"; mkdir -p "$ra"; ten=MeoChuot; chi=""; [ "$2" != meo ] || { ten=MeoDen; chi="-DCHI_MEO"; }; out="$(cd "$ra" && pwd)/$ten.app"
cd "$(dirname "$0")"; tmp="$(mktemp -d)"
rm -rf "$out"; mkdir -p "$out/Contents/MacOS" "$out/Contents/Resources/khung" "$tmp/meo.iconset"
for a in arm64 x86_64; do (
  mkdir "$tmp/$a"; co="-arch $a -mmacosx-version-min=11.0 -O2"
  for f in ../webp/src/*/*.c; do clang $co -I../webp -c "$f" -o "$tmp/$a/webp$(echo "$f" | tr / _).o"; done
  clang++ $co -std=c++17 -Wall $chi -Inen -c loi.cpp -o "$tmp/$a/loi.o"
  clang++ $co -std=c++17 -Wall -fobjc-arc -c app.mm -o "$tmp/$a/app.o"
  clang++ $co "$tmp/$a"/*.o -o "$tmp/MeoChuot-$a" -framework Cocoa -framework Carbon -framework QuartzCore -framework ServiceManagement
) & eval "pid_$a=$!"; done
wait $pid_arm64; wait $pid_x86_64
lipo -create "$tmp/MeoChuot-arm64" "$tmp/MeoChuot-x86_64" -output "$out/Contents/MacOS/MeoChuot"
cp Info.plist "$out/Contents/"; if [ -z "$chi" ]; then cp ../khung/*.khung "$out/Contents/Resources/khung/"; else
  rmdir "$out/Contents/Resources/khung"; for k in "CFBundleIdentifier vn.meochuot.meoden" "CFBundleName MeoDen" "CFBundleDisplayName Mèo Đen"; do /usr/libexec/PlistBuddy -c "Set :$k" "$out/Contents/Info.plist"; done
fi
for n in 16 32 128 256; do sips -z $n $n meo.png --out "$tmp/meo.iconset/icon_${n}x$n.png" >/dev/null; done
cp "$tmp/meo.iconset/icon_32x32.png" "$tmp/meo.iconset/icon_16x16@2x.png"; cp "$tmp/meo.iconset/icon_256x256.png" "$tmp/meo.iconset/icon_128x128@2x.png"
iconutil -c icns "$tmp/meo.iconset" -o "$out/Contents/Resources/meo.icns"
codesign --force --sign - "$out"; codesign --verify --strict --verbose "$out"
rm -rf "$tmp"
