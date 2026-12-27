#!/bin/zsh
# Run after ./Bellwater.command build. Use a disposable project and fresh saves.
set -eu
cd "${0:A:h:h}"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$engine/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[[ -x "$editor" && -f Binaries/Mac/libUnrealEditor-Shardverse.dylib ]] || { echo 'Build Bellwater first.'; exit 1; }
if lsof -nP -iUDP:17877 >/dev/null; then echo 'Test port 17877 occupied.'; exit 1; fi
mkdir -p Saved/Logs
logs=$(mktemp -d "$PWD/Saved/Logs/Journey.XXXXXX")
echo "Journey logs in $logs"
dir=$(mktemp -d "${TMPDIR:-/tmp}/BellJourney.XXXXXX")
pids=()
stopgame(){
 local p
 for p in "${pids[@]}"; do kill -TERM "$p" 2>/dev/null || true; done
 for p in "${pids[@]}"; do wait "$p" || true; done
 pids=()
}
trap 'stopgame; rm -rf -- "$dir"' EXIT
trap 'exit 130' INT TERM HUP
cp -R Binaries Config Shardverse.uproject "$dir/"
ln -s "$PWD/Content" "$dir/Content"
cd "$dir"
mkdir -p Saved/SaveGames
common=(-nullrhi -NoSplash -NoLiveCoding -NoSteam -nosound -unattended -BellTestWorld "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False")
launch(){
 local label=$1
 shift
 "$editor" "$dir/Shardverse.uproject" "$@" "${common[@]}" "-abslog=$logs/$label.log" >"$logs/$label.out" 2>&1 &
 pids+=($!)
}
expectlog(){
 local i
 for i in {1..150}; do
  if grep -qsF "$2" "$logs/$1.log"; then echo "$1 passed"; return; fi
  kill -0 "$pids[-1]" 2>/dev/null || break
  sleep 1
 done
 echo "Missing '$2' in $logs/$1.log"; exit 1
}
for branch in dry flood restart; do
 args=()
 if [[ $branch == dry ]]; then args=(-BellRing); verdict=1
 elif [[ $branch == flood ]]; then mv Saved/SaveGames/BellwaterTest.sav "$logs/dry.sav"; verdict=2
 fi
 launch "$branch-host" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=17877
 expectlog "$branch-host" 'listening on port 17877'
 if [[ $branch == restart ]]; then expectlog restart-host 'restored 3 2 2'; break; fi
 launch "$branch-player" 127.0.0.1:17877 -game '-ExecCmds=t.MaxFPS 60' -BellExercise -BellJourney "${args[@]}"
 expectlog "$branch-player" "observed verdict $verdict names 2"
 launch "$branch-late" 127.0.0.1:17877 -game '-ExecCmds=t.MaxFPS 60' -BellExercise
 expectlog "$branch-late" "observed verdict $verdict names 2"
 stopgame
done
