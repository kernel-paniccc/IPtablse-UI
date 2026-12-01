#!/bin/sh
set -eu
export DISPLAY=:99
Xvfb "$DISPLAY" -ac -nolisten tcp -screen 0 1280x900x24 &
for attempt in $(seq 1 50); do
    [ -S /tmp/.X11-unix/X99 ] && break
    sleep 0.1
done
x11vnc -display "$DISPLAY" -localhost -nopw -forever -shared -rfbport 5900 &
python3 -m websockify --web /usr/share/novnc 0.0.0.0:6080 127.0.0.1:5900 &
exec iptables-ui
