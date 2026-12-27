# Home hosting and connectivity

**Proposed first implementation.** No public service, internet listener or Epic Online Services deployment is configured by the creator kit.

## Keep the first deployment small

Use Unreal networking and replication. A listen server runs the world on one player's machine while that person plays. It ends when the host exits. Save locally on the host and demonstrate restoration after a restart before promising persistence. Offer a dedicated server later for guilds that need availability when their members log off. [Epic's server models](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine)

Keep offline play and trusted LAN tests independent of a hosted directory. Evaluate Epic Online Services for online lobbies, invites and peer connectivity. Direct peer connections may expose network addresses. For public events evaluate forced relays and measure latency. A provider outage should affect dependent online features only. Keep provider credentials outside content and user saves. Do not build a custom relay or require Cloudflare for this phase. [Epic peer connectivity](https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/p2p-intro) and [relay options](https://dev.epicgames.com/docs/api-ref/enums/eos-e-relay-control)

## Ownership across machines

| Authority | Decides | Cannot decide |
|---|---|---|
| Player home | Collection, selected loadout, invitations to home | Competitive balance on another host |
| Destination | Match simulation, guest limits, approved equipment effects | Permanent changes to a visitor's collection |
| Directory | Which previews it lists | Admission, ownership or automatic installs |
| Calendar | Event timing and proposed destination | Guest consent or changes to another world |
| Official core | Compatibility and release policy | Which private worlds a person must join |

## Evidence before scaling

Start with a packaged two-player session on separate machines. Test LAN, then separate home networks with direct and relayed connections. Log the build, hardware, player count, mode, AI count, CPU, resident memory, host upload, server frame time, latency, disconnects and save recovery. Compare idle, busy encounters and a simultaneous arrival. Repeat at four and eight players only after the smaller run is stable. Publish measurements by workload. No home hardware or monthly price guarantee follows from the architecture alone.

Decide whether to add a dedicated process based on observed contention, continuity requirements and total operating cost. A guild should be able to export its saves and move hosts. Preserve a restore-tested backup before changing versions.
