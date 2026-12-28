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

To reproduce the visual checks, run in a test checkout. The survey reads Saved/SaveGames/BellwaterReview.sav. Leave it absent for a fresh village or use a copy of the saved flood verdict. The camera visits the market at three hours, High Watch and the First Quay. Look under Saved/Screenshots/MacEditor after automatic exit.

```sh
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
 "$PWD/Shardverse.uproject" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellSurvey -BellTestWorld -NoLiveCoding -unattended
```

## Findings and next playable change

The initial crossing stranded the automated walker. A fixed stone landing closed the gap. Tests using the old Bellwater1 saves also reached both witnesses. The public art set launched separately without marketplace content. A second local client joined the normal host. Visual review caught an incorrect direction at zero distance and an opaque flooded road.

Next, give Brinefold a reason to visit after the memorial. Start with an inhabitant who can account for one of the missing names. Verify the trip from the market on foot with a companion and record collision faults on both return routes. A second physical machine, interrupted writes, death and return during an encounter, the performance of the full circuit, final character art and a packaged distribution still need validation. The public CI job runs the creator and portable native checks. The Unreal tests run locally.

## Balanced profile measurements

Mac mini with M4 Pro and 24 GB of unified memory, UE 5.9 editor game process on Metal, 1440×900 window at 80% internal screen percentage. Each focused run included 550 warmup frames followed by 1,700 samples. Timing is milliseconds. These are stationary views with optional local art installed. The shader cache was already populated.

| Scene | Frames/s | Mean frame | p95 frame | Mean GPU | p95 GPU |
|---|---:|---:|---:|---:|---:|
| Market day | 45.0 | 22.23 | 22.38 | 15.32 | 18.31 |
| Market squall | 44.9 | 22.26 | 22.48 | 15.46 | 18.33 |
| High Watch | 45.0 | 22.24 | 22.37 | 15.02 | 18.44 |

The original Epic configuration showed LumenSceneUpdate spikes exceeding 200 ms. An early balanced run while unfocused and sharing the machine with multiplayer tests delivered 18.8 FPS despite a 19.88 ms mean GPU time. Keep the game in front for foreground comparisons. The observations span different workloads and do not isolate focus as the sole cause. The first rain test wrote its CSV correctly but the original helper resolved its path from the app bundle. Reading it from Engine/Binaries/Mac fixed the reporting problem. Subsequent runs used the corrected helper.

The equipped build loaded 49,675 scenery instances, including 18,307 hierarchical instances, four StyleHex tree variants, four local house placements and both optional melee clips. Both stationary sword montages played in Unreal. The targeted echo dropped from 75 health to 61 then 42. The jump check detected falling movement. The isolated two-client journey passed both endings, late joins and restart. Repeat with an assembled character before accepting that configuration.

See [review gates](shard-quality.md) for missing coverage. The moving camera, prolonged party combat, character LOD transitions and different GPUs remain outside these results.

A separate checkout using only the public art and engine templates also built and ran the settings, attack and jump review. It reported zero optional house placements, two playing fallback montages, target health of 61 then 42, and airborne movement. To repeat, replace `-BellSurvey` with `-BellReview` in the capture command. The sequence uses scripted ability calls and a staged approach to an echo. It verifies animation playback and the settings layout, leaving physical mouse feel and the moving melee transition for manual review.
