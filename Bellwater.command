#!/bin/zsh
set -eu
cd "${0:A:h}"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
project="$PWD/Shardverse.uproject"
mode="${1:-play}"
host="${2:-127.0.0.1}"
if [[ ! -x "$editor" ]]; then echo "Install Unreal 5.9 or set UE_ROOT."; exit 1; fi
# Use the player's own Unreal template installation. Leave custom character assets intact.
if [[ "$mode" != server ]]; then
 # Use only the effects and dependencies used by Bellwater.
 for spec in TP_ThirdPerson/Content/Variant_Combat/VFX/NS_Damage TP_FirstPerson/Content/Variant_Horror/Blueprints/Light/Assets/{NS_DustMote,Materials/M_DustMote}; do
  dest="${spec#*/}.uasset"
  if [[ ! -f "$dest" && -f "$root/Templates/$spec.uasset" ]]; then
   mkdir -p "${dest:h}"
   cp -n "$root/Templates/$spec.uasset" "$dest"
  fi
 done
 sourceArt="$root/Templates/TemplateResources/High/Characters/Content"
 for asset in Mannequins/Meshes/SKM_{Manny,Quinn}_Simple.uasset Mannequins/Anims/Unarmed/{MM_Idle,Walk/MF_Unarmed_Walk_Fwd}.uasset Mannequins/Anims/Unarmed/ABP_Unarmed.uasset \
              Mannequins/Anims/Unarmed/Attack/MM_Attack_{01,02}.uasset; do
  if [[ ! -f "Content/Characters/$asset" ]]; then
   if [[ ! -f "$sourceArt/$asset" ]]; then
    echo "Install Templates and Feature Packs for Unreal 5.9 in Epic Games Launcher."
    exit 1
   fi
   mkdir -p Content/Characters
   cp -Rn "$sourceArt/" Content/Characters/
  fi
 done
fi
if [[ "$mode" == build || ! -e Binaries/Mac/libUnrealEditor-Shardverse.dylib ]]; then
 "$root/Engine/Build/BatchFiles/Mac/Build.sh" ShardverseEditor Mac Development "-Project=$project" -WaitMutex -MaxParallelActions=5
 [[ "$mode" != build ]] || exit 0
fi
if [[ "$mode" == lan ]]; then
 host=$(ipconfig getifaddr en0 || ipconfig getifaddr en1 || true)
fi
if ! echo "$host" | grep -Eq '^(127\.0\.0\.1|10\.[0-9]+\.[0-9]+\.[0-9]+|192\.168\.[0-9]+\.[0-9]+|172\.(1[6-9]|2[0-9]|3[01])\.[0-9]+\.[0-9]+)$'; then
 echo 'Use a local or private LAN IPv4 address.'; exit 1
fi
mkdir -p Saved/Logs
common=("-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" -NoSplash -NoLiveCoding -NoSteam -unattended)
client() {
 source "$PWD/Config/ShardGraphics.zsh"
 "$editor" "$project" "$host:7777" -game -BellClient "${shard_startup[@]}" "-ExecCmds=$shard_graphics" -windowed -ResX=1440 -ResY=900 "${common[@]}" "-abslog=$PWD/Saved/Logs/Bellwater-client-$$.log"
}
case "$mode" in
 join) client; exit $? ;;
 server|play|lan) ;;
 *) echo 'Choose play, server, lan, join [IP] or build.'; exit 2;;
esac
if lsof -nP -iUDP:7777 >/dev/null; then
 echo 'Port 7777 is occupied. Use Bellwater.command join to join your running local server.'; exit 1
fi
log="$PWD/Saved/Logs/Bellwater-server-$$.log"
echo "Starting Bellwater on $host:7777"
"$editor" "$project" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -nullrhi -nosound -port=7777 "-MULTIHOME=$host" "-abslog=$log" "${common[@]}" &
pid=$!
trap 'kill -TERM "$pid" 2>/dev/null || true' EXIT
trap 'exit 130' INT TERM HUP
for i in {1..240}; do
 kill -0 "$pid" 2>/dev/null || { echo "Startup failed. See $log"; exit 1; }
 if grep -q 'listening on port 7777' "$log" 2>/dev/null; then
  echo "Ready. Connect to $host on port 7777. Press Control-C here to stop."
  if [[ "$mode" == server ]]; then wait "$pid"; else client; fi
  exit 0
 fi
 sleep 1
done
echo "Startup timed out. See $log";exit 1
