# Shardverse

One Unreal world can host different game modes. Everyone in a session shares one mode. The host picks again at the next launch.

## Play Bellwater on Mac

For a standalone Development build, run [Tools/PackageMac.command](Tools/PackageMac.command) and open **Bellwater.command** in the resulting **Play Bellwater** folder. Keep the folder intact. See [package and LAN instructions](docs/bellwater.md).

For editor development, open [Bellwater.command](Bellwater.command) with Unreal 5.9, Xcode and Metal installed. It launches a local server and connects your player. See [controls, LAN setup and saves](docs/bellwater.md). Run `./Bellwater.command build` after updating source.

Press **F10** for input and HUD preferences. [The shard quality standard](docs/shard-quality.md) defines the review roles and performance tests for Bellwater and future worlds.

## Project guide

- [Bellwater art library and terrain](docs/art-library.md) and [playtest checkpoint](docs/bellwater-checks.md)
- [Founding tenets](TENETS.md) and [core ownership](OWNERS.md)
- [How to contribute](CONTRIBUTING.md) and [safety boundaries](SECURITY.md)
- [Worlds and session modes](docs/worlds.md), [home hosting](docs/hosting.md) and [live events](docs/events.md)

## Start with a coding agent

Open this folder and paste the following paragraph into your agent.

> Set up Shardverse from this checkout using AGENTS.md. Check prerequisites, run the creator tests and confirm the local MCP connection. Resume my existing home or create a private one. Show me its name and supported modes, and prepare a local preview for one of them. Keep my home outside the shared repository. Leave publishing and network hosting off.

## Start manually

Use Node 22.15+ and npm. No game assets or Unreal installation are needed for these checks. From the repository root run the following in a POSIX shell.

```sh
npm ci --prefix creator --ignore-scripts
npm test --prefix creator
node creator/cli.mjs init '{"name":"Bellwater","supported":["rpg","strategy","arpg"]}'
node creator/cli.mjs stage '{"mode":"arpg"}'
node creator/cli.mjs share
```

Use `node creator/cli.mjs show` to inspect the current revision. An example rename is `node creator/cli.mjs rename '{"revision":0,"name":"Hearthwood"}'`. Reuse a home with `node creator/cli.mjs init` without arguments. The first home lives in a sibling directory named Shardverse-Homes. Set SHARDVERSE_HOMES to a separate private directory for each additional home. Back it up independently.

## What exists

The creator CLI and local MCP server manage manifests and bookmarks. A shared card contains a public name, ID, version and supported modes. It grants no access. This first Unreal 5.9 C++ host reads a local snapshot at world startup and exposes the selected mode to Blueprints via replicated game state. The default editor map displays a Slate home preview. Bellwater runs separately through its launcher. See [interface and font setup](docs/interface.md). Bellwater supports one RPG chapter with local multiplayer. Live portals, authentication, inventory transfers and a hosted service remain outstanding. Only use localhost or a trusted private network.

Read [the world contract](docs/worlds.md) before adding a profile. No project license has been selected yet.
