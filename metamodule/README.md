# Beams for MetaModule

Separate build of the same source (`../src`) as a 4ms MetaModule plugin.
The VCV Rack build (`Makefile`, `.github/workflows/build.yml`) is unchanged.

## Build in CI
Push to GitHub: `.github/workflows/metamodule.yml` builds it and uploads
`Beams-vX.Y.Z.mmplugin` as an artifact (tag a `v*` release to attach it to the
release). Put the `.mmplugin` in a `metamodule-plugins` folder on the MetaModule's
SD card or USB drive.

## Build locally
Needs cmake >= 3.22, ninja, and `arm-none-eabi-gcc` 12.2/12.3/15.3.

    git clone --recursive https://github.com/4ms/metamodule-plugin-sdk ../metamodule-plugin-sdk
    cmake -S metamodule -B build -G Ninja \
      -DMETAMODULE_SDK_DIR=$(pwd)/../metamodule-plugin-sdk \
      -DINSTALL_DIR=$(pwd)/metamodule-plugins
    cmake --build build

## Using samples on the device
Put each kit in a folder of `.wav` files on the SD card or USB drive (first 4 files,
alphabetically, are used). Press a track's **LOAD** button: the MetaModule's folder
browser opens; pick the folder. The folder path is saved in the patch and re-loaded
when the patch loads (a missing drive/folder leaves that track empty). Decoding runs on
the GUI thread when the folder is chosen (or the patch loads), so big kits take a moment.
Samples are decoded to RAM as mono floats.

## What differs from the Rack version
Mostly widgets (see `mm_widgets.hpp`), plus the few `#ifdef METAMODULE` blocks in
`src/Beams.cpp`:

- **LOAD** is a momentary button parameter (`LOAD_PARAM`, MetaModule only). On press the
  module calls the firmware's `async_osdialog_file()` folder browser (the SDK's
  replacement for Rack's `osdialog_file()`); its callback loads the kit.
- **Round-robin dots** are 16 lights (`RR_DOT_LIGHT`, MetaModule only) instead of a
  hand-drawn widget: loaded slots dim, last-played slot bright.
- **`std::mutex`** doesn't exist on the device's toolchain, so the sample-swap lock is a
  tiny spin lock there (`BeamsMutex`); Rack still uses `std::mutex`.
- Jacks, knobs, SMPL / FILL / INV / MUTE / LOAD buttons use artwork bundled with the
  plugin (`svg/*.svg`, pre-rendered at device pixel size (mm x 1.868) to `assets/*.png`) on stock `SvgPort` /
  `SvgKnob` / `SvgSwitch`. The button labels are part of that art. FILL / INV / MUTE
  light green / orange / maroon when on; SMPL goes blue for random order.
- The "last folder" memory (`Beams-lastdir.txt`) isn't used on the device; the
  browser starts in the parent of the track's current folder, or wherever it was last.

The panel PNG in `assets/` is rendered from `res/Beams.svg` at 240px height (re-render
if you change the panel).
