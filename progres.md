# Middle-earth port progress

Porting the 2021-23 Middle-earth fork onto current DevilutionX as a mod
(`mods/middleearth`). Current DevilutionX decides how the game works; the fork
supplies content: monsters, items, spells, text, art, sounds, names.
Plan and background: [migration.md](migration.md). Handoff notes: [summary.md](summary.md).

Build and play: `./middleearth.sh build`, then `./middleearth.sh run` (repository root).

## Where we are

| Area | Status |
| --- | --- |
| 1. Setup and tooling | done |
| 2. Content in the mod | done |
| 3. Engine support for the content | done |
| 4. Still to port | done |
| 5. In-game testing | 1 of 12 |
| 6. Multiplayer | done |
| 7. Release | 2 of 6 |

The mod loads and starts, and Galadriel was confirmed in town by the owner
(2026-11-26). Next step: play through the checks in section 5.

Owner decisions (answered 2026-11-27; things to judge by playing are in
[field-tests.md](field-tests.md)):

- **Bow speed:** follow the fork: Fast, Faster and Fastest Attack all speed up
  bows and crossbows. Done (`rangedAttackSpeedFromAllFlags`); to be judged in play.
- **Game modes:** multiplayer only (solo play over loopback), Diablo only, as in
  the fork. Done (`multiplayerOnly`, `diabloOnly`).
- **Asset rights:** ignored for internal testing; the owner will consult the
  original authors and lawyers before any public release.
- **Bosses:** rename them as in the Middle-earth mod; names not known from the
  fork go to field-tests.md for the owner to decide.

## 1. Setup and tooling

- [x] Branch `middleearth`, out-of-tree build in `build-middleearth/`, test
  folder `me-testrun/` (does not touch real saves).
- [x] `middleearth.sh build|run|release` in the repository root (under git
  since 2026-11-27); builds go next to the repository, and it refuses to
  build if the repository has in-source build files.
- [x] Code on GitHub: the owner's fork github.com/marcinmachura/DevilutionXMiddleEarth,
  branch `middleearth`, checked out in `/home/mmachura/src/DevilutionXMiddleEarth`.
- [x] `tools/middleearth/regenerate.sh` rebuilds every mod table from the fork
  reproducibly (see `tools/middleearth/README.md`).
- [x] `middleearth_test`: checks the mod's data loads through the engine, assets
  exist, and vanilla data is unchanged when the mod is off.

## 2. Content in the mod

- [x] **Monsters:** all 138 base monsters and the unique monster table (fork's
  10 special + 87 random uniques).
- [x] **Items:** 156 base items, 83 prefixes, 95 suffixes, 89 unique items;
  item cursor sheet (267 frames) and 61 floor animation changes.
- [x] **Classes:** Warrior/Rogue/Sorcerer stats; names Dunadan, Noldo, Istar.
  Starting gear uses the same slots, which now hold Middle-earth items.
  Rebased onto the fork's master on 2026-11-27, which added a
  `classAvailabilityFlags` row to class files; the mod's copies carry the
  vanilla values.
- [x] **Spells:** Thunder (in Flame Wave's spellbook place), Escape, Teleport in
  town, Resurrect, Blood Star and other value changes.
- [x] **Town:** NPC names (Celebrimbor, Barliman, Gandalf, Galadriel, Rosie,
  Gollum, Herb-Master, Grima, Wounded Knight), moved NPCs, town portal
  positions, warp labels ("To the Pits of Angband"...).
- [x] **Text and sound:** 13 changed speeches, 22 sound changes; NPC names also
  used in dialogue, quest log and item names (owner's request, beyond the fork).
  Voice audio still says the vanilla names.
- [x] **Bosses:** Morgoth, Sauron (Lazarus) and Bert (the Butcher) named as in
  the fork, also in dialogue and quest log. The bosses the fork kept got
  Middle-earth names at the owner's request (King of the Dead, Baldor,
  Alatar, Grishnakh, Snaga, Black Serpent; table in field-tests.md). Non-boss
  lore names (Albrecht, Horadrim, Tristram...) are listed there for the owner.
  Also fixed the fork's "allen Istar" typo (Fallen Istar).
- [x] **Objects:** urns instead of barrels, book and bookshelf graphics.
- [x] **Morgoth:** killing him does not end the game (as in the fork).
- [x] **Saves:** own `.mesv` save files, never mixed with vanilla saves.
- [x] **Item description lines:** the fork's `ItemPanelList` (34 base items,
  e.g. "Grants Haste & Harmony") via a new optional itemdat `description`
  column, shown in the item's description.
- [x] **Thunder damage text:** the spellbook shows 6 to (2 + level) x 3, as in
  the fork (any spell made of several Lightning missiles shows their total).

## 3. Engine support for the content

Optional data columns, flags and files; empty or unused in vanilla tables, and
vanilla behavior is checked in `middleearth_test`.

- [x] Holiness: weapons that stop monsters healing (`NOHEALMON` power).
- [x] Monster melee life steal flag; Skeleton King opts out as in the fork.
- [x] Stone Curse immunity for chosen monsters.
- [x] Unique monster level per difficulty (Normal/Nightmare/Hell).
- [x] Infravision item power.
- [x] Unique-monster-only special drops (owner decision 2026-11-26) and
  Hellfire item slots usable in Diablo.
- [x] Spells with three missiles; spellbook layout file; object display names;
  Tristram override file.
- [x] Mod rules file `txtdata/mod_rules.tsv`: `multiplayerOnly`, `diabloOnly`,
  `rangedAttackSpeedFromAllFlags`.

## 4. Still to port

- [x] Item description lines (see section 2).
- [x] Thunder damage text (see section 2).
- [x] Escape cast sound: `cast3.wav` as in the fork, added to the sound table
  as `CastMagic` (the file is in diabdat.mpq; vanilla dropped the entry).
- [x] Etherealize: timed immunity to melee and arrows with the fork's duration
  and shield icon (Scroll of Etherealize). Current DevilutionX already had the
  immunity checks but nothing that switched them on. It is a timed missile, so
  every client applies it without a network message; a player joining the
  level mid-effect does not see it (matters only for player-vs-player).
- [x] Spell hotkeys and controller spell slots: the fork's only change
  (`e7d73ddb`) fixed a loop over 8 instead of 4 controller spell slots;
  current DevilutionX already loops over 4. Nothing to port.
- [x] Game modes: multiplayer only (Single Player hidden; solo play over
  loopback) and Diablo only (Hellfire is never loaded with the mod and the
  startup Diablo/Hellfire choice is skipped). Hellfire's extra classes are
  therefore not offered.
- [x] Bow speed: Fast, Faster and Fastest Attack speed up bows and crossbows
  like melee weapons.

## 5. In-game testing

Each item: play it with the mod on and note anything wrong.

- [x] Town: all NPCs present (Galadriel confirmed by the owner).
- [ ] Town: talk to every NPC, open each shop, check names and dialogue.
- [ ] New hero of each class: names, stats, starting gear. (All three classes
  were played in the 3-player test; names, stats and gear not checked yet.)
- [ ] Dungeon levels 1-4: monsters look and sound right, urns break, books read.
- [ ] Deeper levels and level 16: monster spawns, uniques and their drops.
- [ ] Items: shop stock, drops, item graphics on floor and in inventory, sounds.
- [ ] Holiness weapon stops monster healing; life steal monsters; Stone Curse
  immunity.
- [ ] Spells: Thunder, Escape, Teleport in town, Etherealize scroll; spellbook layout.
- [ ] Kill Morgoth: game continues.
- [ ] Save, quit, load: hero, inventory and stash come back intact.
- [ ] Nightmare and Hell difficulty.
- [ ] Turn the mod off: normal Diablo and Hellfire still work, old saves untouched.

## 6. Multiplayer

- [x] Joining checks mods: the host's game data carries a fingerprint of its
  packed mods (name + MPQ hash) and loose mods (name) in three formerly
  reserved bytes; a joiner with different mods gets "The host is running
  different mods or mod versions." Built-in mods (Hellfire, clock...) are left
  out, so vanilla games stay compatible with upstream. Limitation: the joiner
  checks, so an upstream client of the same version could still join.
  Games show as `MERT` in the game list (cosmetic).
- [x] Different mod versions are rejected: a packed mod's fingerprint includes
  its MPQ hash. (Loose mods are compared by name only.)
- [x] Loose mod files no longer block Multi Player: the build now packs the mod
  (section 7), and `middleearth.sh run` uses the MPQ; `PackedModAllowsMultiplayer`
  checks no loose data files are active. (Non-debug builds refuse Multi Player
  with loose `.tsv`/`.lua` overrides.)
- [x] Multiplayer test: the owner played with 3 connected players, one hero of
  each class, using the release package; it works (2026-11-27).

## 7. Release

- [ ] Asset rights and credits: deferred by the owner until a public release.
- [ ] `UNPACKED_MPQS` builds do not register mods yet.
- [x] Package the mod: the build packs `mods/middleearth.mpq` (3.8 MB) when
  `smpq` is found, with the loose copy staged outside `mods/`;
  `middleearth.sh run` uses it, and the game starts with it (2026-11-27).
  Needs `smpq` (installed by the owner). Hellfire and the base assets are now
  packed as well.
- [x] Copy-and-play package for another Linux PC: `middleearth.sh release`
  makes an optimized build in `build-middleearth-release/` and
  `middleearth.tar.gz` (~510 MB, mostly `diabdat.mpq`): the game,
  `devilutionx.mpq`, `diabdat.mpq`, the packed mod (enabled), 13 bundled
  libraries (SDL2, SDL2_image and its image libraries, libsodium,
  libsamplerate; system, graphics and sound libraries are left to the PC),
  `play.sh` (saves and settings stay in the folder) and `README.txt`.
  Unpacked and started from a scratch folder on this PC (2026-11-27); not yet
  tried on a second PC. Contains `diabdat.mpq`: private testing only.
- [ ] Install notes for a public release: the package's `README.txt` covers
  starting, multiplayer-only and saves; credits and the asset question remain.
- [ ] Optional: Android and other platforms.

## Dropped from the earlier checklist

The previous 114-item list (see git history before this commit) mixed planning
steps with game work. Its items are either merged above or no longer needed:

- Planning and audit steps (history inventory, ledger reclassification,
  provenance): done as far as they matter; nothing left for the owner to check.
- Importing old fork saves: not supported by decision; old saves stay with the
  old fork. Legacy save mapping is not planned.
- Fork's 65,000 gold stack limit, its monster HP scaling and its Stone Curse AI
  exclusion: replaced by current DevilutionX rules.
- "Lost work" section: the worktree lost on 2026-11-26 has been redone on
  branch `middleearth`; remaining lost items were either redone above or
  replaced by current engine rules.
