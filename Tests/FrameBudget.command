#!/bin/zsh
set -eu
cd "${0:A:h:h}"
source Config/ShardGraphics.zsh
root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
case "${1:-market}" in
 market) scene=(-BellHour=8) ;;
 rain) scene=(-BellHour=11) ;;
 ridge) scene=(-BellHour=9 -BellRidge) ;;
 *) echo 'Select market, rain or ridge'; exit 2 ;;
esac
mkdir -p Saved/Logs
log="$PWD/Saved/Logs/Budget-$$.log"
"$editor" "$PWD/Shardverse.uproject" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellTestWorld -BellBudget "${scene[@]}" -NoSplash -NoSteam -NoLiveCoding -nosound \
 -csvCaptureFrames=2350 -csvGpuStats -ExitAfterCsvProfiling "${shard_startup[@]}" "-ExecCmds=$shard_graphics" \
 "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
 "-abslog=$log" > /dev/null 2>&1 &
pid=$!
trap 'kill -TERM "$pid" 2>/dev/null || true;exit 130' INT TERM HUP
for i in {1..100}; do
 if grep -qs 'Bellwater scenery:' "$log"; then
  osascript -l JavaScript -e "ObjC.import('AppKit'); $.NSRunningApplication.runningApplicationWithProcessIdentifier($pid).activateWithOptions(3)" || true
  break
 fi
 kill -0 "$pid" 2>/dev/null || break
 sleep 1
done
wait "$pid"
csvpath=$(sed -n 's/.*Writing CSV to file : //p' "$log" | tail -1)
[[ -n "$csvpath" ]] || { echo "Missing profile in $log"; exit 1; }
if [[ "$csvpath" != /* ]]; then
 csvpath="$root/Engine/Binaries/Mac/$csvpath"
fi
echo "$csvpath"
python3 Tools/frame_budget.py "$csvpath"
