#!/bin/zsh
# One local listen host, a questing guest, then a late arrival and a restart.
# Development packages only. Never recycle the player's world or settings.
set -eu
app="${BELLWATER_APP:?Set BELLWATER_APP to the full path of the packaged Shardverse.app}"
game="$app/Contents/MacOS/Shardverse"
bundle=$(plutil -extract CFBundleIdentifier raw "$app/Contents/Info.plist")
[[ -x "$game" && "$bundle" =~ '^[A-Za-z0-9][A-Za-z0-9.-]+$' ]] || exit 1
dir="$HOME/Library/Containers/$bundle/Data/Library/Caches/Bellwater-$(uuidgen)"
port=17894
if lsof -nP -iUDP:$port >/dev/null; then echo 'Test port busy'; exit 1; fi
mkdir -p "$dir"
echo "Packaged journey in $dir"
pids=()
cleanup() {
 local pid
 for pid in "${pids[@]}"; do kill -TERM "$pid" 2>/dev/null || true; done
 for pid in "${pids[@]}"; do wait "$pid" || true; done
 pids=()
}
trap cleanup EXIT
trap 'exit 130' INT TERM HUP
launch() {
 local name=$1 user=$2
 shift 2
 mkdir -p "$dir/$user"
 "$game" "$@" -BellTestWorld -unattended -NoSplash -NoSteam -nullrhi -nosound \
   '-ExecCmds=t.MaxFPS 60' "-UserDir=$dir/$user" "-abslog=$dir/$name.log" >"$dir/$name.out" 2>&1 &
 pids+=($!)
}
expect() {
 local label=$1 needle=$2 pid
 for i in {1..120}; do
   for pid in "${pids[@]}"; do kill -0 "$pid" 2>/dev/null || { echo "$label process exited early"; return 1; }; done
   if grep -qsF "$needle" "$dir/$label.log"; then echo "$label passed $needle"; return 0; fi
   sleep 1
 done
 echo "$label missing $needle"; return 1
}
host=('/Engine/Maps/Entry?game=/Script/Shardverse.BellMode?listen' "-port=$port" -MULTIHOME=127.0.0.1)
for branch in dry flood; do
 verdict=2
 choice=()
 if [[ $branch == dry ]]; then verdict=1; choice=(-BellRing); fi
 launch "$branch-host" "$branch" "${host[@]}"
 expect "$branch-host" "listening on port $port"
 launch "$branch-player" "$branch-player" "127.0.0.1:$port" -BellExercise -BellJourney "${choice[@]}"
 expect "$branch-player" "observed verdict $verdict names 2 goldwings 1"
 launch "$branch-late" "$branch-late" "127.0.0.1:$port" -BellExercise
 expect "$branch-late" "observed verdict $verdict names 2 goldwings 1"
 cleanup
 launch "$branch-restart" "$branch" "${host[@]}"
 expect "$branch-restart" "listening on port $port"
 expect "$branch-restart" "restored 3 $verdict 2"
 cleanup
done
if grep -Eq 'Fatal error|: Error:|Network Failure' "$dir"/*.log; then echo 'Review packaged game errors'; exit 1; fi
