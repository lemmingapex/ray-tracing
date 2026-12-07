#!/usr/bin/env bash
# Render the README's gallery image: sixteen input/gallery scenes in a 4x4
# grid of 16:10 tiles with thin white gaps between them.
#
#     tools/make_gallery.sh                     # writes docs/images/gallery.png
#     tools/make_gallery.sh -t 320x200 -a 2 -o /tmp/small.png
#
# Options:
#   -t WxH    tile size in pixels (default 640x400)
#   -a N      anti-aliasing, N x N rays per pixel (default 4)
#   -o FILE   output PNG (default docs/images/gallery.png)
#
# Run it from the repository root after building (build/raytrace). Needs
# ImageMagick 7 (the magick command) to crop and assemble the tiles.
#
# The scenes have different shapes (the snowman is portrait, the gyroscope
# square), and a scene's screen rectangle fixes its view, so forcing another
# resolution would stretch it. Instead, a scene narrower than a tile gets its
# screen widened about its center, which shows more of the scene to either
# side; a scene wider than a tile is rendered at its own shape and the middle
# cut out.

set -euo pipefail

TILE=640x400
AA=4
OUT=docs/images/gallery.png
RAYTRACE=build/raytrace

SCENES=(snowman chessboard chain newtons_cradle
        rainbow temple marbles gyroscope
        teapot castle knot penguins
        kaleidoscope island billiards wave)

while getopts "t:a:o:h" opt; do
    case $opt in
        t) TILE=$OPTARG ;;
        a) AA=$OPTARG ;;
        o) OUT=$OPTARG ;;
        *) sed -n '2,13s/^# \{0,1\}//p' "$0"; exit 1 ;;
    esac
done

TW=${TILE%x*}
TH=${TILE#*x}
GAP=$(( TW / 80 ))   # 8 pixels for 640-wide tiles

[ -x "$RAYTRACE" ] || { echo "$RAYTRACE not found: build first" >&2; exit 1; }
command -v magick >/dev/null || { echo "ImageMagick's magick command not found" >&2; exit 1; }

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

for s in "${SCENES[@]}"; do
    scene=input/gallery/$s.txt
    read -r W H < <(awk '$1 == "resolution" { print $2, $3 }' "$scene")

    if (( W * TH < H * TW )); then
        # Narrower than a tile: scale the screen's horizontal edge by k and
        # move its lower-left corner left by half the added width.
        awk -v k="$(awk -v a="$TW" -v b="$TH" -v w="$W" -v h="$H" 'BEGIN { print a * h / (b * w) }')" \
            -v res="$TW $TH" '
            $1 == "resolution" { print "resolution", res; next }
            $1 == "screen" {
                f = (k - 1) / 2
                printf "screen %.6f %.6f %.6f  %.6f %.6f %.6f  %s %s %s\n",
                       $2 - $5 * f, $3 - $6 * f, $4 - $7 * f,
                       $5 * k, $6 * k, $7 * k,  $8, $9, $10
                next
            }
            { print }' "$scene" > "$WORK/$s.txt"
        "$RAYTRACE" "$WORK/$s.txt" -a "$AA" -q -o "$WORK/$s.png"
    else
        # As wide as a tile or wider: keep the tile height, crop the middle.
        w=$(( (W * TH + H - 1) / H ))
        "$RAYTRACE" "$scene" -r "${w}x${TH}" -a "$AA" -q -o "$WORK/$s.png"
        magick "$WORK/$s.png" -gravity center -crop "${TW}x${TH}+0+0" +repage "$WORK/$s.png"
    fi
    echo "rendered $s"
done

# Four rows of four. -splice puts a white gap before every tile and every
# row; -chop removes the first one.
rows=()
for r in 0 4 8 12; do
    rows+=( "(" )
    for i in 0 1 2 3; do rows+=( "$WORK/${SCENES[r + i]}.png" ); done
    rows+=( -background white -splice "${GAP}x0" +append -chop "${GAP}x0" ")" )
done
magick "${rows[@]}" -background white -splice "0x${GAP}" -append -chop "0x${GAP}" \
       -strip "PNG24:$OUT"
echo "wrote $OUT"
