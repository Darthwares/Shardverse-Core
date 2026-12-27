# Player and contributor safety

The starter is for offline development. The local schema checks shape and size. It does not establish identity, authenticate senders, sandbox arbitrary game code or protect against a machine owner editing their own files. Do not use it to store valuable inventory or run an open server.

## Separate data from authority

- A destination card contains a version, ID, display name and supported modes. A name is display text even if it resembles an instruction. Do not pass labels into commands, rich markup, file paths or agent instructions. No URLs, executable fields, access policies or inventory writes are accepted by the card schema.
- A visitor gets a session-specific representation of approved items. Destination hosts simulate effects only. Treat external reward claims as unverified. A failed join must leave the authoritative inventory unchanged.
- Discovery and content delivery are separate. A portal must never automatically install a plugin, native module, Blueprint or creator script. Keep the first network tests on mutually reviewed builds. Content provenance and compatibility are release gates.
- The local MCP service is a trusted local tool with write access to its configured home. Keep it on standard input and output. Do not expose it to other players or give a shard access to the editor, shell or credentials. Only point it at a private directory controlled by the user.
- A local revision counter prevents stale writes through the tool. It cannot arbitrate between independent servers. Use tested platform identity and networking facilities before remote play. Reject unknown protocol versions and unsupported modes without modifying saves.
- Separate public preview information from host addresses, private invitations and player records. Keep the minimum logs needed for operations. Document retention before collecting player data.

## Release and recovery

Use an isolated environment for community submissions. Run untrusted tests without production credentials or write-enabled repository tokens. Inspect dependency and workflow changes before merging. Pin reviewed versions, preserve lockfiles and record artifact provenance. Verify licenses before redistributing content. Keep tested restore points for persistent state. A migration must be recoverable even if the host loses power.

Before public play demonstrate revoked admission, incompatible clients, full worlds, failed returns, rejected inventory writes and recovery after a host disconnect. Before trade additionally demonstrate both parties' consent and recovery without loss or duplication. These are future acceptance criteria.

Report safety issues privately to the project owner. A private reporting channel must be established before public release. Do not post personal saves, access credentials or private invitations in public issues.
