#!/bin/zsh
# Copied beside the staged Mac app. No editor, source tree or Xcode required.
set -eu
cd "${0:A:h}"
game="$PWD/Shardverse.app/Contents/MacOS/Shardverse"
[[ -x "$game" ]] || { echo 'Keep the launcher beside the complete Shardverse.app.' >&2; exit 1; }
source ./Config/ShardGraphics.zsh
world='/Engine/Maps/Entry?game=/Script/Shardverse.BellMode'
mode="${1:-play}"
address="${2:-127.0.0.1}"
case "$mode" in
 play) args=("$world") ;;
 lan|local)
   address=127.0.0.1
   if [[ "$mode" == lan ]]; then
     address=$(ipconfig getifaddr en0 || ipconfig getifaddr en1 || true)
   fi
   args=("$world?listen" -port=7777 "-MULTIHOME=$address") ;;
 join) args=("$address:7777") ;;
 *) echo 'Choose play, local, lan or join [private IPv4].' >&2; exit 2 ;;
esac
if ! print -r -- "$address" | awk -F. '
  NF==4 && $0 ~ /^[0-9.]+$/ {
    for (i=1;i<=4;i++) if ($i=="" || $i>255 || $i!~ /^(0|[1-9][0-9]{0,2})$/) exit 1
    valid=($0=="127.0.0.1" || $1==10 || ($1==192 && $2==168) || ($1==172 && $2>=16 && $2<=31))
  }
  END {exit !valid}
' || [[ "$address" == *$'\n'* ]]; then
  echo 'A private LAN IPv4 address or 127.0.0.1 is required.' >&2; exit 2
fi
if [[ "$mode" == lan || "$mode" == local ]]; then
  if lsof -nP -iUDP:7777 >/dev/null; then echo 'UDP port 7777 is already in use.' >&2; exit 1; fi
  echo "Hosting on $address:7777. Leaving the game ends this session."
fi
# Let Unreal select the monitor size in desktop fullscreen mode.
case "${SHARD_DISPLAY:-fullscreen}" in
 fullscreen) display_args=(-fullscreen) ;;
 windowed) display_args=(-windowed -ResX=1440 -ResY=900) ;;
 *) echo 'Choose SHARD_DISPLAY=fullscreen or windowed.' >&2; exit 2 ;;
esac
exec "$game" "${args[@]}" -BellClient -NoSplash -NoSteam "${display_args[@]}" \
 "${shard_startup[@]}" "-ExecCmds=$shard_graphics"
