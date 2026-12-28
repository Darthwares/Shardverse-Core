# Bellwater movement and combat review

## Scope

This review sampled 16 playback frames from seven public YouTube tutorials and talks. Each linked time below is a frame inspected in the player. The observations also use the surrounding transcript passages. This was a targeted review of excerpts. Audio, complete playback and frame-by-frame motion analysis were outside the review. The listed tests are proposals for Bellwater. Passing them requires evidence from the game itself.

## Locomotion and facing

**Motion Matching and the Game Animation Sample in UE 5.4, Unreal Fest 2024** · [07:24](https://www.youtube.com/watch?v=tNw9lD2PW3U&t=444s) · [14:49](https://www.youtube.com/watch?v=tNw9lD2PW3U&t=889s)

The running example and the debugger view show two sides of the same problem. The presenter explains how a Chooser restricts the candidate database for a start or pivot, so an otherwise similar idle pose cannot delay a move. For Bellwater, record the input, acceleration and first visible step together. If a movement delay appears, determine whether the capsule or the animation starts late before changing acceleration again. A motion matching trial would need its own performance comparison against the current blend space.

**UE5 How To Strafe (In 3 MINUTES!)** · [01:21](https://www.youtube.com/watch?v=qKZRuxgRYyk&t=81s) · [02:02](https://www.youtube.com/watch?v=qKZRuxgRYyk&t=122s)

The blend space arranges walking and running samples above idle, with backward movement represented at both ends of the direction axis. The graph takes velocity relative to actor rotation. Bellwater uses controller yaw and the template's directional blend space. Hold S and alternate A and D while circling a salt echo. Check that the backward pose stays consistent across the angle wrap and that a second player sees the same facing.

## Combat animation and character fit

**How To Blend Upper And Lower Body Animations, Pitchfork Academy** · [13:31](https://www.youtube.com/watch?v=8JS9jC2q78Q&t=811s) · [20:29](https://www.youtube.com/watch?v=8JS9jC2q78Q&t=1229s)

The tutorial places a montage on the upper branch of a per-bone blend. Its example starts at spine_01 and preserves the locomotion pose below that branch. The later gameplay example shows the raised arms. Bellwater's two template attacks are full-body clips for a stationary WarriorMage. Keep their movement interruption until a dedicated upper-body slot is available. Test a run immediately after a strike, then attack while running, jump, land and switch classes. Check foot plants, blade continuity and capsule position from a second client.

**Animation Retargeting Tutorial, Mocap Central** · [01:08](https://www.youtube.com/watch?v=3lNJ2jfeNwk&t=68s) · [09:26](https://www.youtube.com/watch?v=3lNJ2jfeNwk&t=566s) · [10:41](https://www.youtube.com/watch?v=3lNJ2jfeNwk&t=641s)

The skeleton tree, boot alignment and side-by-side playback illustrate three distinct checks. Compare joint naming and hierarchy first. Then inspect ground contact and hand clearance on the dressed character. Before accepting a new human rig, compare it against Manny on the same clips and camera, including the ascent at High Watch. Correct the retarget pose before using a global mesh offset that could hide one bad clip and break the rest.

**Attach a Weapon to your Character using Sockets** · [08:51](https://www.youtube.com/watch?v=6WjrtpCOQXo&t=531s) · [11:27](https://www.youtube.com/watch?v=6WjrtpCOQXo&t=687s)

The editor preview shows a grip adjustment. The play view shows the separately attached weapon. Bellwater currently attaches the blades to hand bones and drives their world rotation procedurally. Inspect both grips with a preview mesh at rest, strike and recovery, then verify actual runtime equipment on both clients. Dedicated grip sockets and dual-wield clips remain a separate art task.

## Camera and action bar

**Easy Smooth Camera Collision Tutorial** · [00:18](https://www.youtube.com/watch?v=3WfuIz2A9vo&t=18s) · [03:47](https://www.youtube.com/watch?v=3WfuIz2A9vo&t=227s) · [04:49](https://www.youtube.com/watch?v=3WfuIz2A9vo&t=289s)

The comparison shows a wall beside the player. The setup gives collision responsibility to the primary arm and applies lag on a child arm. Test Bellwater's existing arm along the market stalls and under the bell, with a friend crossing behind the player. If experimenting with smoothing, check rapid camera reversal and wall penetration. A delayed camera can expose the far side of an obstacle. Preserve immediate collision retraction and evaluate smoothing during recovery.

**Action RPG Part 8, Cooldown UI, Ryan Laley** · [13:15](https://www.youtube.com/watch?v=XUaFLkicb28&t=795s) · [13:38](https://www.youtube.com/watch?v=XUaFLkicb28&t=818s)

The graph normalizes remaining time to an ability's duration. The play view shows the action bar during an attack. Bellwater can derive the fraction from the replicated ability deadline and server clock. Keep the shared lock and insufficient energy visibly distinct. Test a one-second strike and a longer ability together, repeatedly press the longer one, and verify each indicator clears when the server will accept the cast. Check legibility over both flooded cobbles and night lighting.

## Acceptance record

The movement reviewer should attach local and observer captures of the same route, the build revision, rig and animation names, frame times, and any network corrections. The UI reviewer should compare the displayed cooldown to server acceptance. The character artist should inspect the feet and both hands under movement. The automated VoidSlinger journey covers a different class and cannot sign off WarriorMage melee, camera behaviour or retargeting.
