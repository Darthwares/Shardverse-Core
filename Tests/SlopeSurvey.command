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
if [[ -n "${BELLWATER_APP:-}" ]]; then
  bundle=$(plutil -extract CFBundleIdentifier raw "$BELLWATER_APP/Contents/Info.plist")
  [[ "$bundle" =~ '^[A-Za-z0-9][A-Za-z0-9.-]+$' ]] || exit 1
  # The signed game can only write to its own app container.
  review="$HOME/Library/Containers/$bundle/Data/Library/Caches/Bellwater-$(uuidgen)"
  mkdir -p "$review/user"
  run=("$BELLWATER_APP/Contents/MacOS/Shardverse" "-UserDir=$review/user")
  frames="$review/user/Saved/Screenshots/Mac"
else
  mkdir -p Saved/Logs
  review=$(mktemp -d "$PWD/Saved/Logs/Slopes.XXXXXX")
  frames="$PWD/Saved/Screenshots/MacEditor"
  run=("$editor" "$PWD/Shardverse.uproject")
fi
echo "Review files in $review"
"${run[@]}" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellTestWorld -BellRoadSurvey -BellVergeTurn "$survey" \
 -NoSplash -NoLiveCoding -unattended -nosound -NoSteam "${shard_startup[@]}" "-ExecCmds=$shard_graphics" \
 "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" \
 "-abslog=$review/survey.log" >"$review/output" 2>&1
python3 Tests/check_slopes.py "$review/survey.log" "$frames" "${SHARD_QUALITY:-balanced}" "${1:-slopes}"
if [[ "${BELLWATER_REQUIRE_NERA:-0}" == 1 ]]; then
  grep -qF 'Bellwater local assembled player active: /Game/MetaHumans/Nera/BP_Nera.BP_Nera_C' "$review/survey.log" || {
    echo 'Nera never became the local player. Inspect appearance and animation warnings.'
    exit 1
  }
fi
