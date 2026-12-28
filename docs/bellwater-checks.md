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

The native checks cover four spell kits, invalid casts, history transitions, weather and trail slopes. The default journey runs Unreal on loopback port 17879 with rendering disabled. It copies the editor build and configuration to a temporary project, links Content and creates separate saves. Each run starts a VoidSlinger, fights three echoes, decides the fate of the crossing, visits the witness and returns to the bell. A second client joins after the memorial. The last server loads the flooded history. Inspect Saved/Logs/Journey.* for the individual stages. The test uses development-only input automation and needs the editor installed.

To reproduce the visual checks, run in a test checkout. The survey reads Saved/SaveGames/BellwaterReview.sav. Leave it absent for a fresh village or use a copy of the saved flood verdict. The camera visits the market at three hours, High Watch and the First Quay. Look under Saved/Screenshots/MacEditor after automatic exit.

```sh
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
 "$PWD/Shardverse.uproject" '/Engine/Maps/Entry?game=/Script/Shardverse.BellMode' \
 -game -windowed -ResX=1440 -ResY=900 -BellSurvey -BellTestWorld -NoLiveCoding -unattended
```

## Findings and next playable change

The initial crossing stranded the automated walker. A fixed stone landing closed the gap. Tests using the old Bellwater1 saves also reached both witnesses. The public art set launched separately without marketplace content. A second local client joined the normal host. Visual review caught an incorrect direction at zero distance and an opaque flooded road.

The Lantern Road adds three keepers and three shared beacons. Two visitors completed the return from High Watch. Next, test rejoining at the market during each beacon stage. A second physical machine, interrupted writes, death and return during an encounter, the performance of the full circuit, final character art and a packaged distribution still need validation. The public CI job runs the creator and portable native checks. The Unreal tests run locally.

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

## Lantern Road regression

* After a terrain reimport, run Tools/TerrainCollision.py in the full editor. Check the section collision flag, full fallback triangle count and complex collision. The game waits for cold terrain compilation in editor builds before registering the components.
* Run `Tests/Journey.command walk` for the market to Brinefold round trip. This uses movement input and the normal interaction RPC on a disposable server. The early build lost collision north of the market. After the rebuild, all 581 vertical route probes found a surface and the walker activated the beacon and returned within a metre of the market origin. This took 9 minutes 27 seconds with no below-shore recovery. Probes alone do not prove a path is walkable.
* Run `Tests/Journey.command lights` for the flood verdict. A development server with an isolated test save places the first visitor by each keeper. The client lights the gauge. A second client joins from the market and checks all three visibility flags. All stages passed, including the final restart with three signals. These staging positions do not exercise the journeys between settlements.
* Substitute `-BellRoadSurvey` for `-BellSurvey` in the capture command above for three player-height views. The standalone road survey skips loading and writing world history. It stages the dry verdict, attempts an out-of-range interaction, then uses E at each stop.

### Review results on the development Mac

| Area | Result | Evidence |
|---|---|---|
| Shared world history | Passed locally | Both verdicts, memorial, late clients and restart passed on loopback. The separate flood save restored all three lanterns. |
| Region traversal | Partial | The northern return route passed. Two visitors walked from Brinefold to the register and onward to High Watch. Two visitors also completed the return via the ridge in a separate run. |
| Art review | Partial | Surveyed all three keepers with and without the local packs. Both sets have 21 collision footprints. The private build uses 19 local facades. The public build falls back to the shared models. The rampart now has a stone interior and keepers face the road. Widow’s Fold still loses detail against the bright horizon. |
| Character | Blocked | The Unreal Python settings check passed. Creator Core Data is missing, so all gameplay tests used the template character. |
| Remote play | Untested | Both network clients ran on one Mac. |
| High Watch frame budget | Passed locally | M4 Pro, 24 GB, Balanced at 1440×900 with local packs, fixed camera and template character. After 550 warmup frames, 1,700 samples averaged 45.0 fps at the cap. Frame time p95 was 22.41 ms and GPU time p95 was 18.50 ms. This excludes travel and combat. |

## Western road checks

* `Tests/Journey.command west` starts an isolated world with Brinefold lit. Only the initial spawn is staged. Two local network clients use movement input. The first visitor lights the register, the second lights High Watch, and both must see three signals before the server save is checked. This took about 7 minutes 26 seconds from the first departure. This run preceded the addition of roadside collision.
* `Tests/Journey.command clearance` passed on the updated dedicated server. A trace and capsule check at one-metre intervals on three tracks covered the register, high road and ridge. All 9,039 samples passed. This checks open space and slope, not the feel of movement or collisions inside a stop.
* `Tests/Journey.command fault` blocks a disposable save’s staging path, checks that the earlier file survives, allows a retry and verifies the lit gauge. It also loads a deliberately inconsistent history and compares the preserved bytes. Both passed. A power loss during replacement remains untested.
* `Tests/Duel.cpp` follows the directions from the market and earlier keepers in one-metre steps. The first implementation could turn a visitor back at the west gate. Add regression starts here whenever the roads change.
* Add `-BellWesternSurvey` to the `-BellRoadSurvey` command for staged views of the toll shelter, paired cups, wreck and two tide gauges. Review included daylight and a night squall. The cart now rests on the slope and the paving follows the collision surface. Some banks still lack understory and deep shadows obscure details at a distance.

With the terrain material and roadside stops installed, the High Watch benchmark passed again on the same M4 Pro at 1440×900 Balanced. The 1,700 warmed frames averaged 22.23 ms at the 45 fps cap. Frame time p95 was 22.38 ms, GPU p95 18.80 ms, game thread p95 1.44 ms and render thread p95 2.63 ms. This is a stationary view, not a full journey measurement.

The five views were also rendered from a fresh source export with only the engine template resources supplied locally. The public fallback reported 12 groups, three gauges and zero Provençal facades. The stall, well, cart and both upper gauges were visible. Some shadows and sparse vegetation remain evident in the public set.

## Watch, return journey and movement

* `Tests/Journey.command homeward` seeds an isolated server on port 17883 at High Watch. Two clients followed separate tracks to the market with all three fires lit. The first walk took 4 minutes 32 seconds. This run preceded the cosmetic residents and audio. It used the same road collision.
* The native test samples each of five paths at 20 Hz for 48 minutes of simulated time. It checks speed, turn continuity, departure counts, darkness and beacon responses. The client extracts a 450 cm stride over 1.5 seconds from the source animation.
* Replace `-BellSurvey` in the visual command with `-BellRoadSurvey -BellWatchReview -DeterministicAudio` on a clean disposable save. This standalone review omits hostile echoes and stages the ring, five camera positions and Pell's greeting. Inspect the six screenshots and listen to `Saved/BouncedWavFiles/BellwaterWatch.wav`. The second mix had an audible shoreline and a toll at two seconds. The rendered review showed Pell's dry-market reply and the night lamp lighting the road.
* The default journey passed again after the watch changes. Both decisions reached the memorial, both late visitors saw the correct history and restart restored the flooded result. Only the original dry visitor logged the toll. These clients use silent headless playback, so the network test verifies event delivery only.
* Run `Tests/NeraMotion.py` via Unreal's ExecutePythonScript command with AnimToTexture, IKRig, PythonScriptPlugin and EditorScriptingUtilities enabled in a disposable checkout. The old mannequin produced Control Rig warnings for clavicle and finger parent changes. The preflight now flags this mesh. Quinn passed and the editor produced 27 assets, including both strikes, the locomotion graph and its dependencies. The test also verifies refusal to overwrite that output. The separate MetaHuman assembly and in-game character review remain open.

### Market performance after the watch changes

The 1440×900 Balanced run **failed** both 33.33 ms limits. Across 1,700 frames the mean was 82.69 ms (12.1 fps), p95 frame time was 168.23 ms and GPU p95 was 34.87 ms. The first 200 measured frames had median frame and GPU times of 22.22 and 15.94 ms. At frames 1350–1549 the medians were 126.08 and 25.38 ms. macOS reported loginwindow as the foreground app during the capture. This run cannot isolate the cost of the new residents. Repeat with the game in focus before comparing it to the earlier market result. The profiler now prints medians in 200-frame windows on failure, with the full sample still used for the pass decision.

## Ropewalk review

Use the visual command with `-BellRoadSurvey -BellGateSurvey` in place of `-BellSurvey`. The standalone review stages five views. Look west from the edge of the market, compare the same night camera before and after speaking the name, check the north bend, then look east toward the market. The last rope must show a gap at first and a glass float after the memorial. The scripted change exercises the local visibility handler. It does not prove late-join rendering on a second machine.

The environment reviewer caught buried roots on the seam, an exposed north apron and a greeting that hid the clue. Planting now samples the collision surface at construction, blue and brass posts mark the bend and the interaction prompt has its own line at the Ropewalk. The route test adds 335 capsule and grade checks in five lanes at the two approaches. Run `Tests/Journey.command clearance` on a dedicated server. The total is 9,374.

Local outcome on UE 5.9, M4 Pro, Balanced at 1440×900. Both the equipped build and a fresh source export using local engine templates passed 9,374 clearance checks with zero soil trace misses. The equipped scene logged 50,161 instances and four optional forest variants. The export logged 46,451 instances and zero variants. Visual review of five frames each confirmed the restored light, north posts and reverse approach. The distant grass bank remains sparse, especially in the export. The dedicated sweep tests ground and capsule clearance only. Foreground performance, concurrent interaction prompts and late-join visuals remain untested for this pass.

## Hillside review

Build with `./Bellwater.command build` and run `./Tests/SlopeSurvey.command` from the root. Use `SHARD_QUALITY=economy ./Tests/SlopeSurvey.command` in a clean checkout for the second pass. The development client stages six views in a transient world, using the playable camera and capsule. The log checker verifies capture order, expected material, weather, ground contact and complete 1440×900 PNG files. It rejects a replay with an ungrounded pawn. Inspect the images separately.

* Compare the north fork, net yard, western ridge, High Watch, low hill angle and second gauge. Look for a visible route, anchored trees and stone, and a readable destination. The first rock material repeated in horizontal bands at Windward. Broken turf and smaller scale variation in the packed lookup reduce that repetition.
* Environment and physics review found the original optional cliff placement changed subsequent random samples and allowed large stones to disappear at the small verge cull distance. The new solid formations use a separate stream, public geometry and their own 510 m limit. The fitted trees remain decorative. Agent review covered source and placement assumptions. The primary review covered the rendered views and server traces.
* The equipped and clean dedicated runs each reported 7,780 ridge instances, 156 successful sampled hull traces and zero failures in 9,374 route tests. Traces sample one rock in fifty. The default isolated journey passed combat, dry and flooded decisions, both late joins and restart into the flooded memorial. It used local loopback and silent headless clients.
* The terrain comparison is a visual check. It does not resolve the previous frame budget failure. Far slopes near the crossing are still thinly planted. Shadows conceal some façades and the ridge squall needs stronger visible rain. Repeat with both graphics profiles on the same installed asset set for a timing comparison.
* The six final Balanced captures with optional assets and six Economy captures from the template-only export passed the capture checks. Paired positions agreed within 1 mm. The generator logged 8,513 candidate stands and 16,940 young trees before the authored roadside clearings in each configuration. The numbers describe placement, not per-frame visibility.

### Weather and face animation review

* Render check passed with `./Tests/SlopeSurvey.command weather` on Balanced and a clean exported game on Economy. Both recorded seven 1440 × 900 views with ground contact, alternating clear and wet at the ridge, Ropewalk and Brinefold, then returning to a dry ridge. One instance upload per run held 1,800 and 1,050 streaks respectively. The clean server returned zero route faults in 9,374 checks.
* Visual review found clearer silhouettes against mist at Brinefold and visible streaks against dark trees at Ropewalk. Near drops can catch too much light. Check shelter coverage and moving-camera continuity before signing off. No foreground frame-time pass yet.
* Character review passed the offline solve, reload, reference export and overwrite refusal checks in private CharacterStudio. A local synthetic timing reference yielded 116 solved frames, 99 changing controls and a 3.867 second clip. The source and output are excluded from Git. The character fitting gate remains blocked on Creator Core Data. The reference skeleton cannot establish the appearance of Nera or lip sync on her assembled face.
* Reopening the saved reference clip in a separate editor process found 260 float curves. Of these, 63 jaw or mouth curves changed by more than 0.001. Select a single animation sequence and run NeraVoice.py to repeat this check.
* The isolated Journey run passed dry and flooded decisions with both late clients and the restart restore. Each of the four client logs showed a rain upload. The three server logs showed none. Remote play and the finished face in motion remain untested.

### Ground cover and travel

Run `./Tests/SlopeSurvey.command` and `./Tests/SlopeSurvey.command weather` after the editor build. Check the North fork from road height. The hill should have irregular grass beds without foliage across the paving. Check the gauge again after leaving for Brinefold. The capture checker requires the same instance count for any revisited cell. A teleport can refill most of the pool. The reported CPU time measures the synchronous population function only, excluding render work, GPU time and the rest of the frame.

* Review identified an empty terrain colour input in the optional foliage, potential growth through outer plots, repeated height evaluations and abrupt public foliage culling. The private variant now uses the source gradient. Plot centres have additional exclusions. Each tile caches its terrain nodes and aligns clumps to the triangle plane. Public foliage has separate fading materials.
* Tests/Duel.cpp checks 10,752 sample planes against all three vertices across fine and coarse grids. Regenerating the 4,096-square road mask after sharing the road function produced identical bytes.
* The first warmed survey position exercises a partial diagonal refill and immediate return. Check the recovery marker and the saved cell population before accepting a capture. This simulates cell selection in the pool. The pawn stays still during the probe. Test fast manual strafing and zoom changes separately.
* The scatter checker rejected modified logs with a stale cell, an oversized batch or a mismatched return count. Distant hills beyond the grass draw distance are still sparse. The settlement perimeter still needs a visual pass for the transition from gardens into the wider meadow.
* UE 5.9 on the M4 Pro passed the seven Balanced weather views with the local grass and six clean Economy slope views. Both passed the reversal check. At the ridge the Balanced population returned to 5,954 after reversal and after visiting two other locations. CPU refill p95 was 0.340 ms across 63 Balanced samples and 0.052 ms across 81 Economy samples. These are different scenes and mesh sets, captured at the login window with other jobs running. They do not establish an FPS improvement. The clean dedicated clearance run logged no rain or foliage pool and zero road faults in 9,374 checks.
* The full isolated Journey rerun exited successfully. Both decisions, both late joins and restart restoration passed. Only the four client logs recorded the pool. Remote play remains untested.

### Kin Orchard and startup memory

* Run `./Tests/SlopeSurvey.command orchard`. It sets the player down at the north fork once, then climbs using character movement. Inspect the entrance, both rows, the middle of the climb and the last tree twice. The test sets the replicated memorial field locally in an isolated standalone world and calls the tide handler. Compare the same position with cold and lit glass. The change of state here is scripted. The separate network journey covers the real decision, late join and persistence.
* The Mac editor reported Metal command buffer allocation failures during the first local launches. The first failure named the radiance cache. Selecting the Balanced lighting method before the world loaded did not fix the failure alone. Reducing the number of shrubs alone did not fix it either. The public build reached gameplay on the same host. The local build then completed the climb and the six-view terrain survey with a 192 MB Nanite streaming pool, 1,536 virtual shadow pages and Metal pooled-resource purging requested at startup. The survey verifies the pool, page count and lighting configuration in the engine log. This combination remains a tested mitigation. The failing command label changed across launches, and the evidence does not identify a single cause. Cinematic remains a separate, untested memory budget.
* The M4 Pro local Balanced and public Economy climbs both reached the last tree. The public run climbed 23.16 m and recorded five grounded positions including the paired lamp views. Dedicated clearance tested 240 points on the new path and 9,374 on the wider network. The orchard has independent solid trunks. The distant windbreak foliage is decorative and the server skips it. Check the fit of collision against irregular tree roots separately.
* The final six-view slope run passed on both Balanced with optional assets and Economy without them. Both generated 223 groups and 2,420 shrubs. At Windward, direct light still makes the local leaves very bright. The original directional pass placed the trees behind the view. The corrected pass shows them along the visible slopes above the road. Foreground timing, fast camera turns and a long-session memory test remain open.
* The local two-client journey passed both decisions, both late joins and restart recovery. Orchard lamp appearance was inspected in the standalone survey. A remote friend has not yet verified the lamp in a separate client.

### MetaHuman dialogue timing

Character and animation review on M4 Pro, Unreal 5.9, unattended NullRHI. The reviewer flagged the uncovered final two frames. The revised reference sequence sets Keep State on the face section. A fresh process ran [NeraRehearsal.py](../Tests/NeraRehearsal.py) with CharacterStudio and the private BellWatch fixture. It reloaded both tracks at 30 fps, checked the completion setting, 118 frames of audio coverage and 116 facial frames with 63 changing speech curves. It rejected a duplicate sequence and a missing actor. This passes the asset timing check. Rendered playback, lip sync, the assembled Control Rig export and character performance remain untested. The test depends on private content and is excluded from public CI.

### Brinefold at the first beacon

Run Tests/SlopeSurvey.command yard on Mac after building. It keeps the gameplay camera, HUD and player collision active for six views. The dusk pair looks back down the road from the same point, first with zero signals and then one. These shots set the world state locally. Tests/Journey.command lights exercises the separate network path with a keeper and a late guest at each of the three stations.

The independent review flagged four risks. The cloth now moves primarily across its hanging plane, the authoring script checks both textures before changing either graph, the importer checks the top seam and bounds, and the survey rejects a missing material usage flag. CheckVowLamps inspects the registered components on the client. VowLamps.swift samples the four lamp centres in the rendered images. It requires at least 45 of 81 pixels at each centre to shift to a warm highlight. Swapping the two captures must fail. If the review camera changes, inspect the new pair and update the coordinates.

The first balanced runs gave inconsistent shadow fill. A scene capture at startup was a possible cause. The client now uses the DaylightAmbientCubemap from Unreal's MapTemplates with the existing clock and weather tint. The survey checks that the cubemap loaded. Keep the fallback scene capture for an installation without the template. Check the sunlit road, Vey’s shaded side and the dark glass at dusk when changing exposure.

Verified on the development Mac mini M4 Pro with UE 5.9. The dedicated server reported no clearance faults across 111 Brinefold, 240 orchard and 9,374 main road probes. The three station saves survived restart and all six keeper and guest observations found the four Brinefold lamp components with the expected parent visibility. The separate two-player journey passed dry and flood outcomes, late join and restart on this machine. The network tests ran before the final client-only cubemap change. Remote hosting, player movement through the full route and frame budgets need separate checks.

The final Balanced launch with local assets and the Economy source export each passed the six-view yard survey at 1440 × 900. All four lamps changed across 81 of 81 sampled pixels in both runs. The reverse-order control failed as expected. Door thresholds on high foundations and the sparse ground beyond Vey remain visible art issues.

### Dyers’ Court and village thresholds

Run these after an editor build. Keep the render sessions separate from the network tests on a 24 GB Mac. Record local and source-only results separately.

* World art and narrative. Run `Tests/SlopeSurvey.command doors`. Inspect the four houses, the west steps, court, two views of the blue vat and the route back. The workshop roofs should frame the passage and the folded cloth should touch both rails. The name must appear only after the first beacon. At 1440 × 900 the checker compares the board in shots seven and eight. It checks the spread of the new strokes, not spelling. Read the letters in the image as well. The first camera hid part of the board behind the player. That pair fails the test.
* Movement. Run `Tests/SlopeSurvey.command walk`. Each street placement starts a walk using normal character input. Check the landing, ground beyond the landing or back on the street, second ascent and final descent. Reject a fall, skipped stop or a missing view of the west passage. The other house doors remain closed.
* Network. Run `Tests/Journey.command court` with the isolated save. The host verifies four stops on each side of the passage, offset 58 cm from the centre. Retest the full `Tests/Journey.command` separately. This checks local loopback. It does not measure an internet connection.
* Renderer. Repeated Metal allocation failures occurred during launches around parallel network and build activity. Balanced now requests 896 MB of texture streaming, 160 MB of Nanite streaming and 1,024 virtual shadow pages. Economy uses 640 MB, 128 MB and 768 pages. The RHI must report the requested texture pool at startup. UE 5.9 StreamingManagerTexture logs a new size only on change, so reject any later mismatch. These values are cache budgets, not measurements of residency. Serialization and smaller budgets were tested together. Neither change alone is proven to prevent failures. Cinematic is unchanged.

On the M4 Pro Mac mini the editor build, both court crossings, dry and flood journeys, late arrivals and restart passed. The nine local Balanced views showed the six flights, lit passage and readable LYSA on the blue vat after the signal. The new letters spanned 121 pixels. Keep the earlier frame budget failure open until a focused session can be measured.

All 20 Balanced walking stops passed. The source export had zero clearance faults in 111 village, 240 orchard and 9,374 road probes. Its first Economy views still showed blank walls above the steps. The public smithy and houses use a different forward axis from their optional replacements. Turning them by −90 degrees and exchanging the footprint axes puts their doors on the landing side. Verify both the south and north views. The east view can hide the entrance behind the player. The network and walking runs preceded this client-only fallback adjustment. The shared stair geometry did not change.

The final source-only Economy survey passed all nine views. The 640 MB pool remained stable and the lettering spanned 121 pixels. Reversing the Balanced pair and injecting a simulated resize into a copy of its log each failed as expected.

### Last Ferry

Build the editor, then run each check separately. Test both an installed checkout and an export with only tracked assets.

* World and story review. Run `Tests/SlopeSurvey.command ferry` for seven views. Look for a clear line to the lamps from the north, two eyes facing the road, plain timber overhead in the squall and a clear exit in both directions. Read the clues before and after Vey remembers Lysa. Inspect the underside by looking up. A shot looking down the road alone missed the duplicated hull paint in the first material.
* Movement and camera review. Run `Tests/Journey.command clearance`. Require 129 clear points on the north road and 75 through the shelter, 20 traces against the actual hull from both sides and eight sphere sweeps using the spring arm defaults. The narrow ends must leave open corners. The overlap tests sample standing room and floor contact. They do not simulate traversal by a player.
* Rendering review. Run `Tests/SlopeSurvey.command weather` after changing the rain. Inspect the exposed crossings as well as the two storm views beneath the ferry. The independent reviewer found that the original mask ended at the gunwale, leaving most of the upper cavity exposed. The final shader evaluates five heights along the wind vector. The same [calculation](../Source/Shardverse/FerryRain.inl) runs in [Duel.cpp](../Tests/Duel.cpp) for the upper cavity, open sky, tapered bow, sides and wind drift. The numerical checks do not verify individual GPU pixels. The material approximates plank curvature and can soften the boundary at the eaves.

On the M4 Pro Mac mini with UE 5.9 the installed Balanced and source-only Economy editor builds each passed the 204 standing probes, 20 roof traces, eight camera and boundary samples and seven-view ferry survey at 1440 × 900. The independent static review also prompted a wait for the hull mesh to finish compiling on a cold host. The seven-view Balanced weather survey showed exposed rain and wet paving at the ridge, Ropewalk and Brinefold and a clear ridge after return. The two shelter views showed the wooden underside and the changed text. Foreground grass crosses the low camera in the upward shot. The Economy bank has less cover than the local build. These runs do not establish frame budget compliance.

The isolated local Journey run passed both verdicts with a late player in each and restored the flood outcome after a server restart. This does not verify internet play or a two-person crossing under the boat.

### Nessa’s line

Run `Tests/SlopeSurvey.command mend` after building the editor. In the transient review world the first beacon is already lit. The test uses the regular server actions for the two repair steps. Inspect the full and empty reels from the same position, the net before and after winding, the work stop and the dusk view. The matching net frames check for new coral or lagoon pixels in each of seven separate areas. Reverse the pair to exercise the failure path. A different camera or resolution requires a new visual review.

Nessa visits the winding gear during the pause at the end of her first leg. The beacon time is shared across clients. If she is already resting when Vey lights the beacon she starts on the next round. The completed world restores her schedule from world time. The host does not tick her skeletal mesh. Run the native Duel tests for the before and after routes, the mid-pause case and turn and speed continuity through a 48-minute day. The review world checks her position against the reel at 14:06.

Run `Tests/Journey.command mend` on loopback. The test host places each visitor near the appropriate reel. The first visitor releases the line and tries to wind it from too far away. A second visitor at the stall must see the intermediate state, then both must see the completed catch. Test a blocked temporary write and a failure after writing but before replacement. Compare the last committed save byte for byte in each case. Restart at both stages and reject a repair without a beacon. The ordinary Journey suite separately exercises the two verdicts, late arrival and restart. The staged reel visits do not prove the walk between them or remote connectivity.

The independent review flagged replacement of the old save, stale dialogue and prompts hidden during a conversation. The game publishes a sibling file via the platform file layer on Mac and requests replacement on Windows. The test failure switch only applies in a non-shipping test world. This checks process-level replacement on the Mac. Power-loss durability, Windows and concurrent hosts using the same save have not been verified. Never run two hosts on a single world file.

Verified on UE 5.9 on the M4 Pro Mac mini. The loopback mend test passed both failures, a second client finishing the first client's work, both restart points and preservation of invalid history. The dry and flood story tests passed with late joins and a restart. The final counter dressing uses client batches and was added after the story run. The Balanced survey counted at least 320 new silk pixels per fish. The old camera hid the reel behind the player. The current views offset both prompts and show Nessa by the winding gear. Her placeholder idle pose does not manipulate the crank.

The tracked export passed clearance and all seven Economy views with at least 286 new dyed pixels per fish. The earlier empty counter now holds the mender’s yarn and bound fabric.

### Nera • reference face playback

The earlier timing check missed an empty actor binding. The original Review sequence loaded both tracks and returned no actor at frame zero. The animation reviewer also identified the transient component override. RigReview uses a skeletal actor template and a private mesh with the serialized Creator post-process class. The earlier sequence is retained for comparison.

Run [NeraRehearsal.py](../Tests/NeraRehearsal.py) via -ExecutePythonScript in an isolated CharacterStudio editor with the private RigReview and BellWatch_Directed fixtures. The test temporarily limits each spawn section in memory and seeks outside it before sampling each frame. This avoids stale component poses in an unattended editor. Check the log for the final regression marker. This Mac editor can return success even if Python fails.

M4 Pro, UE 5.9, NullRHI. The two reference sequences each evaluated 116 poses. Jaw control values matched 114 source key times within 0.001. The lip bone separation varied by 17.32 mm in both takes. Left and right B2 lid separation varied by 10.46 and 10.76 mm in the directed take. These are joint measurements. Visible eyelid contact, continuous playback with sound, the held tail, final face and gameplay remain unverified. Creator Core Data was absent. No private Epic asset or recording ships with these checks.

### Widow’s Fold • register checks

Run `Tests/SlopeSurvey.command register` at 1440 × 900 after building. Repeat in a clean export with `SHARD_QUALITY=economy`. Inspect the two approach views, the entry before correction, the reverse before Brinefold, the corrected entry, both routes home, dusk, the matched close views with and without light, and the hint while carrying the fifteenth name. Check that the sun and rings are upright on the physical book. The two close views use a temporary inspection camera. The survey calls the same page handler as play. Physical keyboard events and a human playthrough still need review.

* The image check measures edges along the illustrated rooftops and new ink to the left of the struck line. Blurry mips or a missing correction must fail. Material warnings for M_Folio and M_Keel also fail the survey.
* `Tests/Journey.command clearance` sweeps the dedicated server’s approach and checks the counter blocks a capsule. The book, trees and lamp have no authority over saves.
* `Tests/Journey.command lights` checks each keeper and late guest before restarting the host. The register lamp shares Tomas’s signal. Its lens and light are client scenery. The desk, marker and trunk collision shapes are shared.

The first review exposed a missing Nanite material flag on both the book and the older ferry. The import scripts now request the Nanite usage flag. The second pass exposed an empty physical page under the reader overlay. The image gate compares the matched cold and warm lens views and counts ink strokes on the physical left page. On the M4 Pro Balanced rerun it measured 2,065 dark ink pixels before lighting and 1,216 after. The preceding blank-page pair measured zero in both views. This is a fixed-camera regression test. It cannot grade the quality of the illustration.

The dedicated light journey passed all three beacon transitions, late arrivals and host restores with the lens registration check. A subsequent test revision also checks nonzero intensity and radius in the survey. The clean export passed the approach, counter and all 9,374 road samples. The desktop used the preview font because Expressway was absent. No foreground frame-time or final character approval is implied.

### The Needle and the outer sound

Run `Tests/SlopeSurvey.command coast` in Balanced, then use `SHARD_QUALITY=economy Tests/SlopeSurvey.command coast` in a clean export. Inspect all ten captures, especially the far end of the channel, the seaward view from the register, the exposed high road, the quay and the squall. The arch should fade from sight in heavy weather. The survey sets time and beacon state directly. The separate `Tests/Journey.command lights` exercises replication, late arrival and restart.

At 1440 × 900 the image check samples the opening against stone on three sides and looks for two independent warm lamp responses in the paired dusk views. The northern view also checks for unobstructed blue-grey terrain and sea. A flowering shrub in the original Economy run left only 11,491 of 16,380 samples clear. After trimming the windbreak the Economy rerun measured 16,289 clear samples and the pair of lamp responses measured 3,695 and 3,690 pixels. The threshold for the view is 14,000. Review these regions when moving a camera or changing the grade.

The local multiplayer run passed all three signal changes, each late guest and the final host restore. The clean dedicated build passed 9,374 road samples without registering the offshore display. These runs establish scene and gameplay behavior. They do not measure foreground frame pacing.

### MetaHuman reference motion

Run [NeraIdentity.py](../Tests/NeraIdentity.py) in a disposable, built Bellwater checkout with template animations provisioned. Supply `-ExecutePythonScript=<absolute path to Tests/NeraIdentity.py> -EnablePlugins=MetaHumanCharacter,IKRig,PythonScriptPlugin,EditorScriptingUtilities -nullrhi -unattended` to the editor. Check the log for the final pass line and review warnings even if the process returns success. The test writes to a unique local review directory and leaves the production Nera assets unchanged.

UE 5.9 retargeted the animation graph and 22 clips to the plugin's SKM_Body identity template. The test checked 13 poses per clip, subtracting pelvis travel so a static body moving across the ground cannot pass the stride check. Right hand excursion measured 116.4 cm and 89.5 cm in the two template attacks. The automatic mapper warned that the optional ik_hand_gun pin has no target. Bellwater attaches its swords directly to hand_l and hand_r. Keep this warning open for any weapon that uses IK helpers. Curves were absent in some source sequences.

This run used the reference skeleton without a rendered character. Repeat on the actual assembled body and inspect gait, planted feet, grip, cloth, hair, facial motion and frame time before enabling Nera. The separate Creator Core Data installation is still missing on this Mac.

### The Hush, hillside cover and Metal culling buffers

**Environment and assets.** Run `Tests/SlopeSurvey.command slopes` on the installed art and again with `SHARD_QUALITY=economy` in a public export. Check the orchard in the North fork view, dry and wet hillsides, both hives views and the reverse slope toward the village. The three pixel regions in VowLamps.swift count newly appeared warm highlights independently. These checks can detect a missing swarm. Inspect the animation and the planting around the hives by eye as well. The route uses the actual terrain and camera. The survey sets history directly, and both hive views have no beacon lit so that the name is the only story difference.

**Server and travel.** The first collision probe found no solid hives. The revised version uses named boxes on the terrain actor constructed before the dedicated server checks. The two outer hives moved 15 cm uphill so the rotated corners clear the approach. Run `Tests/Journey.command clearance` to check three lanes every 25 cm and trace all three boxes by name. The normal `Tests/Journey.command` exercises the memorial on both branches and tests the replicated result on the arriving guest. The headless check observes the swarm component and material. Only the rendered survey tests pixels.

**Renderer.** On the 24 GB M4 Pro, a Balanced survey failed during frame five with a Metal out-of-memory error reported on GPUSceneUpdate. The failed buffer label alone cannot identify the allocation that exhausted memory. In the installed UE 5.9 source, NaniteShared.cpp sets the desktop ceilings for nodes, candidate clusters and visible clusters to 2, 16 and 4 million respectively in binary units. Balanced and Economy now request 524,288, 4,194,304 and 1,048,576 per pass. From the buffer descriptors in NaniteCullRaster.cpp the nominal total for these three buffers falls from 216 to 54 MiB per set under the default cluster layout. Resource lifetime, aliasing and platform behavior affect actual residency. Cinematic is unchanged.

The six original Balanced views rendered with the revised ceilings before adding the new planting. The checker verifies the requested startup values and rejects the overflow diagnostics emitted by NaniteFeedback.cpp. A clean run does not prove those limits are sufficient on every shard. Keep the performance gate open until foreground timings, prolonged traversal, shadow-heavy scenes and rapid view changes pass on the target hardware.

**Local results.** The final Balanced run at 1440 × 900 counted 351, 284 and 409 newly lit pixels. The clean Economy rerun measured 362, 249 and 419. Both completed nine views without a logged Nanite buffer overflow. The dedicated export found three named obstructions at the hive centres and no faults in 219 approach samples, 240 orchard samples or 9,374 road samples. In the isolated journey, the first player and late guest observed all 36 registered lights for both verdicts. The host reloaded the flooded history with the name restored and zero beacon signals. These processes ran on one Mac. A second device, packaged distribution and a player-controlled route through the hives remain unverified. The public ground layer still looks thin in the gaps between the shrubs.

### Shared meadow and orchard forage

The public Economy reference is the view back toward the road from The Hush. Compare the light on both sides of the blades at the North fork, the patch across the Windward stones and the mixed flower beds around the hives. On a checkout with no private SaltGrass material, the 25-tile pool must report Marram. Check the corresponding populated install with StyleHex. Run `Tests/SlopeSurvey.command slopes` on both. Walk the orchard incline with `Tests/SlopeSurvey.command orchard` and run `Tests/Journey.command clearance` after rebuilding.

* Environment. The first public render revealed black back faces. The revised material uses a world-space normal and narrower blades. The shared elm fills roadside birch placements when the private pack is absent. An optional rock used to change the following rotation draws. The route now consumes the same draws in either install. The survey checks the pre-upload count of 12,928 shoulder tufts and 239 lowland trees before any later garden exclusions, and 418 plants at the hives.
* Rendering. Economy at the fork had 1,045 grass and fern instances across the pool before the change and 2,750 afterward. The new grass mesh has 120 triangles. Its material stays active across the fade interval, and its instance count increased. The nine-view run on the 24 GB M4 Pro at 1440 × 900 measured a p95 tile refill of 0.379 ms across 98 uploads versus 0.139 ms in the earlier sparse run. The two closest runs with the new beds gave 0.247 and 0.379 ms. Filtering plot exclusions per tile preserved all recorded cell counts. These observations establish no speedup. This timer covers the CPU work of replacing up to two foliage tiles. It excludes the GPU render and cannot establish the foreground frame budget.
* Asset review. Verify the local editor import log for “Marram ready” and check a clean export without the private mesh. Keep the Poly Haven grass in the authored gardens. The generated mesh and wind material are original project assets. Inspect the draw-distance transition during normal movement before release.

Both the public Economy and installed Balanced runs passed all nine views. The Balanced moving orchard test reached all five stops with ground contact, including the paired memorial state. P95 CPU refill measured 0.485 ms across 102 samples during the Balanced survey and 0.117 ms across 35 during the orchard climb. The dedicated collision check reported zero faults across the 9,374 road, 240 orchard and 219 hive approach samples. These checks ran at the login window. Foreground and remote multiplayer performance remain open.

### High Watch and the high pass

* Environment review. Use the fourth view of `Tests/SlopeSurvey.command slopes` at 09:00. Check the view over the player’s shoulders for two worn lanes, a clear approach to Sen and an exposed channel behind the mill. The first independent review caught repeated bright shrubs and a possible tree growing through a ledge. The revision excludes new trunks from expanded rock bounds and breaks the dense shrub rows with scree.
* Surface review. Run `python3 Tests/check_road_mask.py /tmp/T_LanternRoad.tga` after the bake in Tools/RoadMask.cpp. Both wheel lanes should have higher average stone exposure than the middle. The test rejects the old uniform paving. A separate render is needed to verify the imported texture.
* Collision review. Run `Tests/Journey.command clearance`. Probe every fiftieth regional outcrop and all 36 ledge centres for 192 vertical component traces. Overlapping rocks can answer the same trace. This measures coverage and cannot certify individual hulls. The server must skip Watch slope planting. The client survey separately checks the ledge count and planting ranges.

The 24 GB M4 Pro on UE 5.9 reported 36 ledges, 49 pines and 84 shrubs in both the installed Balanced build and a clean Economy export. Both dedicated checks passed all 192 probes and reported zero road faults across 9,374 samples. The independent reviewer confirmed the revised approach keeps Sen and the gate visible. The screen was locked during these captures. The foreground performance gate and moving-camera inspection on the ridge remain open.

### Sen’s fifteen panes

Run `Tests/SlopeSurvey.command watch` on the built game. The disposable standalone world starts 65 metres from Sen with the register corrected. It walks down the wheel tracks, invokes the regular interaction, inspects the wall, turns in place and returns uphill through a squall. It moves the clock between scenes to give repeatable lighting. Only the initial placement is a teleport. Require ten grounded views with a completed foliage refill at every stop, including Ansel, the return along the wall and the corner back to the high road. Compare the matched dusk pair and look for three groups of five distinct new lights. A temporary upward review angle let the player obscure one pane, which the pixel check rejected. Keep the face of the tower and all fifteen lights in the player’s sightline for this comparison. Normal players have free camera control.

Run `Tests/Journey.command lights` to verify the same presentation actor on an interacting client and a late arrival after each stage. The headless observer checks that all fifteen glass instances are registered, share the lantern material and follow the last signal actor’s visibility. It cannot check what the glass looks like. Run the visual check separately in Balanced and a clean Economy export. For the server run `Tests/Journey.command clearance` after changing the foot of the wall.

**Result on the 24 GB M4 Pro, UE 5.9.** The installed Balanced and clean Economy runs passed seven views each and counted five distinct newly lit cores per span. The environment reviewer verified the brackets, shadows and transitions on the first capture. The final comparison moved the camera sideways to clear the player. Economy passed 9,374 dedicated road samples. The loopback keeper and guest observed stages one through three and the fourth host restored three signals. Remote machines, live player input and foreground frame timing remain untested for this change.

### Ansel’s round

* Run the C++ Duel test for a full in-game day at 20 samples per second. Require continuous speed and turning across shifts, a return to the west panes on every round and paving under his feet. Test both lit and unlit position tracks.
* In the watch walk, verify the player reaches Ansel by walking from Sen. The test calls the ordinary greeting at the same position with three temporary histories. Check the cold glass, the flooded crossing and the other shore. The dry branch is the one photographed. The branch comparison does not write any save or replay the earlier quests.
* Run the dedicated clearance check. It samples the approach, walk and spur at quarter-metre increments on the centre and both sides, for 309 capsule and floor checks. Check for a clear turn in the rendered courtyard as well. A capsule trace cannot see decorative vegetation.

**Results on the 24 GB M4 Pro, UE 5.9.** The installed Balanced and clean Economy builds each passed ten grounded captures, all three greeting checks, the fifteen-pane comparison and 309 courtyard probes. The reviewer flagged a hand-contact claim and weak contrast between the gold coat and yellow flowers. The revision puts the speaker on the path beside ferns and purple flowers. The clean loopback journey also passed dry, flood, both late arrivals and restart. This journey checks the earlier shared history separately from the staged greeting.

For each branch, sample the headless UnrealEditor server PID using macOS ps once per second after the test reports the listening socket. Take the first 39 readings of RSS in KiB and cumulative CPU time. Divide the change in CPU seconds by the elapsed monotonic time. Clients ran locally. These windows include initialisation and waiting for a client. They do not measure steady concurrent load.

| Branch | Elapsed | Mean CPU as share of one core | Median RSS | Maximum sampled RSS |
|---|---:|---:|---:|---:|
| Dry | 40.7 s | 8.5% | 945 MiB | 2,218 MiB |
| Flood | 39.6 s | 3.0% | 2,213 MiB | 2,213 MiB |

The runs differ in memory residency and client timing. Do not infer a branch cost or size a guild host from this comparison. Repeat with a cooked standalone server and remote players over a sustained session.

### Standalone Mac and character checks

Build with `./Tools/PackageMac.command` using the staged source. Set BELLWATER_APP to the absolute path to Shardverse.app inside the resulting Play Bellwater folder.

```sh
export BELLWATER_APP="/absolute/path/to/Play Bellwater/Shardverse.app"
codesign --verify --deep --strict "$BELLWATER_APP"
Tests/SlopeSurvey.command watch
Tests/PackagedJourney.command
python3 Tests/StageNera.py
```

On the M4 Pro Mac mini with 24 GB, the Development package cooked Entry and the dynamically loaded Bellwater content. The balanced High Watch survey recorded ten grounded views and fifteen distinct memorial lights. The packaged app omits the editor screenshot trace. Each test gets a fresh container cache and checks sequence numbers and capture times against the corresponding camera stops. The reversal probe restarts if initial spawn and first camera stop land in different cells.

The loopback test used a listen host, questing player and late observer with rendering disabled. Both choices reached two names and one goldwing. The restarted hosts restored phase 3, the corresponding verdict and both names. The test binds port 17894 and uses private test saves. It measures neither remote latency nor foreground frame time. A second physical Mac is still required. Engine warnings include the Fab dependency on ToolsetRegistry and the CSV profiler tool registration. Expressway remains absent from the clean package.

The private Nera cook refused missing inputs. Three staging tests covered the runtime folder boundary, missing strike and linked file. With BELLWATER_REQUIRE_NERA=1 the complete mannequin survey failed the identity check as intended. CharacterStudio reloaded the scratch take with 63 changing speech curves and passed its speech and blink checks. The motion tool now checks 13 poses per clip on the selected body, relative to the pelvis, before reporting validation. The 22-clip reference test covers both attacks, eight directions at two speeds, idle, jump, fall and land. None of these tests establish visual quality on a dressed assembled actor.

The launcher smoke test added isolated user and log paths plus BellTestWorld to the command. The game loaded Reach and applied the 45 FPS cap. This is a setting, not a throughput measurement. The Mac audio device reported a sample rate query warning before the mixer started. Listening quality remains unchecked.

Run the packaged tests sequentially. When the launcher, network and graphics checks overlapped, one guest logged UGameEngine::HandleExitCommand and exited before the first verdict. The cause remains undetermined. Both branches passed on the final app when the journey ran alone.

### Signal mill

Run `Tests/SlopeSurvey.command watch` with the editor and a standalone Development package. Twelve stops now include the original view directly up the road, then a turn back from the flower verge after the squall. The final two images share a camera position and sample one second of mill time. Compare the red seams, shaft, shadow, roof clearance and doorway. The checker compares all twelve angles against world time and rejects a missing rotor or a stalled wheel. Run `Tests/Journey.command clearance` on the editor server to check the route independently.

The local editor on the 24 GB M4 Pro passed all twelve views and 9,374 road probes. The last pair measured −68.62° and −52.87°. In the closer straight approach the beacon overlaps the door and the frame cuts off the high sails. The wider verge view separates the door from the beacon and includes the full wheel. The windmill remains a closed exterior. Foreground GPU cost and simultaneous remote client playback remain unverified.

The local standalone Balanced build also passed the twelve-stop route, including the paired wheel angles and the fifteen-light check.

### Undertow

Run `Tests/Journey.command undertow` with the editor built. The server starts the test pawn inland of the southern inlet. The client walks east at Y = −102.72 m until the first recovery. The test requires a wading observation, a server-selected bank, client notification, cancellation of auto-run and grounded movement with no world save. The M4 Pro run entered deep water at X = 59.69 m and landed at X = 54.25 m. Occupied return spots and a disappearing bridge still need a separate multiplayer review.

The standalone launcher requests fullscreen for solo, join and host. A stub executable verified flag selection and the windowed override. On this Mac the engine reported 1920 × 1080 during a fullscreen run but the window occupied 1920 × 1050 below the menu bar. Do not treat the engine setting as proof of exclusive display coverage.
