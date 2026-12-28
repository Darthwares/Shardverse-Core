# Bellwater • The Borrowed Bell

This Unreal 5.9 development build has no public matchmaking, account layer or network authentication. Only host for friends on a trusted LAN.

## Standalone Mac game

Run `./Tools/PackageMac.command` with Xcode, Metal, Unreal 5.9 and its templates installed. The tool builds the Git index, including staged edits. It creates a separate project below Saved/Packages, provisions local engine templates and prints the path to **Play Bellwater**. Unstaged edits and private art stay out of the default cook. Keep the complete folder together. This is a local Development build, without distribution signing or notarization.

* Open **Bellwater.command** in that folder for single player. The launcher requests desktop fullscreen. macOS may reserve the menu bar. Use `SHARD_DISPLAY=windowed ./Bellwater.command` for a 1440 × 900 window. Use `SHARD_QUALITY=economy ./Bellwater.command` from the folder for lower rendering cost. Opening the app directly skips the wrapper's resolution, quality and frame limits.
* Open **Host Bellwater LAN.command** to play and host in the same process. The guest opens **Join Bellwater.command** from the same build and enters the host's private IPv4 address. The session ends when the host quits. Anyone who can reach the host may join. Keep UDP 7777 private.
* To test on one Mac, use `./Bellwater.command local` and join 127.0.0.1. The packaged app uses its own sandbox and save. Editor saves are separate. No save migration is performed.

## Editor play

On macOS open **Bellwater.command** in the repository root. It starts a local server and opens the game once the server listens. The first build can take a few minutes. Click inside the game to capture input. Close the game with Command-Q to stop the paired server. If port 7777 is already in use by your server, open **Join Bellwater.command** and press Return.

For a friend on a trusted private network, close your local session and open **Host Bellwater LAN.command**. Share the private IP printed in Terminal. Your friend needs the same revision and Unreal setup. They open **Join Bellwater.command** and enter that address. Anyone with network reachability to this address can join. Keep it off public networks. Do not forward ports. The host must stay online.

From Terminal use `./Bellwater.command build` after updates, `./Bellwater.command server` for a standalone localhost server and `./Bellwater.command join` in another terminal for a local client. Stop a standalone server with Control-C. Logs are in Saved/Logs. The map uses an explicit BellMode override. Opening the project directly retains the separate home profile screen.

## Client settings

The Mac launcher reads [the shared graphics profiles](../Config/ShardGraphics.zsh). Balanced uses 80% internal resolution, TSR, virtual shadows, screen-space reflections and a 45 FPS cap. Economy targets 30 FPS at 66% with cheaper fog and reflections. Cinematic enables Lumen at native resolution and caps at 30. The latter is for comparisons on hardware with headroom. Use `SHARD_QUALITY=economy ./Bellwater.command` or `SHARD_QUALITY=cinematic ./Bellwater.command` to change the launch profile. The server needs no graphics configuration. Network clients started by the launcher limit background rendering to 12 FPS.

Press F10 or Escape for settings. Escape first clears your selected target. Use up and down to choose a row and left and right to adjust interface scale, sensitivity, turning or the frame counter. The world keeps moving. The first three controls and the counter are stored locally for the normal launcher. Left drag looks around independently, right drag steers and both buttons together run forward. Click the middle button for auto-run and press W or S to cancel. A and D strafe by default. In classic mode they turn until you hold the right button.

## On the coast

Walk with WASD, hold the right mouse button and drag to steer, jump with Space and adjust distance with the wheel. Near the first houses, use 5–8 to change class. Tab cycles nearby enemies. F selects an ally. Abilities use 1–4. Reach matters. Move close before using melee attacks.

| Key | Calling | Opening moves |
|---|---|---|
| 5 | WarriorMage | Alternate 1 and 2. Spend Edge with 3 to heal or 4 for a ranged strike. |
| 6 | ElementalDruid | Use 1 to cycle Stone, Rain and Storm. Root with 4 and heal with 3. |
| 7 | Mistweaver | Link an injured ally with 4. Build Thread with 1 and 2. Heal with 3. |
| 8 | VoidSlinger | Hit one target three times with 1 and use 2 to collapse the marks. |

Quiet three salt echoes as a group. Beneath the bell, R rings it and removes the crossing. T silences it, floods the village and keeps the route to the First Quay open. Agree with friends first. The server accepts the first valid decision. Defeated players return after five seconds.

## The Fifteenth Name

After the choice, find Ista by the well if the market stayed dry. If you flooded Bellwater, cross the stones to Oran on the First Quay. Press E beside your witness. Bring the name back to the bell and press E beneath it. The whole party shares this history, including friends who arrive later.

## The Lantern Road

Walk west under the three lines of fishing floats at the Ropewalk. Count them before speaking the fifteenth name. On your return, look up at the centre of the last rope. Turn north beyond the posts and follow the blue and brass markers around the bend toward Brinefold. Look for fourteen wedding rings sewn into Vey’s net. Stand within 3.2 metres of Vey with a clear line of sight and press E. A light appears in the gauge and on the market bell tower.

Double back to the west fork. Follow the register road to Tomas at Widow’s Fold and light the second beacon. Take the high road south to Sen at High Watch. Look for the salt line above the valley. Press E beside Sen to hear what the village traded. The same three beacons answer either verdict, with a different closing line for each shore. The top-centre guide points along the road and shows the distance to its next marker. The objective beside the clock shows the straight-line distance to the keeper. A returning player can pick up the party’s current objective from the west gate. Selecting a companion keeps the interaction prompt visible.

There are twelve places to read along these roads. At the toll shelter, look for the cost of bringing a name inland. At the paired cups, look for the one that went dark. Follow the white salt bands up the three gauges. Compare the height of the last one with the valley below.

### Kin Orchard

Near the fork south of Brinefold, look uphill for the narrow stone path between two rows of lanterns. The register road bends away from it. Walk between the seven pairs of trees until you reach a smaller one with an unpaired lamp. Visit before and after speaking the fifteenth name at the market bell. The orchard remembers the same choice as the Ropewalk. This detour adds no quest requirement.

## Beyond the market

Turn away from the bell to take the western ascent to High Watch. The northern road leads to Brinefold. Two connecting roads meet at Widow's Fold. Away from the market the guide points to the nearest landmark when you have no target. Get close to read the local story. A full day takes 48 real minutes. The host sets a shared clock for sunlight, lamps, mist and squalls.

The terrain spans 4,032 metres per side including the sea. The Reach and Headland are custom static meshes with collision. The market and causeway have the most detail. The uplands still have stretches of open terrain and each outlying site has a keeper. Additional encounters and civilian routines are unfinished. The terrain gradient tests sample the routes numerically. Walking the entire circuit, checking decorative prop collision and testing a second physical Mac remain open.

## Saves and limits

The host saves the shared objective count, verdict, memorial progress, lantern count and net repair in `Saved/SaveGames/Bellwater.sav`. Bellwater1 histories load with the memorial unfinished. Bellwater1 and Bellwater2 start with no beacons lit. The host writes Bellwater3 until the line is released, then Bellwater4. Characters, health, class choices, enemies and crate positions reset on restart. Back up the file with the server stopped. To start a different history, move the save outside that folder before restarting. Running a second server against the same save is unsupported.

The launcher copies the mannequin and animation assets from the local Unreal 5.9 Templates and Feature Packs installation to the ignored Content/Characters directory. Players and witnesses use temporary mannequin rigs. The spell effects still need distinct animations for each class. Expressway needs a separately licensed file. The game uses a fallback otherwise.

## Art sources

The project includes Unreal assets under Content/Bellwater. The original Toll bell, Wake sword and Echo crystal meshes use metallic enamel, bronze and luminous materials. The market combines village assets with instanced architectural parts. See the [art library](art-library.md) for credits, local Fab dependencies and terrain generation. Decorative vegetation is client-side. Tree trunks use simpler collision on both sides. The crates use server physics.

The following models and textures are available under [Poly Haven’s CC0 license](https://polyhaven.com/license). The trees and shrubs have reduced geometry. The runtime materials use masked foliage and custom surface tiling.

| Use | Source |
|---|---|
| Canopy and understory | [Jacaranda](https://polyhaven.com/a/jacaranda_tree), [shrub](https://polyhaven.com/a/shrub_01), [grass](https://polyhaven.com/a/grass_medium_01) |
| Shoreline | [Rock](https://polyhaven.com/a/rock_07) |
| Road and ground | [Mossy cobblestone](https://polyhaven.com/a/mossy_cobblestone), [leafy grass](https://polyhaven.com/a/leafy_grass) |
| Houses and docks | [Old stone wall](https://polyhaven.com/a/old_stone_wall), [grey roof tiles](https://polyhaven.com/a/grey_roof_tiles), [wood](https://polyhaven.com/a/wood_table_001) |

The public checkout contains the converted assets. Raw source files for reimport are separate. Epic template resources stay out of Git. Install them through the engine launcher on each development machine.

## People on the night watch

Walk west from the market to meet Pell, the rope maker. Dara walks the other end of the street. Look for Nessa at the nets, Siv near the register and Ansel on high ground. Approach within 3.2 metres with a clear view, clear your target with Escape and press G to speak. Their replies change after the choice at the bell and as the beacon fires spread. These conversations are local to the listener. E still advances the shared story.

At High Watch, take the curved paving past Sen and turn west. Follow Ansel until he leaves the main walk by the ferns. Stand a step behind him and press **G** when he stops beneath the west lamps. Try it before you light the beacon and again on the next round. What he notices in that last pane depends on the shore you saved.

Residents make fewer trips in bad weather and rest longer at night. Watch for the hand lamps as the beacons answer. Listen for the shore at the eastern end of the street. Flooding carries that sound into the market. A successful ring and the three signal fires have distinct bell pitches. The sound occurs when the event happens and does not replay on joining.

### The wedding road

At the bend below Brinefold, look for seven cloths across the road. Pass underneath and count the next seven. Each wears two rings, like the ones in the net beside Vey. The four lamps on the posts are dark even after sunset. When Vey remembers Lysa, turn around. The lights down the road are the first thing a returning traveller would see. The village keeps them burning after you leave.

### Dyers’ Court

Stand by Vey and look west for a wide staircase between two blue roofs. Walk up between the lamps and through the workshops. The court behind them is where the village dyes its wedding cloths. Look at the board on the blue vat before lighting the beacon, then come back after Vey remembers his wife. The court is an optional detour. The house doors along the road are closed.

### Last Ferry

Follow the cobbles north from Vey, past the west workshops. Look up between the pines for a boat with an eye on each end. Step between the four posts and face back into town. Visit before and after the first signal to learn who painted the ferry. The two lamps hanging from the boat are ordinary fishing lights. The four lamps on the wedding line tell you whether the signal is lit.

### Nessa’s blue line

After lighting Brinefold’s beacon, find Nessa beside the net of wedding rings. Press **G** to ask her about the line. The conversation is optional. Follow the north road to the overturned ferry and look for the blue coil on a post under the boat.

1. Stand within reach and press **E** to free the line. The coil disappears from the ferry.
2. Return to the striped stall beside the fishing net. The brass crank now holds the blue line. Press **E** to wind it and raise the seven cloth fish.
3. Talk to Nessa again. Watch her rounds between the market and the winding gear.

Friends can split the work. The host saves the state of the line and the hanging fish for everyone. Nobody has to carry a quest item. The next beacon can be lit independently.

Starting the repair upgrades that world's save to Bellwater4. Older builds cannot read this format. Keep a copy before using an older build. The new build still reads Bellwater1, Bellwater2 and Bellwater3.

### The marriage register at Widow’s Fold

Follow the salt road west from the fork to Tomas. Walk downhill to the roofed writing desk beside the two rows of graves. Stand on the uphill side and press **B**. Use **Right** to turn the leaf, **Left** to return and **B** or **Escape** to close. Moving away closes the book. An enemy target must be cleared first.

Read the entry once before lighting the beacon with Tomas and once after. Watch the small lamp on the desk. On the reverse, Siv’s rubbing picks up a message about the way home. The route in that message depends on which shore you saved.

Reading is optional and local. Friends can turn pages independently. The book never pauses a shared game. The clerk’s correction and the letter follow the host’s saved beacon and shore choices. The register adds no inventory item or save field.

## The Needle

From the marriage register at Widow’s Fold, head west toward the two cloth standards above the shore. Stand between them and look out to sea on a clear afternoon. The arch gives the net makers their name for this place. Come back at dusk after the third beacon. The two lights recall Vey and Lysa, and the inscription changes. The arch is a distant landmark. The path ends at the overlook, and there is no crossing to the islands.

### The Hush

At Kin Orchard, pass the first pair of lamps and turn toward Brinefold. Look for three small bells on the hillside among the low stone field boundaries. Each is woven from straw and stands on four legs. Walk close enough to read the beekeeper’s custom. Visit again after returning the missing name to the market bell. The hives share the orchard’s memory, so a friend joining later should see the same answer. There is no additional quest or item to collect.

### Finding High Watch in clear weather

Walk south from Widow’s Fold. The paired wheel tracks cross the high ground and disappear into the paving by the gate. Look for a break in the pines behind the curtain wall. The stripped mill stands against the bare channel. Follow the brass rings to Sen and compare the height of the last ring with the roof across the road.

### The fifteen panes

Stand a few paces north of Sen at dusk. Three narrow roofs shelter fifteen dark lanterns on the wall. The flowers below the middle roof are a different colour. With the register corrected and two signals burning, face the wall and press **E** beside Sen. Count the panes again. A friend arriving after the bell should see the same lights. Turn north to follow the tracks back to the Fold.


## The undertow

When the shallows turn dangerous, the HUD asks you to turn inland. If the tide pulls you under, the host checks the last five dry footholds in reverse order. It skips missing floors and occupied spots. A rescue stops auto-run. If none of the five spots is safe you return to spawn. Death still returns you to spawn. The trail lasts only for the current life and is never written into a guild save.
