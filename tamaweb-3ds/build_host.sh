#!/bin/sh
# Builds the asset tool, the data directory and the scripted test host (MSYS2 mingw64).
set -e; cd "$(dirname "$0")"; export PATH=/mingw64/bin:$PATH; O=build/host; mkdir -p $O build/data build/shots
CXX="g++ -std=gnu++17 -O2 -g1 -w"; [ -f $O/qjs.o ] || gcc -O2 -w -D_GNU_SOURCE -c vendor/quickjs/quickjs-amalgam.c -o $O/qjs.o
if [ ! -f $O/pack.exe ] || [ tools/pack.cpp -nt $O/pack.exe ]; then gcc -O2 -w -c vendor/stb/stb_vorbis.c -o $O/vorbis.o; $CXX tools/pack.cpp $O/vorbis.o -static -o $O/pack.exe; fi
[ build/data/images.twp -nt build/host/pack.exe ] || $O/pack.exe ../upstream build/data
python tools/build_data.py ../upstream . build/data
for f in dom css text layout raster paint images canvas js_dom; do if [ ! -f $O/$f.o ] || [ engine/$f.cpp -nt $O/$f.o ] || [ engine/core.h -nt $O/$f.o ] || [ engine/engine.h -nt $O/$f.o ]; then $CXX $SAN -c engine/$f.cpp -o $O/$f.o & fi; done; wait
$CXX platform/host.cpp $O/{dom,css,text,layout,raster,paint,images,canvas,js_dom,qjs}.o -static -o $O/host.exe -Wl,--stack,8388608
