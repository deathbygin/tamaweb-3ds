#!/bin/bash
# Compares the port's layout with the reference dump from a desktop browser.
rm -f build/t.json; timeout 200 build/host/host.exe --store build/t.json --date "2026-12-24T12:00:00" tests/geom.txt > build/geom_host.txt 2>&1; grep -n "ERR\|rror" build/geom_host.txt | head; python tools/geomdiff.py build/geom_host.txt build/geom_ref.txt "${1:-2}" "${2:-4}" | cut -c1-200
