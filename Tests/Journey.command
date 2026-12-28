#!/bin/zsh
# Run after ./Bellwater.command build. Use a disposable project and fresh saves.
set -eu
cd "${0:A:h:h}"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
engine="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
editor="$engine/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[[ -x "$editor" && -f Binaries/Mac/libUnrealEditor-Shardverse.dylib ]] || { echo 'Build Bellwater first.'; exit 1; }
port=17879
[[ ${1:-} != undertow ]] || port=17893
[[ ${1:-} != mend ]] || port=17885
[[ ${1:-} != court ]] || port=17884
[[ ${1:-} != homeward ]] || port=17883
[[ ${1:-} != clearance ]] || port=17882
[[ ${1:-} != fault ]] || port=17881
[[ ${1:-} != west ]] || port=17880
[[ ${1:-} != walk ]] || port=17877
[[ ${1:-} != lights ]] || port=17878
if lsof -nP -iUDP:$port >/dev/null; then echo "Test port $port occupied."; exit 1; fi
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
if [[ ${1:-} == mend ]]; then
 save=Saved/SaveGames/BellwaterTest.sav
 echo 'Bellwater3 3 2 2 1' > "$save"
 cp "$save" "$logs/original.sav"
 mkdir "$save.next"
 launch host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellMend
 expectlog host "listening on port $port"
 launch release 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellMendTo=1
 expectlog release 'Observed mending 0'
 expectlog host 'Could not save Bellwater.'
 expectlog release 'Line preserved during save failure 0'
 cmp "$save" "$logs/original.sav"
 rmdir "$save.next"
 expectlog release 'Observed mending 1'
 grep -qx 'Bellwater4 3 2 2 1 1' "$save"
 # The first visitor also tries to crank from the ferry. The guest must
 # still see the open job before taking it at the stall.
 cp "$save" "$logs/loose.sav"
 touch "$save.next.hold"
 launch wind 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellMendTo=2
 expectlog wind 'Observed mending 1'
 expectlog wind 'Line preserved during save failure 1'
 cmp "$save" "$logs/loose.sav"
 grep -qx 'Bellwater4 3 2 2 1 2' "$save.next"
 rm "$save.next.hold"
 expectlog wind 'Observed mending 2'
 expectlog release 'Observed mending 2'
 grep -qx 'Bellwater4 3 2 2 1 2' "$save"
 [[ $(grep -c 'Brinefold mended' "$logs/host.log") == 2 ]]
 stopgame
 launch restored '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellMend
 expectlog restored "listening on port $port"
 launch late 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellMendTo=0
 expectlog late 'Observed mending 2'
 stopgame
 # Restart from the actual intermediate save, before anyone winds the line.
 cp "$logs/loose.sav" "$save"
 launch middle '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellMend
 expectlog middle "listening on port $port"
 launch guest 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellMendTo=0
 expectlog guest 'Observed mending 1'
 cmp "$save" "$logs/loose.sav"
 stopgame
 echo 'Bellwater4 3 2 2 0 2' > "$save"
 cp "$save" "$logs/invalid.sav"
 launch invalid '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port
 expectlog invalid 'Invalid Bellwater save. Preserving file.'
 stopgame
 cmp "$save" "$logs/invalid.sav"
 exit 0
fi
if [[ ${1:-} == court ]]; then
 launch host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellCourtWalk
 expectlog host "listening on port $port"
 launch visitor 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' -BellCourtWalk
 expectlog visitor 'Dyers court visitor phase 4'
 launch partner 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' -BellCourtWalk -BellPartner
 expectlog partner 'Dyers court visitor phase 4'
 for i in {1..20}; do
   if [[ $(grep -c 'Dyers court host phase 4' "$logs/host.log") == 2 ]]; then
     grep 'Dyers court host' "$logs/host.log"
     if grep -qE 'recovered player below shore|: Error:' "$logs"/*.log; then exit 1; fi
     exit 0
   fi
   sleep 1
 done
 echo 'Both crossings must also finish on the host'
 exit 1
fi
if [[ ${1:-} == undertow ]]; then
 launch shore '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellUndertow
 expectlog shore "listening on port $port"
 launch swimmer "127.0.0.1:$port" -game -BellUndertow
 expectlog swimmer 'Undertow grounded on bank'
 grep 'Undertow wading' "$logs/swimmer.log"
 grep 'Undertow received bank' "$logs/swimmer.log"
 grep 'recovered player below shore.*(bank)' "$logs/shore.log"
 if grep -Eq ': Error:|Fatal error|Bellwater saved' "$logs"/*.log; then exit 1; fi
 exit 0
fi
if [[ ${1:-} == clearance ]]; then
 launch ground '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellCheckRoad
 expectlog ground 'Road clearance faults'
 grep -E 'Road obstruction|Road clearance faults' "$logs/ground.log"
 if grep -Eq 'Understory pool|Bellwater rain upload|Outer sound and skerries|Reach heath|Watch slope|three hives' "$logs/ground.log"; then
   echo 'Dedicated server allocated client scenery'; exit 1
 fi
 grep -q "Watch court faults 0 of 309" "$logs/ground.log"
 grep -q "Watch ledges 36" "$logs/ground.log"
 grep -q "Ridge hull verification passed 192" "$logs/ground.log"
 grep -q "Hive approach faults 0 of 219 and 3 solid hives" "$logs/ground.log"
 grep -q "Orchard clearance faults 0 of 240" "$logs/ground.log"
 grep -q "Ferry spring arm and shelter boundary 8 of 8" "$logs/ground.log"
 grep -q "Register approach and counter passed" "$logs/ground.log"
 grep -q "Ferry roof hits 20 of 20" "$logs/ground.log"
 grep -q "Ferry clearance faults 0 of 204" "$logs/ground.log"
 grep -q "Brinefold clearance faults 0 of 111" "$logs/ground.log"
 grep -q 'Road clearance faults 0 of 9374' "$logs/ground.log"
 exit 0
fi
if [[ ${1:-} == fault ]]; then
 save=Saved/SaveGames/BellwaterTest.sav
 echo 'Bellwater2 3 2 2' > "$save"
 cp "$save" "$logs/original.sav"
 # A directory occupying the temporary file path simulates a write failure.
 mkdir "$save.next"
 launch blocked-host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellStation=0
 expectlog blocked-host "listening on port $port"
 launch visitor 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellObserve=1 -BellIgnite
 expectlog blocked-host 'Could not save Bellwater.'
 cmp "$save" "$logs/original.sav"
 if grep -q 'Observed 1 signal lights' "$logs/visitor.log"; then exit 1; fi
 rmdir "$save.next"
 expectlog visitor 'Observed 1 signal lights'
 grep -qx 'Bellwater3 3 2 2 1' "$save"
 stopgame
 echo 'Bellwater3 3 2 1 3' > "$save"
 cp "$save" "$logs/invalid.sav"
 launch invalid-host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port
 expectlog invalid-host 'Invalid Bellwater save. Preserving file.'
 stopgame
 cmp "$save" "$logs/invalid.sav"
 echo 'Rejected invalid history and recovered from failed save'
 exit 0
fi
if [[ ${1:-} == west || ${1:-} == homeward ]]; then
 flag=-BellWest; station=0; count=1; start='West departing Brinefold'; end='West reached High Watch signals 3'
 if [[ $1 == homeward ]]; then
  flag=-BellHomeward; station=2; count=3; start='Homeward departing'; end='Homeward complete'
 fi
 echo "Bellwater3 3 1 2 $count" > Saved/SaveGames/BellwaterTest.sav
 launch route-host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellStation=$station "$flag"
 expectlog route-host "listening on port $port"
 launch leader 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' "$flag"
 expectlog leader "$start"
 launch partner 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' "$flag" -BellPartner
 expectlog partner "$start"
 for i in {1..960}; do
  if grep -qE '(West|Homeward) stalled|recovered player below shore|: Error:' "$logs"/*.log; then
   grep -E '(West|Homeward) stalled|recovered player below shore|: Error:' "$logs"/*.log
   exit 1
  fi
  if grep -qF "$end" "$logs/leader.log" && grep -qF "$end" "$logs/partner.log"; then
   grep -qx 'Bellwater3 3 1 2 3' Saved/SaveGames/BellwaterTest.sav
   echo "Both visitors completed $1"
   exit 0
  fi
  for p in "${pids[@]}"; do kill -0 "$p" || exit 1; done
  sleep 1
 done
 echo 'Route timed out'; exit 1
fi
if [[ ${1:-} == lights ]]; then
 echo 'Bellwater2 3 2 2' > Saved/SaveGames/BellwaterTest.sav
 for n in 0 1 2 3; do
  launch "host$n" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port -BellStation=$n
  expectlog "host$n" "listening on port $port"
  expectlog "host$n" "restored 3 2 2 signals $n"
  if (( n==3 )); then break; fi
  count=$((n+1))
  launch "keeper$n" 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellObserve=$count -BellIgnite
  expectlog "keeper$n" "Observed $count signal lights"
  launch "guest$n" 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 30' -BellObserve=$count
  expectlog "guest$n" "Observed $count signal lights"
  grep -qx "Bellwater3 3 2 2 $count" Saved/SaveGames/BellwaterTest.sav
  stopgame
 done
 exit 0
fi
if [[ ${1:-} == walk ]]; then
 echo 'Bellwater2 3 1 2' > Saved/SaveGames/BellwaterTest.sav
 launch walk-host '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port
 expectlog walk-host "listening on port $port"
 launch walker 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' -BellWalk
 expectlog walker 'Bellwater walk departing market'
 for i in {1..840}; do
  if grep -qsF 'Bellwater walk complete' "$logs/walker.log"; then
   grep 'Bellwater walk' "$logs/walker.log"
   grep -qx 'Bellwater3 3 1 2 1' Saved/SaveGames/BellwaterTest.sav
   grep -q 'Walk grade y=1100 .*found=1' "$logs/walker.log"
   if grep -qE 'Walk grade .*found=0|recovered player below shore' "$logs/walker.log" "$logs/walk-host.log"; then
    echo 'Collision regression on the salt road'
    exit 1
   fi
   exit 0
  fi
  if grep -qsE 'walk stalled|walk invalidated|: Error:' "$logs/walker.log"; then
   tail -6 "$logs/walker.log"
   exit 1
  fi
  kill -0 "$pids[-1]" || exit 1
  sleep 1
 done
 echo 'Walk did not complete'; exit 1
fi
for branch in dry flood restart; do
 args=()
 if [[ $branch == dry ]]; then args=(-BellRing); verdict=1
 elif [[ $branch == flood ]]; then mv Saved/SaveGames/BellwaterTest.sav "$logs/dry.sav"; verdict=2
 fi
 launch "$branch-host" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' -server -MULTIHOME=127.0.0.1 -port=$port
 expectlog "$branch-host" "listening on port $port"
 if [[ $branch == restart ]]; then expectlog restart-host 'restored 3 2 2'; break; fi
 launch "$branch-player" 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' -BellExercise -BellJourney "${args[@]}"
 expectlog "$branch-player" "observed verdict $verdict names 2 goldwings 1"
 launch "$branch-late" 127.0.0.1:$port -game '-ExecCmds=t.MaxFPS 60' -BellExercise
 expectlog "$branch-late" "observed verdict $verdict names 2 goldwings 1"
 stopgame
done
