#!/bin/zsh
set -eu
cd "${0:A:h}"
read 'address?Host LAN address (press Return for this Mac): ' || exit 1
exec ./Bellwater.command join "${address:-127.0.0.1}"
