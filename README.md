<div align="center">

# Tamaweb 3DS

An unofficial Tamaweb port for the Nintendo 3DS

[Download](https://github.com/deathbygin/tamaweb-3ds/releases) | [Report an issue](https://github.com/deathbygin/tamaweb-3ds/issues) | [Tamaweb](https://tamawebgame.github.io) | [My projects](https://dbgdungeon.com)

<img src="docs/home.png" width="520" alt="A pet at home on a New Nintendo 3DS XL">

</div>

## About

Tamaweb 3DS is a native port of [Tamaweb](https://github.com/autosam/Tamaweb), the virtual pet game by SamanDev, for the Nintendo 3DS. Raise your pet from a baby to an elder, teach it skills, take it on adventures and decorate its home. This version is based on Tamaweb 1.16.7.

There is no web browser involved. The port runs the original game code on a small engine written in C++ for the 3DS, so the activities, minigames, items and events are the ones from the original.

<table align="center">
  <tr>
    <td align="center"><img src="docs/menu.png" width="400" alt="The main menu on the bottom screen"></td>
    <td align="center"><img src="docs/garden.png" width="400" alt="The pet outside its house on the bottom screen"></td>
  </tr>
  <tr>
    <td align="center">Main menu</td>
    <td align="center">Outside the house</td>
  </tr>
</table>

The game fills the height of the bottom screen, with the egg-shaped shell showing on both sides, and works with the stylus or the buttons. The top screen shows the backdrop for now. While the app is closed, your pet's needs keep changing just like in the original.

## Installation

You need a 3DS or 2DS with custom firmware. The port has so far only been tested in an emulator, so reports from real consoles are very welcome.

1. Download the latest version from the [Releases page](https://github.com/deathbygin/tamaweb-3ds/releases).
2. Install the .cia with FBI, or skip the download and scan the QR code below. To use the Homebrew Launcher instead, copy the .3dsx and .smdh to the 3ds folder on your SD card.
3. For sound, run the DSP1 homebrew once. It creates the dspfirm.cdc file that the 3DS needs to play audio.

To install straight from the console, open FBI, choose Remote Install, then Scan QR Code, and point the camera at this:

<p align="center">
  <img src="docs/install-qr.png" width="220" alt="QR code that installs the latest Tamaweb 3DS .cia with FBI">
</p>

Your save is kept in the 3ds/Tamaweb folder on the SD card. To bring over a pet from another version of Tamaweb, export its save there, put the file in 3ds/Tamaweb/import and import it from the game's settings.

## Controls

| Control | Action |
| --- | --- |
| Tap | Select, the same as a click or tap in the original |
| A | Left button of the device |
| B | Middle button of the device |
| X, R or D-pad right | Right button of the device |
| D-pad up and down, or Circle Pad | Scroll lists |
| Y | Take a screenshot with the game's own camera function |
| Start | Save and quit |

## Feedback

Found a bug or have a suggestion? Please post it on the [Issues page](https://github.com/deathbygin/tamaweb-3ds/issues). For bugs, include your console model, what you were doing when it happened, and a photo if you can. Please do not report problems with this port to the Tamaweb developer.

## Permission

SamanDev gave written permission to publish this port with the Tamaweb name, logo, artwork and sounds. Personal details are covered in the [screenshot of the emails](docs/permission.png). The permission is for this port, so please ask SamanDev before using them in a project of your own.

## Disclaimer

This project was created using AI-assistance. Do not post this code anywhere that AI-generated code is not allowed. This project is not an official Tamaweb release and is not affiliated with SamanDev. Use it at your own risk.

Tamaweb, its name, logo, artwork and sounds belong to SamanDev and its contributors, and are used here with permission. The game code is shared under [CC BY-NC-SA 4.0](LICENSE), and so are the changes made for this port. See the [Tamaweb terms of use](https://github.com/autosam/Tamaweb/blob/main/TERMS_OF_USE.md) for everything else. Build steps are in [tamaweb-3ds/README.md](tamaweb-3ds/README.md).
