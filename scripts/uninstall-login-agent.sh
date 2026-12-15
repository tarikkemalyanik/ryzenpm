#!/bin/bash
# Removes the LaunchAgent and the binary, and puts the CPU back to its default (boost on, LPM off).
set -u
[ -x "$HOME/.local/bin/ryzenpm" ] && "$HOME/.local/bin/ryzenpm" default >/dev/null
launchctl bootout "gui/$(id -u)/io.github.tarikkemalyanik.ryzenpm" 2>/dev/null
rm -f "$HOME/Library/LaunchAgents/io.github.tarikkemalyanik.ryzenpm.plist" "$HOME/.local/bin/ryzenpm"
echo "Removed. Boost is on and LPM is off again."
