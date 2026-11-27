# Field tests

Features where the code works but only playing can tell whether it feels
right. For each: play it, then write your verdict under **Owner:** (keep,
change how, or revert). Bugs go to the in-game checks in [progres.md](progres.md).

Start the game with `./middleearth.sh run` in the repository root.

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

## Boss names

Renamed as in the fork (its monster tables), now also in dialogue and the
quest log:

| Vanilla | Middle-earth |
| --- | --- |
| Diablo | Morgoth (Morgoth Bauglir as a monster) |
| Arch-Bishop Lazarus | Sauron the Abhorred (Sauron in dialogue) |
| The Butcher | Bert |
| Red Vex | The Mouth of Sauron (no dialogue) |
| Black Jade | Khamul (no dialogue) |

Bosses the fork kept, named by the port from Tolkien's lore (owner's request,
2026-11-27), also in dialogue, quest log and monster names. Change any you
don't like:

| Vanilla | Middle-earth | Why |
| --- | --- | --- |
| Skeleton King | King of the Dead | the catacombs are already "the Paths of the Dead" |
| King Leoric | the King of the Mountains | the oath-breaking king who became the King of the Dead |
| Lachdanan | Baldor | son of Brego, entered the Paths of the Dead and never returned |
| Zhar the Mad | Alatar the Mad | the other Blue Wizard (the mod already has Pallando) |
| Gharbad the Weak | Grishnakh the Weak | the sly, cringing orc |
| Snotspill | Snaga | "slave": the lesser orcs |
| Warlord of Blood | Black Serpent | chieftain of the Haradrim (the mod's monster here is Haradrim) |

Still Diablo's, as they are lore rather than bosses. Write a name or "keep":

| Name | Where it appears | Owner |
| --- | --- | --- |
| Prince Albrecht | 3 lines of dialogue (the King's kidnapped son) | |
| Mephisto, Baal (Prime Evils) | lore dialogue | |
| Horadrim | lore dialogue (11 lines) | |
| "Lord of Terror" (Morgoth's title) | 12 lines | |
| Soulstone | lore dialogue | |
| Tristram (the village) | dialogue (14 lines); town warps already Middle-earth | |
| "armories of Hell", "Hell" | lore dialogue, level names | |

Voice acting still says the vanilla names; only text changes.

**Owner:**

## Item description lines

34 base items show the fork's extra line about their built-in effects, e.g.
Heavy Crossbow "Grants Haste & Harmony" (Haste = fastest attack, Speed =
faster, Swiftness = fast; Harmony = fastest hit recovery). The fork showed the
line only while the item was held on the cursor; here it is in the item's
normal description (hover in inventory, shops, floor).

To try: hover a Heavy Crossbow, a War Axe or a Short Staff.

**Owner:**

## Etherealize

Scroll of Etherealize (from the fork) now works: for 8 game ticks per
character level (plus 1/8 per spell level) monster melee attacks and arrows
miss you, and a shield icon shows on your hero. It ends early on death and
when you change level. Recasting renews it.

To try: buy or find a Scroll of Etherealize, read it in a fight.

**Owner:**
