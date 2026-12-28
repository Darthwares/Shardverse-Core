# Bellwater field notes on NPC decisions and world art

This review sampled six public YouTube tutorials in a muted browser. I checked the editor or game frames at the linked times against excerpts from the on-page transcripts. These were selected passages. No complete viewing, audio review or local reproduction of all six tutorials is claimed. The links identify observations. The Bellwater experiments and acceptance checks below are project-specific proposals unless marked implemented.

## Can a salt echo keep chasing when the crossing disappears?

**Behavior Trees.** A green area on the navigation display may be disconnected from the NPC's current island. The task graph also has separate completion paths for movement success and failure. See [AI Part 2, reachable areas at 05:31](https://www.youtube.com/watch?v=hbHqv9ov8IM&t=331s) and [the task exits at 07:34](https://www.youtube.com/watch?v=hbHqv9ov8IM&t=454s).

Test a pursuit during the dry verdict. Remove the crossing, invalidate the old route and verify that the server releases the movement task and chooses a reachable home position. Record time to recovery and watch for repeated failed path requests. The existing swept movement toward a point at home elevation needs a separate navigation test before taking enemies into the hills.

**Perception.** The [sight settings at 01:54](https://www.youtube.com/watch?v=bx7taRBjJgM&t=114s) separate sight and loss radii. The presenter distinguishes the visible actor from its last observed location in the [11:24 transcript passage](https://www.youtube.com/watch?v=bx7taRBjJgM&t=684s). The [13:20 editor frame](https://www.youtube.com/watch?v=bx7taRBjJgM&t=800s) shows a Blackboard condition guarding the random movement branch. A change to that key can interrupt the active task. Compare the [14:31 gameplay debugger](https://www.youtube.com/watch?v=bx7taRBjJgM&t=871s) with the 14:35 transcript, where the presenter discovers that a perception update alone did not trigger pursuit.

Test two players on opposite sides of the inn. Have the nearer one break sight and the second stay visible. Inspect the server's active target and last observation independently. Stop attacks through the wall, expire the stale observation and clear it immediately if that player disconnects. Run the case in both ownership orders.

**StateTree.** The tutorial reevaluates exploration and pursuit on perception events and uses a curve to score a competing need. See [Utility AI in State Trees at 10:16](https://www.youtube.com/watch?v=7oN-JW7IQeI&t=616s) and [the stamina curve at 15:44](https://www.youtube.com/watch?v=7oN-JW7IQeI&t=944s).

Try this first on a Brinefold resident. Let a squall trigger a choice between tending the net and sheltering. Keep a conversation active until it ends. Hold weather near the threshold and check for oscillation. Log the decision reason and confirm that two clients see one server decision. Prototype one decision system per actor to avoid competing movement orders.

**Environment Query System.** A query result feeds a Blackboard key in [Understanding EQS at 11:02](https://www.youtube.com/watch?v=PDPN18II6nI&t=662s). The [19:20 grid](https://www.youtube.com/watch?v=PDPN18II6nI&t=1160s) and [19:41 scoring view](https://www.youtube.com/watch?v=PDPN18II6nI&t=1181s) illustrate candidate selection and the effect of the distance test.

Try a small search around a visible target. Reject disconnected shores, blocked sightlines and occupied spots before scoring distance. Inspect the winning point from the echo's location on the ridge and below it. Pass the server-selected target as query context. A fixed local-player index would give the wrong result in co-op. Measure queries per second with several enemies and stagger refreshes.

## Can the forests frame the road without hiding the town?

**PCG.** The cabin tutorial marks a [blocking volume at 07:12](https://www.youtube.com/watch?v=AobpAYMZOJM&t=432s), reads it in the [graph at 07:24](https://www.youtube.com/watch?v=AobpAYMZOJM&t=444s), then adjusts [young growth at 10:53](https://www.youtube.com/watch?v=AobpAYMZOJM&t=653s) and [excludes earlier layers at 11:40](https://www.youtube.com/watch?v=AobpAYMZOJM&t=700s).

Implemented in [Coast.inl](../../Source/Shardverse/Coast.inl) using seeded C++ placement. The regional scatter reserves roads and 42-metre clearings around three settlements. Small plants remain on the verges. Four local tree silhouettes vary the canopy. The code groups transforms by mesh and uses hierarchical instances for ordinary regional meshes. The project still needs a camera walk across each culling boundary and a comparison of warm frame times on the same hardware. Check both directions on the high road, looking for trees through roofs and conspicuous gaps at the clearing edge.

**Fab.** The [Fab to UE5 walkthrough at 02:08](https://www.youtube.com/watch?v=9YgSxtEiuUM&t=128s) searches for rock assets. The author chooses a [quality tier at 02:14](https://www.youtube.com/watch?v=9YgSxtEiuUM&t=134s) and checks the [imported content at 02:34](https://www.youtube.com/watch?v=9YgSxtEiuUM&t=154s).

Four market plots now use two optional Provençal facades. The visual meshes fit the same collision footprints as their public substitutes. Check the startup counts for four forest variants and four house placements with the local packs. Repeat without the packs and verify the same walkable gaps. The market rocks currently use high-tier scans. Compare a medium-tier import in an isolated review project before changing the shared path. Record memory, warm frame time and the visible silhouette down the lane. Keep the [art inventory](../art-library.md) and usage rights in sync with what ships.
