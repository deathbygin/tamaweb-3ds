#!/bin/sh
# Builds build/$N.3dsx (and .cia). Run build_host.sh first: it prepares build/data.
set -e; cd "$(dirname "$0")"; export DEVKITPRO=/opt/devkitpro; P=$DEVKITPRO/devkitARM/bin/arm-none-eabi-; T=$DEVKITPRO/tools/bin; O=build/arm; N=Tamaweb; X=; if [ "$1" = test ]; then O=build/armt; N=TamawebTest; X=-DTW_TEST; [ -d $O ] || cp -r build/arm $O; touch platform/3ds.cpp; fi; R=build/romfs; mkdir -p $O $R/js
[ build/host/qbc.exe -nt tools/qbc.cpp ] || (export PATH=/mingw64/bin:$PATH; g++ -O2 -w tools/qbc.cpp build/host/qjs.o -static -o build/host/qbc.exe)
cp -ru build/data/css build/data/fonts build/data/images.twp build/data/index.html build/data/resources $R/; cp build/data/js/order.txt $R/js/; build/host/qbc.exe build/data/js $R/js; cp /usr/ssl/certs/ca-bundle.crt $R/cacert.pem
A="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -D__3DS__ -D_GNU_SOURCE -O2 -g1 -w -mword-relocations -ffunction-sections -fomit-frame-pointer"; I="-I$DEVKITPRO/libctru/include -I$DEVKITPRO/portlibs/3ds/include"
# NDEBUG: without it the script engine checks a debug flag before every single instruction.
[ $O/qjs.o -nt build_3ds.sh ] || ${P}gcc $A -DNDEBUG $I -c vendor/quickjs/quickjs-amalgam.c -o $O/qjs.o
for f in engine/dom engine/css engine/text engine/layout engine/raster engine/paint engine/images engine/canvas engine/js_dom platform/3ds; do o=$O/$(basename $f).o; if [ ! -f $o ] || [ $f.cpp -nt $o ] || [ engine/core.h -nt $o ] || [ engine/engine.h -nt $o ]; then ${P}g++ $A $I $X -std=gnu++17 -fno-rtti -U__UINT32_TYPE__ "-D__UINT32_TYPE__=unsigned int" -U__INT32_TYPE__ -D__INT32_TYPE__=int -Wno-psabi -c $f.cpp -o $o || touch $O/fail & fi; done; wait; if [ -f $O/fail ]; then rm $O/fail; exit 1; fi
${P}g++ -specs=3dsx.specs $A -Wl,--gc-sections $O/*.o -L$DEVKITPRO/libctru/lib -L$DEVKITPRO/portlibs/3ds/lib -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lcitro2d -lcitro3d -lctru -lm -o build/$N.elf
# The app has the version of the Tamaweb it is built from. A CIA stores it as major.minor.micro in 6+6+4 bits.
V=$(sed -n "s/^VERSION *= *'\([0-9.]*\)'.*/\1/p" ../upstream/src/Version.js); IFS=. read -r VA VB VC <<END
$V
END
[ "$VA" -lt 64 ] && [ "$VB" -lt 64 ] && [ "${VC:-0}" -lt 16 ] || { echo "version '$V' does not fit a CIA title version"; exit 1; }
VN=$((VA * 1024 + VB * 16 + ${VC:-0})); NL='
'
$T/smdhtool --create "Tamaweb 3DS" "Tamaweb 3DS${NL}v$V - original game by SamanDev" "deathbygin" packaging/icon.png build/Tamaweb.smdh packaging/icon24.png
$T/3dsxtool build/$N.elf build/$N.3dsx --smdh=build/Tamaweb.smdh --romfs=$R; ls -la build/$N.3dsx
if [ -z "$1" ]; then ${P}strip build/$N.elf -o build/$N.strip.elf; $T/bannertool makebanner -i packaging/banner.png -a packaging/jingle.wav -o build/banner.bnr
$T/makerom -f cia -ver $VN -target t -exefslogo -elf build/$N.strip.elf -rsf packaging/cia.rsf -icon build/Tamaweb.smdh -banner build/banner.bnr -o build/Tamaweb.cia; ls -la build/Tamaweb.cia; fi
