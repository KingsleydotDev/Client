# Bots

Project: Consolation includes basic multiplayer bot support.

There are two bot AIs, picked with `bots_ai`. Both are experimental.

## Main Command

- `addbot [count]`: spawn one or more bots into the current server
- `addbot 0`: remove all bots (`bots_ai 1` only)

Examples:

- `addbot`
- `addbot 6`

## Names

Bot names are loaded from:

`consolation/bots.txt`

One name per line, read when the game starts. If the file is missing, it is created with a default list of names.
Both bot AIs use this file.

## `bots_ai`

`1` (default) uses the newer bot AI, `0` uses the original one.

## The Newer Bot AI (`bots_ai 1`)

- Walks a waypoint graph of the map. If a map has no graph, or a stale one, it is generated when bots join
  (`bots_autogen 1`). Graphs are stored in `consolation/Bots/Waypoints`.
- Every bot gets a skill level, a play style with a matching loadout, and a ping of its own.
- `sv_bots_fill <count>` keeps that many players in the match in total, with bots making up the difference.

| Dvar | Default | Purpose |
| :--- | :--- | :--- |
| `bots_skill` | `5` | `0` mixed, `1` worst to `7` best, `8` adaptive, `9` random, `10` adaptive hard |
| `bots_class` | `0` | `0` mixed play styles, `1`–`12` gives every bot that one |
| `bots_type` | `1` | `1` bots go looking for enemies, `0` they roam the map |
| `bots_prone` | `0` | `1` lets bots go prone and drop shot |
| `bots_freeze` | `0` | `1` holds the bots still |
| `bots_settings` | `0` | `1` loads the settings file, `2` writes the live values to it |

All `bots_` settings are kept in `consolation/Bots/botsettings.txt`, each with a description of what it does.
The file is created on first launch and read every time the game starts.

## The Original Bot AI (`bots_ai 0`)

### `bot_difficulty`

Live server-side integer setting, range `0`–`3`, default `0` (Easy).
No cheats or bot respawn are required. It does not change bot health.

| Value | Level | Turn speed | Reaction | Fire burst / cycle | Aim error |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 0 | Easy | 45°/s | 900 ms | 100 / 1400 ms | ±4° |
| 1 | Regular | 75°/s | 650 ms | 130 / 1000 ms | ±2.5° |
| 2 | Hardened | 100°/s | 450 ms | 160 / 800 ms | ±1.25° |
| 3 | Veteran | 120°/s | 350 ms | 180 / 650 ms | ±0.5° |

Use `bot_difficulty 0` for the gentlest setting. Easy and Regular do not
aim down sights; aim error varies over time rather than locking onto an exact
point. Selecting a different visible enemy restarts the reaction timer.
Melee also uses reaction/burst timing.

### `bot_maxHealth`

Cheat-protected integer dvar with a range of `1` to `1000`. Each new server
initializes it from `scr_player_maxhealth` after script initialization; an absent,
invalid or out-of-range setting falls back to `100`. Bot entity health, the
actual player-state health stat and both maximum-health fields use this limit,
even if a native loadout would otherwise supply a different maximum.
Bot commands preserve the selected loadout; stuck recovery no longer writes
a bogus class index that could trigger native loadout/health initialization.

After server startup, enable `sv_cheats 1` and set `bot_maxHealth 200` (for
example). The new value applies when each bot next respawns, not to its current
life. Kill existing bots once to test the changed spawn health. Runtime checks
retain each life’s chosen maximum without healing wounds or reviving dead bots.
Starting another server/map initializes the setting from game settings again.

Bots take exactly the weapon's damage multiplied by its hit-location value.
QoS's hidden reductions for cover, the extra-health perk and class resistance
still apply to players, but no longer to bots.

### Behavior

Candidate visibility is reused for up to 150 ms, dropped early when the bot or
the target moves far enough, and limited to 2800 world units. The selected enemy
is checked again before firing, and both pitch and yaw must be aligned. Bots keep
close visible enemies and only look for hidden ones from remembered sightings or
recent gunfire.

Bots stop sprinting when engaging within firing range. Fire bursts and releases
let semi-automatic weapons fire again. `sv_botsPressAttackBtn 0` also disables
close-range melee.
