# Middle-earth conversion tools

These tools generate the data tables in `mods/middleearth/txtdata/` from the
Middle-earth fork (`DakkJaniels/DevilutionX-MiddleEarthMod`, pinned at
`aac82a9c183203c1eb5dbb337f4fe281e30bb9a4`). They are not part of the game.

The fork's tables are C++ arrays. Instead of parsing them, `dump_monsters.cpp`
is compiled against the fork's own sources and prints the exact values; the
Python converters then translate fork units and enums to the current schemas.

```sh
tools/middleearth/regenerate.sh /path/to/DevilutionX-MiddleEarthMod
```

Conversion rules worth knowing:

- Monster slots keep their `MT_*` IDs; the fork's enum order matches the current one.
- Dungeon levels: the fork spawned on `currlevel` in `[v / 2 + 1]`, so `v // 2 + 1`.
- Animation rates of 0 become 1 (both engines clamp to 1 tick per frame).
- Skeleton King gets `NOLIFESTEAL`: the fork replaced his hardcoded drain with the
  `LIFESTEAL` flag and did not give it to him.
- Unique monsters: the engine reserves 13 special slots, the fork had 10. Rows 10-12
  (Hork Demon, The Defiler, Na-Krul) are kept from the current table.

Custom art and sound under `mods/middleearth/` were copied byte for byte from the
fork's commit `0f8759b5` (`Packaging/resources/assets/`).
