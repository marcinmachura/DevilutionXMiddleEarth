# Middle-earth migration progress

This checklist tracks [migration.md](migration.md). The port is not yet a playable mod.
DevilutionX is authoritative for implementation; Middle-earth supplies mod
assets, story, data, characters, and statistics. Previously completed engine
changes are historical work and must pass the content-first audit in #3.
Unchecked items are in prerequisite order; `after` lists unfinished prerequisites.
Items without a dependency can proceed independently, and completed prerequisites
are listed at the end. Numbers identify checklist items in this version.

## Remaining

1. [ ] **Baseline and inventory:** Determine whether the fork's existing non-generated local changes are intended inputs.
2. [ ] **Baseline and inventory:** Complete the fork history and final-diff inventory, including merge resolutions and reverted changes. **After:** #1.
3. [ ] **Baseline and inventory:** Reclassify the ledger and audit existing port changes against the content-first policy; keep only engine extensions needed to represent mod content. **After:** #2.
4. [ ] **Content and assets:** Finish auditing all fork resources and historical archives for provenance and completeness. **After:** #1.
   - 50 of the fork's 51 added files are now in `mods/middleearth/` (monster art/sound, object CELs, item sounds, menu PCX), byte for byte from `0f8759b5`. `data/inv/objcurs.cel` waits for the item tables (267 vs 179 frames). The fork's untracked `devilutionx.mpq` is still unexamined.
5. [ ] **Content and assets:** Verify asset ownership, licensing, redistribution permissions, and external prerequisites. **After:** #4.
   - Not started. The copied art/sound came from the fork repo; who owns it and whether it may be redistributed is unknown.
6. [ ] **Content and assets:** Check remaining resource paths, case, formats, dimensions, palettes, and lookup precedence. **After:** #4.
   - `middleearth_test` checks that every sprite, sound and palette file a spawnable monster needs exists (with diabdat.mpq symlinked into the build). Rendering and playback not checked.
7. [ ] **Items and combat:** Validate item animation rendering and sound playback before activating the cursor mapping. **After:** #6.
   - Cursor sheet (267 frames) and `objcurs-widths.txt` added; every item's cursor loads in `middleearth_test`. Floor animations: optional `txtdata/items/cursor_drop_animations.tsv` (61 fork changes). Rendering and sounds not checked in-game.
8. [ ] **Multiplayer and saves:** Inspect legacy hero, item, stash, and multiplayer save formats and backed-up fixtures (source comparison started; representative legacy fixtures not found).
9. [ ] **Multiplayer and saves:** Implement the chosen isolated save namespace without automatic import or overwrite; fail safely if the required Middle-earth manifest is missing or invalid.
   - Done in `1218dae1f` for normal (packed-asset) builds: loose mods always get at least `msv`, never `sv`; a missing, empty or malformed manifest is tested. `mods/middleearth/manifest.ini` declares `saveExtension=mesv`. Still open: `UNPACKED_MPQS` builds register no mods, and an active-mod hero save/reload round trip.
10. [ ] **Foundation and restrictions:** Implement mod activation and isolate settings and saves. **After:** #3, #9.
11. [ ] **Foundation and restrictions:** Determine supported modes from the migrated content and modern engine; enforce only necessary limitations, including loopback. **After:** #10.
12. [ ] **Foundation and restrictions:** Integrate the mod's character classes using current character selection, restricting unsupported classes only if necessary. **After:** #10, #11.
   - Class data done: Warrior/Rogue/Sorcerer `attributes.tsv` overrides (only base/max stats differ from vanilla; the fork's life/mana formulas are Diablo's and match the current parameters). Starting gear uses the same slots, which now hold Middle-earth items. Menu restrictions not addressed yet.
   - Class display names done: Dunadan, Noldo, Istar (mod `classdat.tsv`; art folders unchanged).
13. [ ] **Foundation and restrictions:** Cover desktop, controller, and menu paths while preserving vanilla and Hellfire behavior. **After:** #11, #12.
14. [ ] **Monsters and progression:** Map remaining monster resistance data to current-engine mechanics; retain current regeneration. **After:** #3.
15. [x] **Items and combat:** Represent the mod's holiness item power using current mechanisms or minimal content-specific support. **After:** #14.
   - Done: `NoHealOnMonsters` item effect and `NOHEALMON` affix power (power 54, as in Diablo). Melee hits and real arrows flag the monster; regeneration, Scavenger eating, Fallen and Gargoyle healing then stop, as in the fork. Data tested; the combat paths have no unit test yet, and the flag is set only on the hitting client (as in the fork).
16. [ ] **Monsters and progression:** Integrate monster information using current combat and experience mechanics.
17. [ ] **Items and combat:** Validate mod item and character statistics under current hit, block, armor, and resistance calculations. **After:** #16.
   - Open question for the owner: the fork lets Fast/Faster/Fastest Attack speed up bows (its crossbows carry those effects). Current DevilutionX applies only Fast Attack to bows, so those crossbow effects are partly ignored.
18. [ ] **Items and combat:** Port inherent equipment effects and item graphics. **After:** #7.
   - Item graphics done (see #7). The fork's `ItemPanelList` (extra description lines such as \"Grants Haste & Harmony\" for some base items) is not ported yet.
19. [x] **Items and combat:** Port base, unique, and affix data and powers. **After:** #15, #18.
   - Base items done. Affixes and unique items next.
   - Done: 83 prefixes, 95 suffixes, 89 unique items (`tools/middleearth/convert_affixes.py`). The fork's `IPL_INVCURS` became the unique `cursorGraphic` column (22 items); `IPL_INFRAVISION` is a new power. Unique items keep the engine's `UITEM_*` slots (e.g. the Optic Amulet reward is the Phial of Galadriel).
20. [x] **Content and assets:** Translate base items, prefixes, suffixes, and unique items. **After:** #19.
   - Base table done: `mods/middleearth/txtdata/items/itemdat.tsv` (fork row i -> slot `RemapItemIdxFromDiablo(i)`; 12 unused slots keep vanilla rows). Prefixes, suffixes, uniques open.
   - All four item tables are generated and loaded by the engine in `middleearth_test`.
21. [ ] **Items and combat:** Integrate mod item availability and drop data using current drop-generation rules. **After:** #20.
   - Decision (user, 2026-11-26): keep the fork's unique-monster-only drops. New optional `uniqueDropRate` column weights unique-monster and \"good item\" drops; new optional `diabloAvailable` column lets the mod use Hellfire-only slots in Diablo. Both empty in vanilla.
22. [ ] **Items and combat:** Integrate mod items into current stores and inventory. **After:** #20.
23. [ ] **Monsters and progression:** Integrate monster and unique-monster spawn data, including level 16 and boss content, with current spawning. **After:** #3.
   - Base table done (`mods/middleearth/txtdata/monsters/monstdat.tsv`, all 138 slots, generated by `tools/middleearth/{dump_monsters.cpp,convert_monsters.py}` from the fork's own compiled table). Spawn validation in-game and unique monsters still open.
   - Unique table done: `unique_monstdat.tsv`, 100 rows = fork's 10 special rows, Hellfire's 3 reserved rows unchanged, then the fork's 87 random uniques (`tools/middleearth/convert_uniques.py`).
24. [ ] **Content and assets:** Validate unique-monster spawn behavior before activating the translated unique table. **After:** #23.
   - Table loads and slots are tested; in-game spawning not yet checked.
25. [ ] **Monsters and progression:** Integrate mod-specific monster immunities through current data and validate them in gameplay. **After:** #10, #23.
   - Engine support added: opt-in `IMMUNE_STONECURSE` resistance blocks Stone Curse targeting; loaded and tested. Gameplay check open.
26. [ ] **Monsters and progression:** Integrate unique-monster level data and validate it under current difficulty rules. **After:** #10, #24.
   - Engine support added: optional `levelNormal/levelNightmare/levelHell` unique columns (empty in vanilla tables); tested for Middle-earth (16/31/46) and vanilla (8/23/38).
27. [ ] **Monsters and progression:** Integrate monster health data and validate current-engine difficulty scaling and multiplayer. **After:** #10, #23, #24.
28. [ ] **Spells, world, and presentation:** Port Thunder and its spellbook behavior. **After:** #3.
   - Thunder is data now: the fork's spell in the Rage slot (3 lightning missiles, icon 18), shown in the spellbook where Flame Wave was (optional `txtdata/spells/spellbook.tsv`), exactly as the fork's commit `4f7cd34d`. Open: its damage text in the spellbook (the fork shows 6 to (2 + level) x 3; the Rage slot shows none).
29. [ ] **Spells, world, and presentation:** Port Etherealize and its multiplayer synchronization. **After:** #3.
30. [ ] **Spells, world, and presentation:** Integrate remaining spell data using current missile and spell implementations, including Firewall, Fireball, and Chain Lightning. **After:** #3.
   - Spell table done (`convert_spells.py`): Escape, Teleport in town, Resurrect, Blood Star and other value changes; current missile code is used. Escape keeps the Phasing cast sound because `cast3.wav` is no longer in the sound table.
31. [ ] **Spells, world, and presentation:** Port spell hotkeys and controller behavior. **After:** #28, #29, #30.
32. [x] **Spells, world, and presentation:** Port town NPC and portal placement changes. **After:** #3.
   - Done: Adria, Gillian and Wirt moved via mod `towners.tsv`; town portal positions and the three town warp labels (\"To the Paths of the Dead\", \"To the Bowels of the Earth\", \"To the Pits of Angband\") via new optional `txtdata/towners/tristram.tsv`. Walkability and NPC interaction not checked in-game.
   - Galadriel (witch) stands at (43,66), west of the tavern, as in the fork; `GaladrielIsInTown` runs the real `InitTowners()` with the mod and checks she spawns there. Owner reported her missing in town: not reproduced in the test, still to confirm in-game.
   - NPC names done from the fork's towners.cpp (Celebrimbor of Eregion, Barliman Butterbur, Gandalf the Grey, Galadriel, Rosie Cotton, Gollum the Wicked, Herb-Master, Grima son of Galmod, Wounded Knight). Shop menu short names also use Middle-earth names (Celebrimbor, Barliman...), at the owner's request; the fork had kept the vanilla short names there.
33. [x] **Spells, world, and presentation:** Port object art and labels. **After:** #6.
   - Done: 9 object graphic swaps (book2->book1, bcase->bshelf, barrel->urn) and the \"Urn\" label via new optional objdat `name` column.
34. [x] **Spells, world, and presentation:** Port boss death and end-game behavior. **After:** #23.
   - Done: new opt-in `NO_GAME_END` monster flag on Morgoth (the `MT_DIABLO` slot). As in the fork (`6b80d909`), his death only plays the death sound: no level clear, camera pan, quest completion or ending. Not checked in-game; the flag behaviour itself has no unit test (DiabloDeath is internal).
35. [x] **Spells, world, and presentation:** Port sounds, text, and mod-specific presentation. **After:** #6.
   - Done: 13 changed speeches (only rows the fork changed vs the ancestor; upstream text fixes kept) and 22 sound path changes. All sound files exist in the game data; playback not checked.
   - At the owner's request (beyond the fork), dialogue, the quest log (\"Barliman's Sign\") and the \"Celebrimbor's Edge\" item use the Middle-earth NPC names (`tools/middleearth/rename_characters.py`). Boss names (Lazarus, Diablo, the Butcher) are unchanged because the surrounding lore is Diablo's. Voice audio still speaks the vanilla names.
36. [ ] **Content and assets:** Translate spells, missiles, sounds, text, objects, and town data. **After:** #28, #29, #30, #32, #33, #35.
37. [ ] **Content and assets:** Validate every translated field, difficulty rule, animation, and resource reference. **After:** #6, #20, #24, #25, #26, #27, #36.
38. [ ] **Multiplayer and saves:** Use current multiplayer protocol and mod identity/integrity checks without weakening mismatch protection. **After:** #10.
   - Known gap: `GetGameId()` only looks at packed mods, so a loose Middle-earth mod still advertises vanilla `DRTL` in the game list.
39. [ ] **Multiplayer and saves:** Reject unsupported old-fork/new-port combinations and verify matching mod versions. **After:** #38.
40. [ ] **Multiplayer and saves:** Document legacy saves as unsupported; do not import them under the selected policy. **After:** #8.
41. [ ] **Multiplayer and saves:** Map legacy item IDs, powers, spells, classes, inventory, and stash; verify load and save/reload for analysis only, without importing under the selected policy. **After:** #8, #20, #36.
42. [ ] **Monsters and progression:** Validate mod monster data across difficulty levels, boundaries, and multiplayer synchronization using current-engine rules. **After:** #23, #24, #25, #26, #27, #38.
43. [ ] **Spells, world, and presentation:** Test migrated spell, world, and presentation content and vanilla regressions. **After:** #31, #34, #36.
44. [ ] **Items and combat:** Verify shops, in-game drops, full save/reload and two-peer multiplayer with the active mod. **After:** #10, #21, #22, #38.
45. [ ] **Items and combat:** Test mod item content and vanilla regressions with current-engine mechanics. **After:** #17, #19, #20, #21, #22, #44.
46. [ ] **Multiplayer and saves:** Verify vanilla saves remain untouched and incompatible mod versions are rejected. **After:** #10, #39.
47. [ ] **Multiplayer and saves:** Validate any declared save compatibility with actual save round trips. **After:** #41, #46.
48. [ ] **Verification and release:** Run focused deterministic tests for each remaining feature and mod-disabled regressions. **After:** #13, #42, #43, #45.
49. [ ] **Verification and release:** Add integrity checks for every ported row, ID, and resource reference. **After:** #37.
50. [ ] **Verification and release:** Compare mod content and presentation with the reference; accept current-engine algorithm differences. **After:** #42, #43, #45, #48, #49.
51. [ ] **Verification and release:** Exercise character creation, loopback, levels 1 and 16, towns, difficulty transitions, inventories, stash, sound, art, and input. **After:** #11, #12, #13, #36, #44, #50.
52. [ ] **Verification and release:** Test two-peer TCP synchronization, save/rejoin, and mismatched-mod rejection; test ZeroTier where available. **After:** #39, #42, #44, #47, #50.
53. [ ] **Verification and release:** Confirm disabling the mod preserves normal Diablo and Hellfire behavior. **After:** #13, #43, #45, #48.
54. [ ] **Content and assets:** Create and test the mod manifest, identity, attribution, and packaging. **After:** #5, #6, #9, #20, #36.
55. [ ] **Content and assets:** Validate loose and packaged assets, including unpacked builds and sounds. **After:** #54.
56. [ ] **Verification and release:** Build and smoke-test the packed distribution, discovery, precedence, and missing-asset errors on Linux. **After:** #55.
57. [ ] **Verification and release:** Validate Android and other supported release targets or explicitly report unavailable platforms. **After:** #56.
58. [ ] **Verification and release:** Run the full applicable test suite and distinguish baseline failures. **After:** #48, #49, #52, #53.
59. [ ] **Verification and release:** Update installation, supported modes, compatibility, credits, asset prerequisites, save policy, and release notes. **After:** #40, #54, #56, #57, #58.
60. [ ] **Verification and release:** Reconcile the ledger, test results, and remaining differences before release. **After:** #3, #50, #51, #52, #53, #56, #57, #58, #59.

## Lost work (2026-11-26) — must be redone

The port worktree `devilutionx-middleearth-port`, its build directory, and the
Copilot session snapshots no longer exist, and that work was never committed.
Everything below was completed once but **its files are gone**; the items are
kept as a record of what was learned and must be redone on branch
`middleearth` in this repository. Re-check an item (and move it up) only
after it is redone and committed.

## Previously completed, files lost; subject to audit #3

61. [ ] (lost) **Items and combat:** Audit the gold-stack override and restore current-engine limits.
62. [x] **Content and assets:** Compare class attributes and life/mana progression; use current-engine class calculations.
63. [x] **Baseline and inventory:** Record the target, fork, and common-ancestor revisions.
64. [ ] (lost) **Baseline and inventory:** Create the isolated `migration/middleearth` worktree and build directory.
65. [x] **Baseline and inventory:** Choose the existing mod system, Linux priority, and a new save namespace without automatic import.
66. [ ] (lost) **Baseline and inventory:** Classify local source/build outputs and record the tracked-fork input assumption and unresolved archive provenance.
67. [x] **Baseline and inventory:** Identify the upstream squash, merge-resolution history, and known reverted or superseded changes.
68. [ ] (lost) **Baseline and inventory:** Build and run the pinned fork as a reference (headless main-menu startup; gameplay comparison remains open).
69. [ ] (lost) **Baseline and inventory:** Build and run a clean current-engine baseline and record toolchain, options, and failures (headless main-menu smoke and focused tests).
70. [x] **Content and assets:** Stage and verify starting and maximum attributes for the three Diablo classes.
   - Redone as mod `attributes.tsv` overrides; tested in `middleearth_test`.
71. [x] **Content and assets:** Test initial class life/mana and one level of progression in the staged class data.
72. [ ] (lost) **Content and assets:** Translate and compare Huge Spider and base Skeleton King as isolated monster fixtures.
73. [x] **Content and assets:** Translate and compare the unique Skeleton King as an isolated fixture.
74. [x] **Content and assets:** Stage translated tables containing all 138 fork base monsters and 97 fork-order unique monsters; parse both in focused tests.
   - Redone: base table generated and loaded by the engine in `middleearth_test` (unique table still to redo).
75. [x] **Content and assets:** Independently compare all 138 staged base-monster records with the fork and current engine slots using a reproducible verifier.
   - Redone differently: values come from compiling the fork's own table, so no hand parsing; enum order verified identical.
76. [x] **Content and assets:** Stage and test a 100-row unique table with modern special slots and all 97 fork rows in their mapped order.
   - Redone with the converter above.
77. [x] **Content and assets:** Independently compare all 97 unique-monster fields and three reserved slots with the pinned fork and engine.
78. [x] **Content and assets:** Extract and check all 156 legacy base-item records in their original order as a reference table.
79. [x] **Content and assets:** Translate 156 base-item records to a reproducible fork-order candidate; independently compare converted fields and test two items.
80. [x] **Content and assets:** Stage all 156 base items in modern Diablo serialization slots and test every ID round trip.
   - Redone via `convert_items.py`.
81. [x] **Content and assets:** Add and test optional per-item Diablo availability overrides, preserving vanilla, Hellfire, and spawn behavior.
   - Redone as the `diabloAvailable` column.
82. [x] **Content and assets:** Stage 83 converted prefixes and reference tables for all 95 suffixes and 89 unique items.
83. [x] **Content and assets:** Convert all 89 fork-order unique records to a candidate table, mapping 22 cursor powers to the engine's cursor field; test one item.
84. [x] **Content and assets:** Extract and check all 37 fork spell records and their three missile slots as a reference table.
85. [x] **Content and assets:** Stage and load a 36-row translated spell table; compare scalar fields against the reference.
86. [x] **Content and assets:** Stage and byte-verify 51 fork-added art and audio files outside the discoverable mods directory.
   - Redone (50 files; objcurs.cel deferred).
87. [ ] (lost) **Content and assets:** Compare the historical asset ZIP with the 51 tracked resources byte-for-byte.
88. [x] **Content and assets:** Load the five staged Huge Spider and five Biclops CL2 animations and check frames in the MPQ-enabled build.
   - Partly redone: files are found by the engine for all spawnable monsters; frame decoding not re-checked.
89. [x] **Content and assets:** Reconcile the replacement item cursor widths and load all 267 frames in the MPQ-enabled build.
   - Redone; the two zero-width frames are 56 wide (same byte size as all 56x84 frames).
90. [x] **Content and assets:** Stage and test the 256-entry cursor-to-drop-animation mapping as an optional override; verify the 35 referenced CEL resources exist.
   - Redone as `cursor_drop_animations.tsv` (only changed cursors listed).
91. [ ] (lost) **Content and assets:** Compare the 35 fork drop-animation frame counts; retain and test the current engine's working pedestal animation.
92. [ ] (lost) **Content and assets:** Stage and test the fork's three differing item sound paths; check their WAV headers in the supplied archive.
93. [ ] (lost) **Content and assets:** Validate WAV headers and nonempty sample metadata for 31 staged audio files.
94. [x] **Monsters and progression:** Add and audit configurable monster melee life steal using current Skeleton King calculations; test vanilla compatibility.
   - Redone: opt-in `LIFESTEAL` monster flag; Skeleton King gets `NOLIFESTEAL` as in the fork. Data load tested; combat behavior not yet unit-tested.
95. [x] **Monsters and progression:** Add and test explicit data-driven Stone Curse immunity and fallback targeting.
   - Redone: `IMMUNE_STONECURSE` resistance.
96. [ ] (lost) **Monsters and progression:** Remove fork-specific AI-based Stone Curse exclusions while retaining explicit immunity data.
97. [x] **Monsters and progression:** Add and test opt-in difficulty-specific unique-monster levels, preserving vanilla calculations.
   - Redone as three optional columns instead of one `difficultyLevels` column.
98. [ ] (lost) **Monsters and progression:** Remove the fork-specific health-scaling override and use current-engine calculations for staged monster HP.
99. [ ] (lost) **Items and combat:** Remove fork-specific weighted unique-monster drops and book rules; retain the weights in reference data.
   - Reversed by user decision: unique-monster drop weights are kept (see #21).
100. [x] **Items and combat:** Add and test the infravision item power and equipment activation.
   - Redone: separate `_pItemInfraFlag`, recalculated with item values and not saved; spell infravision is unchanged.
101. [ ] (lost) **Items and combat:** Stage an opt-in Diablo stack limit and test inventory splitting, validation, and packed-item round trips; retain vanilla and Hellfire defaults. (Subsequently removed after audit #61.)
102. [x] **Spells, world, and presentation:** Support and test three missiles in spell data without changing existing two-missile tables.
103. [x] **Spells, world, and presentation:** Support Escape's cast sound and staff cost in data; test sound lookup for Diablo and Hellfire.
   - Redone in part: staff cost widened to 16 bits. The cast3 sound is not restored (see #30).
104. [ ] (lost) **Spells, world, and presentation:** Audit Escape resource consumption and restore current-engine casting rules; test successful and blocked teleports.
105. [x] **Spells, world, and presentation:** Retain Thunder spellbook presentation and restore current-engine resource consumption; test mana, scrolls, and staff charges.
   - Redone as data: name, missiles, icon and spellbook slot; casting uses current rules.
106. [ ] (lost) **Verification and release:** Configure an isolated network-enabled `BUILD_TESTING=ON` build.
107. [ ] (lost) **Verification and release:** Run focused monster, missile, and player regression tests for the changes so far.
108. [x] **Content and assets:** Compare all 50 character experience thresholds with the fork; retain the identical current-engine data.
109. [x] **Content and assets:** Stage 13 changed fork speeches and 22 voice/effect mappings; check referenced WAV metadata, representative entries, and vanilla restoration.
110. [x] **Content and assets:** Stage nine object graphic substitutions and urn labels; check table and urn CEL loading, frame headers, and vanilla restoration.
111. [x] **Content and assets:** Stage and test the three relocated town NPC positions, preserving vanilla data when disabled.
112. [x] **Content and assets:** Stage four Tristram portal positions and test current town-registry loading, invalid input, and vanilla restoration.
   - Redone as `tristram.tsv` (also carries the warp labels).
113. [ ] (lost) **Multiplayer and saves:** Stage a required distinct save extension; test conflicting mod rejection, loose and packed manifest loading, hero reads/deletion, and hero and stash write/reload with current-engine data.
114. [x] **Content and assets:** Compare all 24 fork quest records with the current quest table; no data override is needed.
