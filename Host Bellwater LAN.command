#!/bin/zsh
set -eu
cd "${0:A:h}"
echo "This mode accepts anyone on the local network. Use only on a trusted LAN."
exec ./Bellwater.command lan
