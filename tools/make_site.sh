#!/bin/sh
# Builds the firmware and puts the installer page together. Usage: make_site.sh <folder> [version]
set -eu
cd "$(dirname "$0")/.."
site=${1:?folder missing}
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
arduino-cli compile --build-path "$build" .
mkdir -p "$site/firmware"
cp web/index.html docs/themes.png "$site/"
sed "s/\"dev\"/\"${2:-dev}\"/" web/manifest.json > "$site/manifest.json"
cp "$build/minitel_3615.ino.bootloader.bin" "$site/firmware/bootloader.bin"
cp "$build/minitel_3615.ino.partitions.bin" "$site/firmware/partitions.bin"
cp "$build/boot_app0.bin" "$site/firmware/boot_app0.bin"
cp "$build/minitel_3615.ino.bin" "$site/firmware/app.bin"
