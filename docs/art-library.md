# Bellwater art library

The public build uses the redistributable art below and Unreal template resources from the engine installation. The full local art pass uses seven environment listings and an eighth listing for combat animation. In the Editor, add the asset packs to a separate review project, inspect the assets and migrate the selected content with dependencies. Preserve the original mount paths. Skip maps, code and plugins. Review the applicable license when importing. Keep the raw marketplace assets out of public Git, release archives and community shard cards.

## Public components

* Quaternius [Stylized Nature MegaKit](https://quaternius.com/packs/stylizednaturemegakit.html), [Medieval Village](https://quaternius.com/packs/medievalvillage.html), [CC0](https://creativecommons.org/publicdomain/zero/1.0/). The source models came via [OpenRCsimulator vegetation](https://github.com/bultodepapas/OpenRCsimulator/tree/4ebca6cc91bf6780078362f4d40bd5981ef42b7a/app/assets/landscape/vegetation) and [village source mirror](https://github.com/Master-Coder-Sudo/Claude-gaming-world/tree/39fc13e39d1c7c80b600890769d1c9adb95be76e/public/models/props). Only meshes and textures were imported. Bellwater supplies its own layout, materials, scale and collision.
* [Lorc](https://lorcblog.blogspot.com/) via [Game-icons.net](https://game-icons.net/), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Original transparent glyphs converted to Unreal UI textures and tinted at runtime. Retain this credit in distributions.
* The [existing scan list](bellwater.md#art-sources) covers Poly Haven textures and models. The Reach and Headland surfaces use original geometry.

| Role | Lorc glyphs, in game order |
|---|---|
| WarriorMage | rune-sword, ice-spear, anvil-impact, double-shot |
| ElementalDruid | apple-seeds, lightning-branches, heavy-rain, vine-whip |
| Mistweaver | sewing-needle, magic-swirl, heart-bottle, hood |
| VoidSlinger | target-shot, implosion, marrow-drain, sunrise |
| Frames and objectives | crossed-swords, lightning-tree, lotus-flower, vortex, crystal-growth, compass |

## Local Fab layers

Unreal 5.9's FabToolset reported a free Personal and Professional tier for the seven environment listings at selection time. The [Fab Standard License](https://www.fab.com/eula) controls use. Check the actual listing again before installation. No paid tiers or external scripts are needed.

| Source | Use in Bellwater |
|---|---|
| [StyleHex forest](https://www.fab.com/listings/3c1a31b6-e523-4a0f-97d0-26b0db69b6bc) | Birch and broadleaf, two silhouettes each, along lowland paths |
| [StyleHex foliage](https://www.fab.com/listings/b494d1c5-8d02-48c4-9038-54bb8970a26f) | Plant clusters near the market |
| [Stylized Fantasy Provencal](https://www.fab.com/listings/ced19ea1-31ed-437f-ae64-2b6b1561fede) | Shrines, watchtowers, barns, cypress, market wares, four house placements from SM_House_01 and SM_House_02, and three crate variants |
| [Coastal Landscape](https://www.fab.com/listings/fe1373c0-969d-4ebf-a8f0-9468fd29d239) | Private reference only. Bellwater uses its own sea material on both public and private installs. |
| [Quixel Nordic cliff](https://www.fab.com/listings/b8f36286-30a9-4ed9-a770-bf27023505c1) | High tier cliff faces |
| [Quixel mossy rock](https://www.fab.com/listings/de298beb-865c-4417-8dc6-2cf6ea49cfb6) | High tier roadside banks |
| [Quixel exposed roots](https://www.fab.com/listings/52f62a34-7159-48b8-bb26-d96b6681d67b) | High tier root mats at the bases of trees |

Save imported assets in Unreal. With the project closed, run the following from the project root on macOS. The script updates material usage flags for the local imported meshes. Recheck for missing usage warnings after reimporting.

```sh
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
 "$PWD/Shardverse.uproject" -run=pythonscript -script="$PWD/Tools/PrepareFab.py" \
 -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -nullrhi -unattended
```

## Art review and performance

Unreal's [Mac feature matrix](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine) lists Nanite and virtual shadows as beta on M2 and newer. The project supports software Lumen, mesh distance fields, virtual shadow maps and TSR. The balanced client disables Lumen for frame pacing on the test Mac. Check visualizers and GPU timings on the target device. The landscape mesh, coastline, rock and grove have Nanite enabled. The server loads collision meshes and skips ornamental placement.

The current road test caught an abrupt drop before the causeway. The dry landing now reaches the first retractable stone. Material checks also caught missing instancing flags on the scan pack. Frame time after shader warmup, memory on a small home server, offline packaging and comparable shadows across hardware remain open.

Research leads for future art reviews include [The Psychology of Environment Art](https://www.youtube.com/watch?v=JLhBMNWtpa8) for guiding the eye from the road to the bell and [Creating Stylized VFX](https://www.youtube.com/watch?v=VdhOAlWyZ5M) for readable cast silhouettes. These are references to review, not evidence of a completed video study.

## Regenerating the terrain

From the repository root, generate the interchange files in a fresh directory. The game reads the committed Unreal meshes. These steps are only needed to edit the surfaces.

```sh
set -e
work=$(mktemp -d)
clang++ -std=c++20 -O2 Tools/Landscape.cpp -o "$work/bake"
cp Tools/region.mjs Tools/headland.mjs "$work/"
cd "$work"
npm install --ignore-scripts --no-audit --no-fund @gltf-transform/core@4.5.1
./bake > Region.bin
node region.mjs
node headland.mjs
pwd
```

Keep each glTF beside its matching binary. Reimport Reach and Headland into their existing Unreal assets. Preserve metre conversion, material overrides, complex collision as simple and Nanite. Check the market seam and the landing on both sides of the first crossing before committing. The high road and its foliage share the elevation function in Source/Shardverse/Region.h. Rebuild both the mesh and the executable after changing it.

The flood surface is a project material with two moving samples of the engine water normal and a depth fade over submerged paving. The normal is referenced from the engine installation. The coastal Fab material is used for the open sea.

## Movement and sword attacks

The player uses the UE High Characters template, its directional blend space, foot placement, jumping and landing. The template's two unarmed attacks are a fallback. The local build uses DOGUN's [Free Sword and Shield Animation Pack](https://www.fab.com/listings/6e1bc550-9e9d-45e7-a36a-a3bfd50dac85), listed under CC BY. The two in-place combo sequences were copied, stripped of sample notification tracks, made compatible with the installed template skeleton and timed for Bellwater. The server owns all damage. Keep credit in distributions that use these animations. The pack is a reference for weapon motion. A dedicated dual-wield animation set and layered moving attacks are still needed.

To reproduce this optional layer in a private checkout, install templates with the launcher, add the reviewed asset pack to a scratch project and migrate its in-place combo animations and skeleton with dependencies. Run the PrepareFab command above with Tools/PrepareSwords.py as the script. That script updates the imported sample skeleton's compatibility list and writes local clips. Verify both "Bellwater melee ready" lines and montage playback. No sample map, game mode or gameplay Blueprint is required by Bellwater.

## MetaHuman appearance

Install [MetaHuman Creator Core Data](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine) and enable Creator in a private authoring project. Choose [UE Optimized](https://dev.epicgames.com/documentation/metahuman/metahumans-in-unreal-engine), review card hair and LODs, and use a clothed character with a body compatible with the project animation graph. Verify actual retargeting and the hand and foot poses before adoption. A creator source package alone cannot be used as an in-game actor.

The optional player adapter accepts one reviewed nonreplicated character at /Game/MetaHumans/Nera/BP_Nera. Keep assembly assets and dependencies private. See Source/Shardverse/PlayerAppearance.inl for the configuration entry and validation. The local hero drives body pose and the assembly keeps its face and outfit components. Other players retain template visuals. This path is unverified until an assembled asset passes locomotion, face, clothing, multiplayer and performance checks. The private scratch take tests dialogue timing only.

[Start Character Studio](../Tools/CharacterStudio/Start.command) checks for Core Data before opening an isolated authoring project. The starter script preserves any existing Nera source. It creates an editable source only when the engine confirms the data is installed. The first run was blocked by the missing optional content, so source creation, assembly and facial animation still require validation. Keep authored content outside the shared repository.

### Nera • first fitting

Open [Start.command](../Tools/CharacterStudio/Start.command) with Creator Core Data installed. The private project keeps the editable source under /Game/CharacterSources. [BeginNera.py](../Tools/CharacterStudio/BeginNera.py) only applies a design to a newly created character. The starting silhouette is 172 cm with dark straight hair, a deep teal shirt, light freckles and a two-tone radial iris. These are authoring choices pending visual review. The wardrobe garment is a fitting aid. Replace it with properly licensed clothing suited to the coast.

Review the face in diffuse daylight and side light. Keep signs of weathering visible at conversation distance. Check blink closure, jaw shape and eye direction while listening, speaking and turning. Preview hair cards from behind at the actual gameplay camera. Check both sword grips, arm crossings, diagonal strafing, ground contact on the hill, the jump landing and the transition back to idle. Compare against the mannequin with the same lighting and camera.

After reviewing the design, complete the rig and texture prerequisites in Creator. Save and close the asset. Run [AssembleNera.py](../Tools/CharacterStudio/AssembleNera.py) from the private editor's Python console. It requests UE Optimized at Medium with wardrobe validation. It stops if a previous assembly or shared Common folder exists. Keep local editions backed up. The script does not request a cloud rig, publish content or enable the assembled Blueprint in Bellwater.

The local Unreal 5.9 Python commandlet accepted the skin, iris and assembly settings. Its optional-content check returned false. The character source, final clothing, generated rig and assembled Blueprint remain unverified. The player still uses the template until an approved assembly passes the checks above.

### Roads and western landmarks

The ground material uses the shared leafy grass and mossy cobblestone textures. Both terrain meshes sample the same mask in world space. The path follows the actual terrain, including across triangle boundaries. This replaces the separate courses of stone that previously dipped under the western surface. The public cart, stall and well remain available when the local Provençal cart, barn and shrine are absent.

To rebuild the mask after changing the road curves, compile [RoadMask.cpp](../Tools/RoadMask.cpp) as C++20. Its header gives the bake command. Execute [RoadSurface.py](../Tools/RoadSurface.py) in the Unreal editor to regenerate T_LanternRoad and M_Reach. The 4,096-square linear mask has one sample per half metre. Its origin is (−1,664, −448) metres. Verify the Linear Grayscale sampler with a rendered Metal launch. A headless import alone cannot catch shader failures.

### Nera’s movement and combat

After migrating the reviewed assembly to the private Bellwater workspace, select the **body Skeletal Mesh** inside `/Game/MetaHumans/Nera/`. Run [NeraMotion.py](../Tools/NeraMotion.py) from Unreal's Python console with IK Rig, Skeletal Mesh Modifiers and editor scripting available. Use the body mesh only. The tool compares the parent bones used for foot placement, arms and grips with the template. If they differ, stop and adapt the Control Rig to the actual character. Never change the engine skeleton's compatibility list to suppress a warning.

The UE 5.9 batch IK tool generates two rigs, a retargeter, a movement Blueprint, its blend space, directional clips, jump, landing and two attacks under `/Game/BellwaterLocal/NeraMotion`. It prefers locally prepared sword strikes and uses the template attacks when absent. Existing output prevents another bake. Inspect partial output after errors. Keep generated packages and assembled characters out of the public source archive.

Before activating the local appearance, review the graph compile messages, all eight walk and jog directions and the two sword poses. Compare foot planting on the ridge and grip contact throughout both strikes. Confirm that clothing follows the torso, face pose follows the head and the hands stay on the hilts. Test the local and remote views, then repeat the market profile. The adapter requires the new Blueprint and both strikes on the assembled body skeleton. This pipeline handles body movement. Facial performance and lip sync need separate takes.

### Market and watch

The west apron shares the world-space terrain material. The road mask covers both segments to avoid stretching a single stone across the entire crossing. Five cosmetic residents share the template walk and idle clips. The path rate derives from extracted stride length. Their position follows shared time and beacon state, without a replicated actor or collision per resident. They are visible within 110 metres of their route centre.

Two original generated sound effects are embedded as Sound Waves. The shingle loop uses a crossfaded seam and a separate mono bronze strike changes pitch by site. [ShoreSounds.py](../Tools/ShoreSounds.py) reimports the prepared WAVs from a local staging directory. Neither source recordings nor the authoring tools are required to play.

### Watershed surfaces and outcrops

[Rock Face 03](https://polyhaven.com/a/rock_face_03) and [Forest Ground 04](https://polyhaven.com/a/forest_ground_04) supply albedo and DirectX normals. Both come from [Poly Haven's CC0 collection](https://polyhaven.com/license). The repository contains the imported packages. The source JPEGs are only needed to reimport them. Obtain the 1K JPG files for Diffuse and nor_dx from the respective Poly Haven file manifests. Verify the file checksums from those manifests. Stage them under `/tmp/BellwaterGround/` as `rock_face_03_Diffuse.jpg`, `rock_face_03_nor_dx.jpg`, `forest_ground_04_Diffuse.jpg` and `forest_ground_04_nor_dx.jpg`.

Run the header commands in [GroundCover.cpp](../Tools/GroundCover.cpp) and [RoadMask.cpp](../Tools/RoadMask.cpp) before [RoadSurface.py](../Tools/RoadSurface.py). The packed linear mask spans 4,096 metres at two metres per sample. Red carries exposure of the rock face. Green carries the fraction of remaining ground covered by forest litter. Blue breaks up repeated rock tiles and controls the broad tint. The road takes precedence over all three layers. Regenerate the mask whenever the terrain elevation or [shared cover field](../Source/Shardverse/Habitat.h) changes.

Balanced uses the four blended normal maps. Economy leaves the normal branch disconnected, keeps the same color layers and omits the extra meadow tint sample. The graph is shared by the Headland, Reach and west apron. Compare the two materials on Metal after reimport. A successful editor save alone cannot validate the selected sampler types.

[OutcropCollision.py](../Tools/OutcropCollision.py) prepares a convex hull on the existing public rock scan. The server and player build the same solid rock formations from the scan. Small decorative stones stay nonblocking. The ridge uses a distinct batch so its large rocks remain visible beyond the little verge stones. Optional trees can change the silhouette of the forest. They cannot change the ridge layout.

### Squalls on the western road

[Squall.py](../Tools/Squall.py) builds a translucent rain material and adds RainWetness to the two terrain graphs and the lane. RoadSurface runs it after a bake. Run it separately if replacing the lane. A dry surface needs both base colour and roughness inputs. Test all three materials on Metal after saving.

The rain uses one batch of engine planes. A 24 × 24 × 14.4 metre cell moves in 1.5 metre steps. The shader subtracts the cell movement before wrapping trajectories, fades the edges and softens intersections using scene depth. Check parallax by strafing across the lamp posts. The rain has no roof mask yet. Depth fading alone cannot exclude covered spaces.

### Nera’s dialogue

Use `./Tools/CharacterStudio/Start.command voice` to open the private editor with MetaHuman Animator while Creator Core Data is unavailable. Use only authorized dialogue. Import a short clean voice recording under /Game, select its SoundWave and run [NeraVoice.py](../Tools/CharacterStudio/NeraVoice.py) from Unreal’s Python menu. The solve runs synchronously. Give each take a distinct name.

Review the saved MetaHuman Performance in /Game/Performances/Nera. Select that take and the assembled character’s Face_Archetype_Skeleton together and run the same script to export an animation to the Clips subfolder. Head movement stays with the body. The tool rejects empty or interrupted solves, static speech controls and duplicate destinations. Keep all takes and generated clips private. For dialogue timing, check jaw closure on consonants against the actual audio and repeat at gameplay LOD before enabling the clip.

The local UE 5.9 implementation uses Epic’s installed MetaHumanAnimator/Content/Python/process_audio_performance.py for setup. The engine implementation of GetNumberOfProcessedFrames counts only nonempty frames. A scratch take returned 116 populated frames in 117 slots. Checking continuity inside the solved range allows an empty endpoint.

### Windward grass and fern beds

The player carries a window of 25 sixteen-metre tiles across the baked terrain. The client fills up to two tiles every 55 ms, starting under the pawn after a teleport. Per-cell seeds keep the beds in place on return. Each sample follows the actual triangle under its roots. Dense grass gives way to shorter growth above 145 m, bare rock on steep faces and clear ground around the plots. RoadMask and the scatter pass share RoadCoverage in Region.h.

The optional StyleHex forest grass uses 65 triangles per clump. Its sample material expects a terrain virtual texture that the Reach does not write. [PrepareFab.py](../Tools/PrepareFab.py) creates a private MI_SaltGrass with the pack’s gradient and disables the sample terrain lookup. The runtime uses this only when both it and the mesh are present. Public installs use Marram, a 120-triangle tuft of 40 curved blades. Both builds use Marram on road shoulders and between the flowering strips at the hives. The Poly Haven clump remains in authored gardens. Economy thins the moving tile pool in both versions. Ferns use the same mesh in both.

Run [Marram.mjs](../Tools/Marram.mjs) from an empty working directory at `/tmp/BellwaterMarram` with @gltf-transform/core beside the script or on its module path. Run [MarramImport.py](../Tools/MarramImport.py) from a disposable UE 5.9 editor checkout with Python and Editor Scripting Utilities enabled. It replaces the mesh and material under `/Game/Bellwater/Bank`. The GLB deliberately has no material assigned. The script builds and binds M_Marram and logs “Marram ready”. The UV channels encode blade tint and height. Roots stay fixed in wind while the tips move. Preserve world-space up on both sides. In UE 5.9 MaterialTemplate.ush the automatic back-face flip only applies to tangent-space normals and a special water path. Applying TwoSidedSign here darkened half the blades.

The moving pool fades Marram from 15 to 22 m on Economy and 21 to 29 m on Balanced. Shrink the wind response with PerInstanceFadeAmount and lower the tuft into the ground during the fade. Keep world position offset active until culling. The static roadside batch fades from 30 to 43 m. Both use opaque, two-sided geometry without individual shadows. Check fast turns for abrupt changes. The private grass retains its own wind material and distance limit.

[VergeFade.py](../Tools/VergeFade.py) derives the masked Frond and legacy Rush materials from the leaf and grass graphs. Preserve the original alpha channel when rebuilding. The derived materials fade with instance distance without changing the market garden materials. The tool stops at an existing destination. Check the two generated materials in a clean editor build before committing.

### Kin Orchard and hillside shelter

The orchard uses the existing public CommonTree meshes, a shared soil height calculation and the same lamp finish as the Ropewalk. The final glass is a cold insert with a second, emissive surface in the memorial group. Rebuild T_LanternRoad with RoadMask.cpp after changing the aisle or its junction. The culling and placement rules live in OrchardBeds.inl and Windbreaks.inl. The optional StyleHex bush has a public flowering shrub fallback. The road planting uses a shared elm in place of a missing birch and always consumes the same rotation draw even if a moss mesh is absent. Keep the route seed and the orchard flower seed independent. The path to the hives and the landing boards must remain clear. Both use the same layout seed. The windbreaks use independent draws so the change leaves the older woodland stream intact.

### Rehearsing dialogue in Sequencer

Open CharacterStudio in voice mode. Select the saved performance and its matching exported archetype clip together, then run NeraVoice.py. Open the resulting RigReview sequence in Performances/Nera/Rehearsals. The two tracks share frame zero. Earlier Review sequences could load without an actor. Generate RigReview from the same take and clip, preserving those earlier sequences.

The studio keeps a private SK_ReferenceFace copy with Creator’s ABP_Face_PostProcess assigned on the mesh. Unreal discards the component override when saving. The script creates a temporary skeletal mesh actor for Sequencer to copy, then removes it. Inspect the actual binding after reopening the sequence. The archetype can test facial movement before Creator Core Data is installed. Nera’s final proportions, materials and wardrobe require a second review. Keep all recordings, performance assets and scenes private.

For a full fitting, select the performance and the reviewed BP_Nera together instead. This invokes the engine’s MetaHuman Performance exporter with the original audio and an editable Control Rig. The scene goes under Performances/Nera/Scenes. The script leaves head movement to the body. Frame the actor in the actual scene, check lip seals at normal speed and then advance one frame at a time. Inspect eyelids, teeth, cheeks and the neck seam from both the conversation camera and the gameplay camera. Record the result before enabling the actor. An existing destination stops the export.

The settings follow the installed MetaHuman Animator plugin’s Content/Python/export_performance.py. The separate [Creator Core Data installation](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine) is still required for authoring Nera.

### Brinefold wedding cloths

The blue and madder cloths use an original pleated mesh and two stitched ring patterns. Both distributions use the same assets. A fold runs down each panel with a separate phase per instance. The top seam stays fixed to the brass rail. The displacement is bounded to 30 cm and stops at 67 metres. The four lamps use the first signal fire's visibility, with no new replicated field, shadow light or ticking actor.

To change the design, run [VowCloth.mjs](../Tools/VowCloth.mjs) in a private scratch directory with @gltf-transform/core 4.5.1. Stage the resulting GLB and both TGAs in a fresh /tmp/BellwaterVows directory. In the Unreal editor run [VowImport.py](../Tools/VowImport.py) followed by [VowMaterial.py](../Tools/VowMaterial.py). These are rebuild operations and replace the corresponding generated artwork. The mesh must hang from its top edge at local Z zero. The material uses the vertical UV as distance from the seam.

Test with Tests/SlopeSurvey.command yard. Inspect both sides of the cloths and the shadows on the road. Check the morning approach, the net yard in rain and the view back from Vey at dusk. The material must support both instanced meshes and Nanite. A missing Nanite usage flag on the first render showed why the colour of the cloth alone cannot confirm a successful import.

### Dyers’ Court and the workshop steps

The public houses flank the passage in both asset sets. The other buildings keep their optional façades. Both sides of the network construct the same stone treads, landings and timber rails from [Thresholds.inl](../Source/Shardverse/Thresholds.inl). An entry's local X axis points down its staircase, with a quarter turn for the mill. The step spacing is 30 cm and the rise is 20 cm. Each flight stops once both lips and the centre samples are below the terrain. The workshops share a floor surveyed across both wings and the open passage. Decorative tread edges and lanterns live only on the client.

The linen is original work. Run [DyeLinen.mjs](../Tools/DyeLinen.mjs) with @gltf-transform/core 4.5.1 installed beside the generator. Stage DyeLinen.glb, T_LinenBlue.tga and T_LinenRed.tga under /tmp/BellwaterLinen. Run [DyeImport.py](../Tools/DyeImport.py) from the project in Unreal with Python and Editor Scripting Utilities enabled. This replaces the generated linen and builds the two linen materials through the same graph builder as the wedding cloths. Both sides of the folded mesh have a zero vertical UV at the pole so the fold stays fixed. The two hanging hems have different lengths. The racks follow the hillside contour and the two posts of each rack share a rail height.

When replacing a building, check its doorway at player scale and update the landing offsets if needed. Keep the same movement bases on client and host. Run the doors survey in both asset sets and walk from each street to its landing. Keep the route between the vats open.

### Last Ferry

The overturned hull, its two eyes and the embroidered wave pattern are original work. The inside uses the existing wood_table_001 diffuse map. The twelve trees and undergrowth use the same public Market and Bank assets as the rest of the road.

Run [Ferry.mjs](../Tools/Ferry.mjs) from an empty /tmp/BellwaterFerry directory using the same @gltf-transform/core installation as the folded linen. [FerryImport.py](../Tools/FerryImport.py) imports both outputs in Unreal with Python and Editor Scripting Utilities enabled. It rebuilds the material, binds it to the mesh and enables two-sided triangle collision. Keep the two-sided setting on the body as well as on the material. The camera and visibility tests look through opposite sides of the hull. Reimporting the bare GLB loses those settings.

The gunwale spans 11 m. Across each half of the boat its width falls with the 2.4 power of distance from the centre. Changing this profile means revisiting [Ferry.inl](../Source/Shardverse/Ferry.inl), the shelter beams in [FerryBank.inl](../Source/Shardverse/FerryBank.inl) and the rain mask in [Squall.py](../Tools/Squall.py). Rebuild M_Squall in the editor after editing that graph. Its rain shadow follows the wind back to the gunwale. This is an approximation of the boat outline, specific to this one roof.

### The seven cloth fish

The coral and lagoon fish are original work. Run [ShoreFish.mjs](../Tools/ShoreFish.mjs) from an empty /tmp/BellwaterFish directory using the same glTF tools as the wedding cloths. Run [FishImport.py](../Tools/FishImport.py) in the Unreal editor with Python and Editor Scripting Utilities enabled. The script imports a 2,008-triangle mesh with its origin at the mouth, two woven textures and the cloth graphs from VowMaterial.py. Leave the mouth at V zero so the hoop stays pinned while the tail moves.

The net uses two instanced mesh components for seven fish. [NetMending.inl](../Source/Shardverse/NetMending.inl) places the hoops from the same terrain heights and sag as the wedding net. Inspect the tips in motion and check the edge-on view if the fabric displacement changes. Only the winding post needs new collision on the server.

### BellWatch facial direction

After generating RigReview_MH_BellWatch, run [BellWatch.py](../Tools/CharacterStudio/BellWatch.py) in CharacterStudio. This is an authored beat for the private 118-frame take. It duplicates the clip and sequence before shaping both eye blinks at frames 82–91. It refuses existing destinations. Open BellWatch_Directed in Performances/Nera/Rehearsals and compare against RigReview at normal speed. Look for lid contact, eye penetration, distracting symmetry and timing against the spoken line. The directed animation lives in the duplicate clip. Re-exporting the raw performance to a Control Rig will omit this edit.

### Widow’s Fold • the register

[Register.mjs](../Tools/Register.mjs) builds the curved leaves and two versions of the same illuminated spread. T_Ink carries hand-drawn signatures, pen strokes and the wax seal on the desk. T_Register leaves room for live typesetting. The two groups of seven arches repeat the two rows of graves. The red bookmark divides a sun from the paired rings. Type stays live in the HUD so it can use the same font as the rest of the game. When rebuilding, use a scratch Node workspace with sharp and @gltf-transform/core. Copy the generator into that workspace and run it with /tmp/BellwaterRegister as the working directory. Run [RegisterImport.py](../Tools/RegisterImport.py) through Unreal’s Python editor plugin. The import replaces the generated Folio mesh, T_Register and T_Ink textures and M_Folio graph. Keep edits in the source generator.

The reader initially used the same texture as the distant desk. During the first Balanced test the tiny projected area of the physical book kept only blurry mips resident. Request the full resolution within 15 metres and let it expire three seconds after leaving. Compare the row of roofs and the ring ornament on opening. The desk uses the existing timber, slate, brass and lamp finishes. The public grove uses common market trees with matching dedicated server trunk locations.

## The outer sound

The coastline uses a 48 km opaque water plane with two moving layers of engine water normals and a separate swell texture. The distant relief, sea stacks and arch share a Nanite mesh. Neither the water surface nor the islands drive collision, navigation, tides or inventory. The dedicated server keeps the two solid posts on the mainland. Clients add cloth, lamps and the distant view. The outcrops cast no dynamic shadows and the mesh build skips distance fields.

The five assets under `Content/Bellwater/Sound` are checked in. To regenerate them, run [Soundings.mjs](../Tools/Soundings.mjs) with Node, sharp and @gltf-transform/core from an empty working directory at `/tmp/BellwaterSound`. Keep the dependencies beside the script or in its parent search path. The generator rejects exposed vertices inside a 2,160 m radius. Run [SoundingsImport.py](../Tools/SoundingsImport.py) in a disposable UE 5.9 editor checkout with Python and Editor Scripting Utilities enabled. It replaces the mesh, textures and material graphs. Review the diff and run the coast survey before adopting it.

## The Hush and the hillside

[Heather.inl](../Source/Shardverse/Heather.inl) scatters groups of shrubs across sloping ground. It uses the second bush in the private StyleHex forest sample where available. The public version uses the existing Common Flowers bush with its leaf material on both slots. A separate stream places the groups so installing an optional pack leaves the other beds and trees in place. Keep the clearings around paths, outposts, the two Needle posts and the memorial climb. The low courses beside the hives reuse rock_07 as ground dressing.

The three hives use one original mesh and a shared 1K atlas. The woven coils, stool, landing board, roof and hanging loop are part of the mesh. The server builds one box per hive and skips the art. Goldwings are stylized points of light. The memorial controls their visibility. One instanced batch uses per-instance phase and speed to move them in the material. No insect AI, replication or player inventory changes are involved.

To rebuild, run [Skep.mjs](../Tools/Skep.mjs) from an empty directory at `/tmp/BellwaterSkep` with sharp and @gltf-transform/core resolvable beside the script. In a disposable Unreal editor checkout run [SkepImport.py](../Tools/SkepImport.py), then [Bees.py](../Tools/Bees.py) with Python and Editor Scripting Utilities enabled. Keep VowMaterial.py beside Bees.py. The scripts replace existing imports and graphs. Check for “Skep ready” and “Goldwing ready” in the editor logs, then run the clearance and slope checks.

## High Watch and the wagon road

Use the exposed channel behind Sen as the sightline from the north. Four broken ledges follow the slope on either side. These reuse rock_07 with the regional collision component. Each new pine trunk clears the transformed bounds of the ledges by 45 cm. Low scree and heath share the regional batches and run only on clients. Preserve the road and tower clearance if the hull changes.

The high pass and the road from Widow’s Fold carry wagon tracks about 1.72 m apart. Moss grows back between the wheels and washes interrupt the paving. The yard at each end keeps its full surface. RoadMask.cpp bakes this into the existing grayscale sample, so both profiles pay the same texture lookup cost as before. Keep RoadCoverage intact for plant exclusion. The worn patches still belong to the road.

## The fifteen panes at High Watch

[WatchLights.mjs](../Tools/WatchLights.mjs) makes one bay of five lanterns, with cedar brackets, a pitched cap, enamel panels, brass hoods and dark glass. Run it in `/tmp/BellwaterLights` with `@gltf-transform/core` available to Node. [WatchLights.py](../Tools/WatchLights.py) imports the GLB after SkepImport.py. The 2,540-triangle Nanite mesh uses the existing woven skep atlas. Keep the front facing +X, with centres 68 cm apart and the outer surface of the cold lens 49.5 cm from the origin. The case and the hot glass use the same three anchors in Coast.inl.

The static wall carries three cases. The local presentation of the last signal carries all fifteen emissive inserts in one instanced mesh with no shadow, collision or new point lights. Both batches cull at 160 metres. The dedicated server owns the existing signal state and skips both batches. Preserve the centred sightline between the rails and keep each roof clear of the parapet.

### The keeper’s walk

The path under the fifteen lamps follows Ansel’s shift. The approach bends west of the keeper, meets the fifteen-metre patrol and ends in a narrow spur between flower beds. WatchCourt in Region.h supplies the centre lines to the terrain mask, patrol and clearance probes. Rebuild T_LanternRoad after moving them. Keep the west planting low and dark behind Ansel’s gold coat. The centre bed carries pink flowers and the eastern bed keeps its yellow irises.

Ansel takes the spur during his existing pause. He goes even when the panes are dark. Lighting the signal changes his reply and hand light without changing his position. The route runs from shared world time and adds no replicated actor or server-side movement tick.

### Private Mac fitting build

The default package uses the template body. After the assembled actor, outfit, dependencies and motion pass editor review, migrate only the runtime assets into a fresh, ignored `Saved/ReviewedNera/Content` directory. Keep their original relative paths. The private cook includes **every Unreal package** in the three directories below. Inspect them for unrelated assets, recording data and Creator sources first.

* MetaHumans/Nera contains BP_Nera and its character dependencies.
* MetaHumans/Common contains only the shared assets this assembly uses.
* BellwaterLocal/NeraMotion contains Nera_ABP_Unarmed, Strike1, Strike2 and the generated animation dependencies.

Run `python3 Tests/StageNera.py` and `./Tools/PackageMac.command nera`. Staging rejects links and incomplete root sets. The script enables the exact actor in its isolated config, then runs the cooked High Watch survey with `BELLWATER_REQUIRE_NERA=1`. A fallback fails that check. Inspect all ten views, especially the hands on both blades, hair at distance and feet on stairs. Repeat as listen host and joining guest, including death and revival. A successful activation log proves neither facial acting nor performance. Keep this build private.

### High Watch signal mill

The eastern landmark is a six-metre stone mill with an inspection gallery, a glazed lantern room and four sails. The village uses the same structure with and without optional packs. Each panel bows out from its battens. Its red outer seam helps the eye follow the sail through a turn. The small pennant marks the roof peak against the ridge.

Generate both original meshes with [SignalMill.mjs](../Tools/SignalMill.mjs) and @gltf-transform/core 4.5.1. Run Node with working directory /tmp/BellwaterMill. Import using [SignalMill.py](../Tools/SignalMill.py) in the Unreal Editor after the skep material exists. The source has no embedded material. The importer assigns the shared cedar, brass and woven cloth atlas to both meshes. The static house uses Nanite. The rotating wheel uses 2,303 conventional triangles and has its pivot on the axle.

The gallery and wheel sit above the six-metre server footprint. The nearest standard was moved east to clear the sweep. The world clock sets the wheel angle, including a gust cycle aligned with the primary storm fronts. Clients evaluate it while near High Watch. The dedicated server has no sail component, animation tick or moving collision. Keep the shaft position, pitch of the eaves and swept clearance together when changing the mill.
