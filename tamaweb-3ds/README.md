# Building Tamaweb 3DS

Runs the original Tamaweb game code natively on the 3DS, on a small purpose-built
runtime (script engine, layout, drawing, sound, storage). Installing and controls are in the [main README](../README.md).

## Build
Needs MSYS2 (mingw64 gcc, python) with devkitPro (3ds-dev, 3ds-curl, 3ds-mbedtls), plus `makerom` and `bannertool` in
`/opt/devkitpro/tools/bin` for the .cia. The original game is a submodule: clone with `--recurse-submodules`.
1. `sh build_host.sh` prepares the game data and a scripted PC test host.
2. `sh build_3ds.sh` makes `build/Tamaweb.3dsx`, `build/Tamaweb.smdh` and `build/Tamaweb.cia`.

## Files on the SD card: `sdmc:/3ds/Tamaweb/`
- `save.json`, `save.bak`: the save and its previous copy
- `import/`: put save codes, mods or images here to load them in the game
- `export/`: files the game exports
- `log.txt`: errors and timing

## Differences from the web version
- The pet screen fills the height of the touch screen (240x240). The shell keeps its original proportions
  around it, so only the strips beside the game are visible; its logo and buttons fall outside the screen.
  The top screen shows the backdrop.
- The author's usage analytics and automatic error reports are off. The online hub still uses the author's server.
- "Send feedback" shows a QR code and link to this project's GitHub Issues page instead of the author's form.
- No vibration, system notifications or copying images to the clipboard.
- Sounds played at another speed also change pitch.
- The console clock is used as is, with no time zone.

## Update to a new Tamaweb release
The app never updates itself. Build again from new sources; saves are kept.
1. Update `../upstream` to the new release.
2. Delete `build/data`, then in an MSYS2 shell with devkitPro run `sh build_host.sh` and `sh build_3ds.sh`.
3. Run `python tests/act.py` (runs every activity and menu on the PC) and look for new errors.
New browser features used by a later release may need work in `engine/` or `js/`.

## App art
`packaging/logo.png` is the source for the banner and icons (`python tools/make_art.py`); `packaging/jingle.wav` is the
banner sound (3 seconds at most). The version comes from the Tamaweb sources, the name and author from `build_3ds.sh`.

## README pictures
`tools/frame.cpp` puts a screenshot in a photo of a console, `tools/make_qr.py` makes the QR code for FBI.

## Licence
Tamaweb by SamanDev/autosam, code under CC BY-NC-SA 4.0 (non-commercial, attribution, share alike); the port's own code
uses the same licence. Tamaweb's TERMS_OF_USE.md covers its name, logo, artwork, icons and sounds separately.
Third-party code in `vendor/` keeps its own licence: QuickJS-ng (MIT), stb and dr_mp3 (public domain or MIT),
DejaVu Sans (its LICENSE file), Font Awesome Free (SIL OFL 1.1).
