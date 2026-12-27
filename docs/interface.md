# One interface across shards

Expressway Regular is the typeface for game menus, HUDs, creator previews and in-world interface text. World art can vary. Keep labels, action verbs, spacing, focus and reading order consistent when a player crosses a portal.

The Unreal source of truth is [FShardTheme](../Source/Shardverse/ShardTheme.h). Use title, body and caption roles at 36, 18 and 14 Slate units. Use an eight-unit grid. Allow wrapping and preserve player-entered casing. Use midnight for the backdrop, navy for surfaces, ivory for reading, gold for identity and mint for focus and selection. Communicate status in words as well as color.

For a licensed build, supply the licensed TrueType file at `Content/Fonts/Expressway-Regular.ttf` privately. Check that your license covers game embedding and distribution. Do not commit the font. Engine default text is a development fallback when the file is absent. Confirm the font is included in the packaged game and renders at all three sizes before release.
