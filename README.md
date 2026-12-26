# Stardew Valley DS — homebrew farming-life-sim prototype

This is an **original, unofficial farming-life-sim homebrew prototype** for Nintendo DS. It is not an official Stardew Valley port and includes no proprietary Stardew Valley code, graphics, music, or other assets.

## Included prototype systems
- Original pixel-art farm, farmer and villager drawn in code.
- Four seasonal palettes and a simple villager schedule.
- Hoe, plant, water, crop growth and harvest loop.
- Seed shop, gold, energy and day progression.
- Farmhouse interior and save/load support through libfat when writable DLDI storage is available.

## Controls
- D-pad: move / set facing
- A: hoe a plot; buy seeds in shop; save while indoors
- X: plant a seed
- B: water crops / close shop or dialogue
- Y: harvest
- L: talk to villager when nearby
- R: open/close seed shop
- SELECT: enter/leave farmhouse near the front door
- START: sleep / advance one day and save

## Build locally
Requires devkitPro devkitARM, libnds, libfat and ndstool. From this directory, run:

```sh
make clean all
```

Expected output: `stardew_valley_ds.nds`.

## Build without a PC (cloud build)
A GitHub Actions workflow is included at `.github/workflows/build-nds.yml`. To run it, this folder must be uploaded to a GitHub repository. In that repository, open **Actions → Build Nintendo DS ROM → Run workflow**. When the run succeeds, download the `stardew-valley-ds-homebrew` artifact; it contains `stardew_valley_ds.nds`.

This chat environment currently has no devkitARM/libnds/ndstool installation and cannot access the internet or your GitHub account. Therefore the ROM has **not** been compiled or emulator-tested here. The workflow is prepared, but it still needs to be run by GitHub Actions.
