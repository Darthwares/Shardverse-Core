# The First Fracture

**Design proposal.** The current creator kit saves local bookmarks. Live discovery, networking and event distribution still need implementation.

## What players experience

At dusk the bell sounds once on every island that opted into the event. A fracture opens in the sky. A third island hangs upside down above the water. The same star appears in each host's map. A player can preview it, join friends, save it for later or dismiss it.

The preview names the creator and shows the mode, expected duration, capacity, admission policy, PvP rules, gear restrictions, required content and a way home. A streamer can share that same preview with viewers. Sharing it does not make a private home public.

## How one announcement reaches many islands

1. **Subscribe.** A home operator chooses a trusted community calendar or accepts a single invitation. A new home has no subscriptions. The host can mute or revoke a source without deleting saved destinations.
2. **Announce.** A creator submits an event to a calendar. Include a stable event ID, revision, issuer, destination ID, UTC window, supported client version and preview metadata. The calendar can review and distribute it. No live edit of another host's map is required.
3. **Validate locally.** Verify the issuer through an established identity service, check expiry and compatibility, ignore duplicate or older revisions and apply local policy. Only built-in effects such as a star, bell or doorway may be requested. Never import code, remote assets or commands through an announcement.
4. **Reveal.** Each online host schedules its own effect. Missed starts show the remaining time on reconnect. An expired event stays closed. Cancellation removes the invitation and stops new admissions without stranding existing visitors.
5. **Enter.** The destination checks actual capacity, build and invitation at join time. A listing cannot override a ban or private guest list. Ask again if the rules changed. Each friend must qualify individually.
6. **Return.** End the temporary guest session. Let the home decide whether to accept an optional story outcome. On a lost connection, recover locally without waiting for the host.

## A crowd is not one server

Publish one destination with multiple explicitly labeled instances if demand warrants it. Keep friends together or offer to wait. Do not split a party silently. A single shared simulation has different costs and must be measured independently. Start with a full-room notice and a wait option. Large-scale instancing can follow evidence of demand.

## Acceptance rehearsal

Use three homes and one destination. Two subscribe and one stays private. Deliver the same announcement twice. Each subscriber sees one fracture and the private player sees none. One subscriber dismisses it. The other visits, loses connectivity and returns with the same inventory. Repeat after revoking an invitation, filling the room, disabling the calendar and cancelling the event. A directory outage must leave local play available.

The most useful creator demonstration is a second group operating its own destination without a core code change. Measure how many invited guests complete the round trip and how many hosts create a second event independently.
