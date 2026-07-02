#!/bin/sh
# Picks real keyboard/mouse event nodes at boot time instead of hardcoding
# them - enumeration order differs between QEMU and real hardware, and
# Power Button/lid-switch devices also claim the generic "kbd" handler.
# A real keyboard reports an LED capability line; a mouse reports REL.
KBD=$(awk '/^H: Handlers=/{h=$0} /^B: LED=/{if(h) print h}' /proc/bus/input/devices \
      | sed -n 's/.*event\([0-9]*\).*/\1/p' | tail -1)
MOUSE=$(awk '/^H: Handlers=/{h=$0} /^B: REL=/{if(h) print h}' /proc/bus/input/devices \
        | sed -n 's/.*event\([0-9]*\).*/\1/p' | tail -1)
[ -z "$KBD" ] && KBD=1
[ -z "$MOUSE" ] && MOUSE=2

cat > /etc/xorg.conf <<EOF
Section "Device"
    Identifier "fb"
    Driver     "fbdev"
    Option     "fbdev" "/dev/fb0"
EndSection

Section "Screen"
    Identifier "screen"
    Device     "fb"
EndSection

Section "InputDevice"
    Identifier "kbd"
    Driver     "evdev"
    Option     "Device" "/dev/input/event$KBD"
EndSection

Section "InputDevice"
    Identifier "mouse"
    Driver     "evdev"
    Option     "Device" "/dev/input/event$MOUSE"
EndSection

Section "ServerLayout"
    Identifier  "layout"
    Screen      "screen"
    InputDevice "kbd" "CoreKeyboard"
    InputDevice "mouse" "CorePointer"
EndSection

Section "ServerFlags"
    Option "AutoAddDevices" "false"
EndSection
EOF
echo "genxorg: kbd=event$KBD mouse=event$MOUSE"
