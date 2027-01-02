# The game's own words

Retail's texts and pictures name many things that no symbol names. A word that
the game itself uses for a value wins over ours. Three places hold them.

## The string table

`GRUNTZ.EXE` has 255 strings in its `RT_STRING` resources. Numbers `0x8003` to
`0x8023`, `0x80dd` to `0x80e4` and `0x8149` are errors, `0x8108` to `0x8148`
and `0x81d8` to `0x824d` the texts of the help books in the levels, `0x8177`
to `0x819a` the titles of the levels, and the rest messages. The help books
are the glossary of the game:

| word in the text | string | thing |
| :-- | :-- | :-- |
| toggle switch, hold switch, once-only switch, multigrunt switch, up-down switch, timer switch, secret switch, pressure plate | `0x8119` to `0x811e`, `0x8140`, `0x810a` | the switch tiles |
| two-directional arrowz | `0x811f` | the arrows that a switch turns round |
| brick padz | `0x81de` | the silver squares on which brickz are laid |
| dirt moundz, holez | `0x8127`, `0x8143` | what a shovel digs out and fills in |
| spikez, toob spikez | `0x810f`, `0x81e3` | the spikes on the ground and at the water |
| toggle bridgez | `0x8212` | the bridges that rise and sink by themselves |
| goo well, grunt ovenz, grunt machine | `0x8111`, `0x8112`, `0x8115` | parts of the status bar |
| action optionz | `0x8117` | the two buttons over a selected grunt |
| warpstone piece | `0x80e0` | the quarter of the warpstone that a level hides |

The names of the error strings follow their text, such as `IDS_WORLD_WORK_PAGE`
for "Can't create the work page."

## The pictures

An image set is named for what it shows, and the code that builds a status-bar
item passes the key next to the item's command: the item `SBICMD_HELP` has
the picture `GAME_STATUSBAR_TABZ_GAMETAB_HELP`. The pictures themselves are in
the demo's `GRUNTDEM.REZ` (`GAME/IMAGEZ`, `AREA1/TILEZ`, `GRUNTZ/IMAGEZ`), as
PID files with their palette inside. Some hold text: the six frames of
`GAME/IMAGEZ/STATUSBAR/TABZ/DIALOG/REASON` read "Warpstone piece recovered",
"All fortresses overtaken", "Lost all Gruntz", "Time expired", "Fortress
overtaken" and "Lost Warpstone", which are the values 1 to 6 of
`FinishLevelReason`.

## The kinds of the action tiles

The editor calls the value of a tile its attribute and names only 0 to 4 ([level
editor labels](level-editor-labels.md)). The 28 levels that came with
GruntzEdit give the other values to these tiles, the same in all of them
unless noted:

| kind | tiles | picture |
| :-- | :-- | :-- |
| `0x0a` | `0x9d`, `0x9e`, `0xa5`, `0xa6` | water |
| `0x0b` to `0x0e` | `0xcd` to `0xd0` | arrow up, down, left, right |
| `0x0f` to `0x12` | `0xc9` to `0xcc` | two-directional arrow up, down, left, right |
| `0x13` | `0xd1` | cross of four arrows |
| `0x1e` | `0x4d` to `0x50` | rock on the first ground |
| `0x1f` | `0x51` to `0x59`, `0x60` to `0x62`, in some areas to `0x65` | rock on the second ground |
| `0x20` | `0xbf`, `0xc0` | spikez |
| `0x21` | `0xb6` to `0xbe`, `0x11e` to `0x126` | giant rock |
| `0x22`, `0x23` | `0xc3`, `0xc4`; `0xc5`, `0xc6` | mound, hole |
| `0x24` | `0x8e` to `0xa9`, by area | the edge of the water |
| `0x33`, `0x34` | `0xdd`, `0xde` and every fourth pair after | toggle switch up, down |
| `0x35`, `0x36` | `0xdf`, `0xe0` and every fourth pair after | hold switch up, down |
| `0x37`, `0x38` | `0xed`, `0xee` | multigrunt switch up, down |
| `0x39`, `0x3a` | `0xd9`, `0xda` | once-only switch up, down |
| `0x3b`, `0x3c` | `0xef`, `0xf0` | up-down switch up, down |
| `0x3d`, `0x3e` | `0xf1`, `0xf2` | secret switch up, down |
| `0x3f`, `0x40` | `0xf3`, `0xf4` | timer switch up, down |
| `0x41`, `0x42` | `0xd7`, `0xd8` | pressure plate up, down |
| `0x5d`, `0x5e` | `0xd5`, `0xd6` | checkered pyramid up, down |
| `0x5f` to `0x6a` | `0xf5` to `0x100` | white, orange, black, green, red and purple pyramid, each up, then down |
| `0x6b` to `0x6e` | `0x101` to `0x104` | water bridge up, down; death bridge up, down |
| `0x6f`, `0x70` | `0x105`, `0x106` | crumbling water bridge, crumbling death bridge |
| `0x71` to `0x74` | `0x107` to `0x10a` | toggle water bridge up, down; toggle death bridge up, down |
| `0x96` | `0x12d` | brick pad |
| `0x97`, `0x98`, `0x99` | `0x12f` to `0x149` | brickz, one, two and three high |
| `0x9a` | `0x12e` | the steel post at the end of a wall of brickz |
