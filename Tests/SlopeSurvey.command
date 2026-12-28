#!/bin/zsh
# Run after ./Bellwater.command build. Uses the dev-only transient review world.
set -eu
cd "${0:A:h:h}"
source Config/ShardGraphics.zsh
case "${1:-slopes}" in
 slopes) survey=-BellSlopeSurvey ;;
 weather) survey=-BellWeatherSurvey ;;
 watch) survey=-BellWatchWalk ;;
 orchard) survey=-BellOrchardSurvey ;;
 coast) survey=-BellCoastSurvey ;;
 register) survey=-BellRegisterSurvey ;;
 mend) survey=-BellMendSurvey ;;
 ferry) survey=-BellFerrySurvey ;;
 doors) survey=-BellDoorSurvey ;;
 walk) survey=-BellStairWalk ;;
 yard) survey=-BellYardSurvey ;;
 *) echo 'Use slopes, watch, orchard, yard, doors, coast, register, mend, ferry, walk or weather.'; exit 2 ;;
esac
root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
mkdir -p Saved/Logs
review=$(mktemp -d "$PWD/Saved/Logs/Slopes.XXXXXX")
echo "Review files in $review"
"$editor" "$PWD/Shardverse.uproject" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellTestWorld -BellRoadSurvey -BellVergeTurn "$survey" \
 -NoSplash -NoLiveCoding -unattended -nosound -NoSteam "${shard_startup[@]}" "-ExecCmds=$shard_graphics" \
 "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
 "-abslog=$review/survey.log" >"$review/output" 2>&1
python3 Tests/check_slopes.py "$review/survey.log" "$PWD/Saved/Screenshots/MacEditor" "${SHARD_QUALITY:-balanced}" "${1:-slopes}"
