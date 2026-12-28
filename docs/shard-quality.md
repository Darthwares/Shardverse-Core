# Shardverse quality standard

Bellwater is the reference shard under development. A passing market capture cannot certify a region. Each shard supplies an arrival, a traversal route, its most expensive encounter and a quiet scene that explains the place. A reviewer follows the routes at player height, in ordinary play, with the camera facing both directions.

## Release review

Chibionos owns the final decision. The following are work assignments for reviewers. They confer no repository privileges. Record the build, reviewer, machine, settings, evidence and open issues. Keep the gate open if the scene, hardware or evidence is missing.

| Responsible reviewer | Evidence to collect | Hold the release when |
|---|---|---|
| Rendering and performance | UE CSV and Insights trace for the same camera, resolution, light, weather and route on each target | A supported configuration exceeds its budget, shader stutter persists, or effects obscure traversal |
| Environment and storytelling | Walk roads in both directions. Compare shoreline, village, canopy and high ground in fog and sun. Find a local story through one inhabitant and one physical change. | Floating props, repeated facades, unmarked dead ends, inaccessible exits, abrupt culling or empty destinations remain |
| Character and animation | Eight directions, backpedal seam, strafe while steering, turn in place, attacks interrupted by jumps, foot contact, clothing and close-up face | Foot sliding, broken hand contacts, clipping, root displacement, invalid rigs or placeholders remain in release art |
| Controls and interface | Keyboard and mouse tests at 1280×720, 1440×900, high DPI and ultrawide. Check every supported scale, four kits, death and party frames | Input reverses unexpectedly, settings cause motion, important information overlaps or cooldowns lose contrast |
| AI and combat | Two players cross at equal distance, hide behind walls, leave range, die, disconnect and return. Check damage, resources and hit timing against server logs | Hits pass through cover, target selection oscillates, stale targets persist or clients can alter damage |
| Multiplayer and persistence | Journey, a late join, a restart, both paths and a second physical machine. Interrupt a save in an isolated copy. | Lost history, unauthorized writes, server-only rendering cost or different collision between installations |
| Asset and build review | Verify license, origin, dependency tree, install path, clean checkout and cooked build | Missing required dependencies, executable downloads in shard cards, leaked source packs or an unlicensed font |

Assign a second reviewer to independently challenge the change before a release. Document the smallest repeatable failure. Fix it and rerun the original check before marking it resolved. Pull requests and direct founder pushes follow the same evidence requirements.

## Client budget

The first measured desktop target is the M4 Pro with 24 GB at 1440×900. Balanced aims for 45 frames per second. Both frame and GPU time must be at most 33.33 ms at the 95th percentile after warmup. Keep early shader hitches in a separate startup record. Record other work on the machine. An unfocused window is a separate test. A low GPU time cannot excuse delayed frames.

```sh
./Bellwater.command build
./Tests/FrameBudget.command market
./Tests/FrameBudget.command rain
./Tests/FrameBudget.command ridge
./Tests/Journey.command
```

Run each capture alone and let the test window stay in front. It exits after 2,350 frames. The reader skips the first 550, measures the next 1,700 and exits nonzero on missing data or a failed budget. It prints both CPU threads and GPU time. Stationary views establish a baseline. Also capture a moving player, moving shadows, worst-case spell overlap, an eight-player party, memory pressure, streaming and initial load before release. A timing failure needs a trace and a matching rerun.

## Reuse decisions

1. Inventory the engine, templates and licensed content before authoring a replacement. Prefer the smallest compatible part. A shrine mesh, animation sequence or Niagara system can be valuable without its original demonstration map.
2. In a separate Unreal review project inspect materials, LODs, collisions, root motion, rig, dependencies and license. Check count, actual draw cost, silhouette and interaction at gameplay distances. Migrate selected content and dependencies. Keep raw restricted assets private.
3. Choose Nanite and instancing based on the mesh. Do not pay for per-plant shadow maps or long-range wind that the player cannot resolve. Test hierarchy and fade behavior at each distance. Keep movement and collision independent of local art.
4. Select a renderer by measurements. The highest tier may use Lumen. On constrained machines use tested ambient lighting, occlusion and reflections. Retain the visual cues that communicate danger and time of day on every tier.
5. Keep a high-quality authored alternative if a package is missing. A fallback that preserves gameplay is useful for development and does not satisfy the release art gate by itself.

## Reviewed material

The team sampled playback frames and read transcript passages across 20 Unreal videos. The notes distinguish observed techniques from proposed tests.

- [Rendering, profiling and lighting](research/rendering.md) covers seven videos.
- [Controls, HUD and animation](research/movement.md) covers seven.
- [World building, AI and asset selection](research/world.md) covers six.

The [additional reference Short](https://www.youtube.com/shorts/Hp9fkcNomxw) was checked at 12 points with the transcript. Bellwater already uses roughness and normal textures. This pass adds softer sun settings, Fresnel control over the flood surface, warm emissive lantern glass and a fog budget. Two panning normals break up reflections. Planar captures, cloth transmission and projected caustics need their own comparisons. The Short supplies visual examples without Unreal timings.

The [Blizzard layout reference](https://worldofwarcraft.blizzard.com/en-us/news/23841481) shows unit frames near the lower centre and leaves the horizon clear. Bellwater puts health and the selected target to either side of four abilities. The top-right objective stays separate. The artwork and implementation are independent.

## A landmark players can read twice

For a place that changes with the story, record the same view before and after the party acts. Show the cause in the world, preserve a clear route through it and check the return approach. The change should be visible with the HUD hidden. The Ropewalk uses a missing fishing float that returns to its cord when the party recovers a name. Other shards can choose a different visual consequence.

* Environment review compares the two frames and a reverse view on a fresh checkout. Check plant bases at terrain joins and inspect silhouettes in fog.
* Multiplayer review checks the existing shared state on a newly joined client, then inspects the visible change. Confirm the same collision with and without optional art.
* Interface review checks whether the interaction hint, active objective and local clue can be read together. Clear a combat target and move in and out of conversation range.
* Performance review compares a pass through the landmark with the same approach before the change. Report missing measurements separately from visual results.
