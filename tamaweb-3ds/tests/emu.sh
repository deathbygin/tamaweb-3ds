#!/bin/bash
# Runs build/TamawebTest.3dsx in a private Azahar copy ($AZ, with a user/ folder) using the given script.
# usage: AZ=/path/to/azahar-copy tests/emu.sh script.txt runname [seconds] ; results land in build/emu/runname
D="$AZ/user/sdmc/3ds/Tamaweb"; O="$PWD/build/emu/$2"; mkdir -p "$D" "$O"; cp build/TamawebTest.3dsx "$AZ/t.3dsx"; cp tests/*.js "$D/"; cp "$1" "$D/test.txt"; : > "$D/log.txt"; touch "$O/.start"
cd "$AZ"; ./azahar.exe -w "$(cygpath -w "$AZ/t.3dsx")" > az.log 2>&1 & P=$!
for i in $(seq 1 "${3:-60}"); do sleep 1; grep -q "^bye" "$D/log.txt" 2>/dev/null && break; done; sleep 1; WP=$(cat /proc/$P/winpid 2>/dev/null); [ -n "$WP" ] && taskkill //PID $WP //F >/dev/null
find "$D" -name "*.png" -newer "$O/.start" -exec cp {} "$O/" \; ; cp "$D/log.txt" "$O/"; cut -c1-300 "$O/log.txt" | grep -v loadedData
