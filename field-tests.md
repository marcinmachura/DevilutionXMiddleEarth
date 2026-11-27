# Field tests

Features where the code works but only playing can tell whether it feels
right. For each: play it, then write your verdict under **Owner:** (keep,
change how, or revert). Bugs go to the in-game checks in [progres.md](progres.md).

Start the game with `/home/mmachura/src/middleearth.sh run`.

## Bow and crossbow speed

Fast, Faster and Fastest Attack now speed up bows and crossbows exactly as they
speed up melee weapons (vanilla Diablo only lets Fast Attack affect bows).
Some of the mod's bows carry these effects on the base item: Heavy Crossbow
(Fastest), Crossbow and Elven Bow (Faster), Mallorn Bow (Fast). Without this
change only the Mallorn Bow's would work.

To try: a Noldo (Rogue) with a plain bow, then a Crossbow and Heavy Crossbow
from the shop or drops; compare how fast arrows fly out.

To undo or tune: `rangedAttackSpeedFromAllFlags` in
`mods/middleearth/txtdata/mod_rules.tsv` (0 = vanilla).

**Owner:**

## Multiplayer only

The main menu has no Single Player entry. Play solo through Multi Player ->
Loopback. Heroes are multiplayer heroes (shared with nobody else; saves are
`.mesv`).

To try: start, create a hero via Multi Player -> Loopback, play, quit, come back.

**Owner:**

## Diablo only

With the mod on, Hellfire is never loaded and the Diablo/Hellfire question at
startup is skipped; Hellfire's classes (Monk, Bard, Barbarian) are not offered.

To try: in Settings -> Mods, enable Hellfire too, restart; the game should
still be plain Diablo with Middle-earth content.

**Owner:**
