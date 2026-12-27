# Shardverse

One Unreal world can host different game modes. Everyone in a session shares one mode. The host picks again at the next launch.

## Project guide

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

The creator CLI and local MCP server manage manifests and bookmarks. A shared card contains a public name, ID, version and supported modes. It grants no access. This first Unreal 5.9 C++ host reads a local snapshot at world startup and exposes the selected mode to Blueprints via replicated game state. The starter map displays a Slate home preview. See [interface and font setup](docs/interface.md). No game modes, live portals, authentication, inventory transfers or hosting service have shipped. Keep this experimental build offline.

Read [the world contract](docs/worlds.md) before adding a profile. No project license has been selected yet.
