#!/bin/sh
app=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 1
cd /mnt/SDCARD/RetroArch || exit 1
export HOME=/mnt/SDCARD/RetroArch
exec ./retroarch -L "$app/breakdeck_libretro.so" "$app/Breakdeck.deck"
