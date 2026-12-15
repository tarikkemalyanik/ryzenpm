#!/bin/bash
# Installs ryzenpm to ~/.local/bin and a LaunchAgent that applies a mode at every login.
# usage: scripts/install-login-agent.sh [quiet|default]   (default: quiet)
# Undo:  scripts/uninstall-login-agent.sh
set -euo pipefail
MODE="${1:-quiet}"
case "$MODE" in quiet|default) ;; *) echo "mode must be quiet or default" >&2; exit 2;; esac
cd "$(dirname "$0")/.."
[ -x build/ryzenpm ] || ./build.sh
mkdir -p "$HOME/.local/bin" "$HOME/Library/LaunchAgents"
install -m 755 build/ryzenpm "$HOME/.local/bin/ryzenpm"
PLIST="$HOME/Library/LaunchAgents/io.github.tarikkemalyanik.ryzenpm.plist"
cat > "$PLIST" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>Label</key><string>io.github.tarikkemalyanik.ryzenpm</string>
  <key>ProgramArguments</key><array><string>$HOME/.local/bin/ryzenpm</string><string>$MODE</string></array>
  <key>RunAtLoad</key><true/>
  <key>StandardOutPath</key><string>/tmp/ryzenpm.log</string>
  <key>StandardErrorPath</key><string>/tmp/ryzenpm.log</string>
</dict></plist>
PL
launchctl bootout "gui/$(id -u)/io.github.tarikkemalyanik.ryzenpm" 2>/dev/null || true
launchctl bootstrap "gui/$(id -u)" "$PLIST"
echo "Installed. '$MODE' is applied now and at every login."
