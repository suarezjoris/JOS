#!/bin/sh
# Picks a random image from anywhere reasonable on the key and sets it as
# the X background. Doesn't assume an exact path - searches both the ESP
# (drag-and-drop from any OS) and persist for common image extensions.
PIC=$(find /esp /persist -type f \
        \( -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.png' -o -iname '*.bmp' \) \
        2>/dev/null | awk 'BEGIN{srand()} {a[NR]=$0} END{if(NR)print a[int(rand()*NR)+1]}')
if [ -n "$PIC" ]; then
    feh --bg-fill "$PIC"
    echo "wallpaper: $PIC"
else
    echo "wallpaper: no image found under /esp or /persist"
fi
