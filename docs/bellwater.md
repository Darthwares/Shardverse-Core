# Bellwater • The Borrowed Bell

This early Unreal 5.9 game uses separate server and client processes on a Mac. It requires the Unreal 5.9 editor, full Xcode and Metal toolchain. It is an editor development build. It has no public matchmaking, account layer or network authentication.

## Play

On macOS open **Bellwater.command** in the repository root. It starts a local server and opens the game once the server listens. The first build can take a few minutes. Click inside the game to capture input. Close the game with Command-Q to stop the paired server. If port 7777 is already in use by your server, open **Join Bellwater.command** and press Return.

For a friend on a trusted private network, close your local session and open **Host Bellwater LAN.command**. Share the private IP printed in Terminal. Your friend needs the same revision and Unreal setup. They open **Join Bellwater.command** and enter that address. Anyone with network reachability to this address can join. Keep it off public networks. Do not forward ports. The host must stay online.

From Terminal use `./Bellwater.command build` after updates, `./Bellwater.command server` for a standalone localhost server and `./Bellwater.command join` in another terminal for a local client. Stop a standalone server with Control-C. Logs are in Saved/Logs. The map uses an explicit BellMode override. Opening the project directly retains the separate home profile screen.

## On the coast

Walk with WASD, steer with the mouse, jump with Space and adjust distance with the wheel. Near the first houses, use 5–8 to change class. Tab cycles nearby enemies. F selects an ally. Abilities use 1–4. Reach matters. Move close before using melee attacks.

| Key | Calling | Opening moves |
|---|---|---|
| 5 | WarriorMage | Alternate 1 and 2. Spend Edge with 3 to heal or 4 for a ranged strike. |
| 6 | ElementalDruid | Use 1 to cycle Stone, Rain and Storm. Root with 4 and heal with 3. |
| 7 | Mistweaver | Link an injured ally with 4. Build Thread with 1 and 2. Heal with 3. |
| 8 | VoidSlinger | Hit one target three times with 1 and use 2 to collapse the marks. |

Quiet three salt echoes as a group. Beneath the bell, R rings it and removes the crossing. T silences it, floods the village and keeps the route to the First Quay open. Agree with friends first. The server accepts the first valid decision. Defeated players return after five seconds.

## Saves and limits

The host saves the shared objective count and verdict in Saved/SaveGames/Bellwater.sav. Characters, health, class choices, enemies and crate positions reset on restart. Back up the file with the server stopped. To start a different history, move the save outside that folder before restarting. Running a second server against the same save is unsupported.

The starter zone uses procedural geometry, placeholder characters and simple effects. This chapter ends at the bell choice. Expressway needs a separately licensed file. The game uses a fallback otherwise.
