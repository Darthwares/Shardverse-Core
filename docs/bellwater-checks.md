# Bellwater playtest checkpoint

Use `git log -1 --format=%H -- docs/bellwater-checks.md` to identify the revision recorded here. Use a separate working copy for playtests. Keep the normal host save private. See [play and controls](bellwater.md) and [optional art](art-library.md).

## Repeat the checks on Mac

```sh
set -e
node creator/check-owner.mjs
npm ci --prefix creator --ignore-scripts
npm test --prefix creator
clang++ -std=c++20 -Wall -Wextra -Werror Tests/Duel.cpp -o "$TMPDIR/worldtest"
"$TMPDIR/worldtest"
zsh -n Bellwater.command
./Bellwater.command build
./Tests/Journey.command
```

The native checks cover four spell kits, invalid casts, history transitions, weather and trail slopes. Journey runs Unreal on loopback port 17877 with rendering disabled. It copies the editor build and configuration to a temporary project, links Content and creates separate saves. Each run starts a VoidSlinger, fights three echoes, decides the fate of the crossing, visits the witness and returns to the bell. A second client joins after the memorial. The last server loads the flooded history. Inspect Saved/Logs/Journey.* for the individual stages. The test uses development-only input automation and needs the editor installed.

To reproduce the visual checks, run in a test checkout. The survey reads Saved/SaveGames/BellwaterTest.sav. Leave it absent for a fresh village or use a copy of the saved flood verdict. The camera visits the market at three hours, High Watch and the First Quay. Look under Saved/Screenshots/MacEditor after automatic exit.

```sh
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
 "$PWD/Shardverse.uproject" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellSurvey -BellTestWorld -NoLiveCoding -unattended
```

## Findings and next playable change

The initial crossing stranded the automated walker. A fixed stone landing closed the gap. Tests using the old Bellwater1 saves also reached both witnesses. The public art set launched separately without marketplace content. A second local client joined the normal host. Visual review caught an incorrect direction at zero distance and an opaque flooded road.

Next, give Brinefold a reason to visit after the memorial. Start with an inhabitant who can account for one of the missing names. Verify the trip from the market on foot with a companion and record collision faults on both return routes. A second physical machine, interrupted writes, death and return during an encounter, the performance of the full circuit, final character art and a packaged distribution still need validation. The public CI job runs the creator and portable native checks. The Unreal tests run locally.
