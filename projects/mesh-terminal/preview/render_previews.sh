#!/usr/bin/env bash
# Regenerate projects/mesh-terminal/images/*.png by rendering upstream's
# unmodified TerminalUi drawing code on the host with M5GFX's sprite engine.
# Usage: render_previews.sh <M5GFX 0.3.0 src dir> [output dir]
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
gfx="${1:?path to M5GFX 0.3.0 src/}"
out="${2:-$here/../images}"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

commit=f95938be302ea8aa3c262db4f9c5a66ae20c01fe
curl -fsSL "https://codeload.github.com/dfanx/Cardputer-Mesh-Terminal/tar.gz/$commit" -o "$work/cmt.tgz"
echo "d5c8f527281287bddb099497d65db27a33553ddc652641883c27b4ef10505d9d  $work/cmt.tgz" | sha256sum -c -
mkdir "$work/cmt" && tar xzf "$work/cmt.tgz" -C "$work/cmt" --strip-components=1

flags=(-O1 -DLGFX_LINUX_FB -I"$here/stub" -I"$gfx" -I"$work/cmt/include")
objs=()
for src in "$gfx"/lgfx/utility/*.c "$gfx"/lgfx/Fonts/efont/*.c "$gfx"/lgfx/Fonts/IPA/*.c; do
  gcc -O1 -DLGFX_LINUX_FB -I"$gfx" -c "$src" -o "$work/$(basename "$src").o"
  objs+=("$work/$(basename "$src").o")
done
for src in "$gfx"/lgfx/v1/LGFXBase.cpp "$gfx"/lgfx/v1/lgfx_v1.cpp "$gfx"/lgfx/v1/lgfx_fonts.cpp \
           "$gfx"/lgfx/v1/lgfx_v1_platforms.cpp "$gfx"/lgfx/v1/lgfx_v1_panel.cpp "$work"/cmt/src/core/*.cpp \
           "$work/cmt/src/ui/terminal_ui.cpp" "$here/render_previews.cpp"; do
  g++ -std=gnu++17 "${flags[@]}" -c "$src" -o "$work/$(basename "$src").o"
  objs+=("$work/$(basename "$src").o")
done
g++ "${objs[@]}" -o "$work/render" -lpthread
mkdir -p "$out"
"$work/render" "$out"
