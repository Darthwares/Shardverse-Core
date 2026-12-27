# The Shardverse tenets

Shardverse is a network of independently operated worlds. Every player starts with a place of their own. The promise is a round trip. Build something at home, leave with a friend, change another world together and return with your collection intact.

These principles guide the official core. Most describe intended behavior. See [current capabilities](README.md#what-exists) before describing features publicly.

## 1. A home belongs to its player

Every player should be able to build, decorate, exhibit their collection and invite guests. A private home can exist without a public profile. Its display name can change. Its identifier stays stable and two homes can have the same name. A copied save is a backup of the same home. Mint a new identity for a new creation.

Keep private homes, saves and guest lists outside the shared repository. Creators can version their own content independently. The core must remain usable without cloning anyone else's private repository.

## 2. People choose their connections

Two friends should be able to meet without submitting their homes to a central catalog. The star map can combine direct invitations, saved destinations and optional community directories. A host controls listing, admission, moderation and capacity separately. A bookmark can survive an outage or a rename. A revoked invitation must stop working even if the bookmark survives.

A global event reaches every participating home through advance consent. A feed publisher can announce a destination. Only the local host controls what appears in its sky, and only the player decides to travel. See [The First Fracture](docs/events.md).

## 3. A world can support many ways to play

Use Unreal for the shared runtime. Keep the earlier Three.js project independent. A shard declares its supported modes. Its host selects one for the next session. All participants share that mode until the session ends. A camera preference must never change the match rules. Genre, visibility and player count are separate decisions.

Keep world geometry, landmark IDs and durable history independent of controllers, combat logic and match scores. The same bridge might carry a caravan in an RPG and serve as a supply route in strategy. Each adapter must prove the world works in its mode. See [Bellwater examples](docs/worlds.md). Live mode switching and VR remain future work.

## 4. The collection travels with the player

An enchanted sword keeps its identity, appearance, provenance and upgrades. Visitors receive a temporary way to use an allowed item under local rules. A host can limit its power or leave it safely at home. A host cannot turn the sword into another object or write to the owner's inventory. Mounts and vehicles stay world-specific initially. Match armies and gathered resources stay in the match.

A home record alone cannot prove rarity to strangers. Until independent hosts have a credible way to check provenance, keep competitive and economic rewards isolated. Never give a visited world authority to certify its own prizes for every other world.

## 5. A visit must be reversible

PvP defaults to off and requires clear advance disclosure. A host changing that policy requires a fresh admission decision. A death, ban, unplugged router or failed trip cannot transfer ownership. Guests can leave without the destination responding. No direct trades at launch. A future auction shard is the only proposed exchange venue. Require explicit consent, recovery from interrupted operations and evidence that one item cannot settle twice before enabling it.

## 6. The world carries the story

Let a place show its history through architecture, weather, sound and the visible consequences of choices. A stranger should recognize the results of another community's actions without reading a quest log. Creators may offer story outcomes to neighboring worlds. Receiving hosts choose which local consequences they support. A visitor's story should never silently overwrite a community's history.

Bellwater's tide marks and missing road are examples. The suggestion that Mirrorwater's forty children grew up there is proposed lore. It does not require connecting to the old browser game.

## 7. Creation should be accessible

A contributor should be able to start from one instruction, inspect a local change and test it before publishing anything. Keep the creator tools useful without the full editor. A contribution can be one interaction, a sound, a building, a test or a whole world. Separate original and redistribution-friendly resources from assets requiring individual licenses.

## 8. Grow by invitation, govern the core deliberately

The founder has final authority over the official core, its compatibility promises and releases. Independent creators run their own worlds. Hosting a private world requires no vote from core maintainers. Anyone can propose an improvement. No contribution, directory listing or event invitation grants administrative access. See [ownership](OWNERS.md) and [safety boundaries](SECURITY.md).

When principles conflict, preserve the player's collection and consent first. Prefer a refused visit with an explanation over a risky connection. Document the choice and its reversal path for review.

## 9. Time, terrain and weather belong to the world

A shard has a landscape, a clock and a climate. Design terrain around watersheds, sightlines, shelter and routes that players can learn. Give the place recognizable dawn, daylight, dusk and night. Weather should change what players notice about it. Make those changes legible in every supported mode. An interior can express passing time through windows, sounds or inhabitants.

The host defines the phase, weather and gameplay consequences. Visitors joining late see the same world. A player's rendering settings never change authoritative visibility, movement or collision. Time should continue across ordinary restarts. Test transitions, rejoining, navigation at night and the cost of weather with multiple players.

Use Unreal's strengths deliberately. Build detailed static terrain and architecture for Nanite where supported, indirect light and reflections with Lumen, moving shadows, Niagara effects and instanced vegetation. Provide tested fallbacks for less capable clients. Keep rendering off dedicated servers. Verify these systems in real gameplay at target quality and on modest hardware. Enabling a setting alone proves nothing about visual quality or frame time.
