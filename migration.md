# Middle-earth migration plan

## Goal and starting point

Bring the Middle-earth mod's assets, plot, data, characters, and item and
monster statistics onto current DevilutionX. DevilutionX is authoritative for
the implementation and game engine behavior; the fork is a source of mod
content, not a requirement to reproduce its internal implementation.
Implementation has begun in the isolated worktree described below.
See [progres.md](progres.md) for the detailed completion checklist.

Local revisions inspected:

- Target DevilutionX: `e1c377775a206274f73b5f01c84a967d06e74d54`
  (2026-11-22).
- Middle-earth content reference:
  `aac82a9c183203c1eb5dbb337f4fe281e30bb9a4` (2023-04-05).
- Most recent common ancestor:
  `30a9595020ef627c006d412e751aa80615fd9993` (2022-02-04).
- The tips have 3,613 and 112 reachable commits respectively after that
  ancestor. These are history counts, not counts of mod features: the fork
  includes merges and upstream-derived changes.

The fork's README says it is Diablo-only and multiplayer-only, including
loopback for solo play; single-player and Hellfire were not supported in the
fork. Treat those as historical constraints to assess against the modern
engine, not as a reason to copy its implementation. Its `CHANGES.md`,
`DataMiddleEarth.txt`, final source, and history help identify mod content
and data; they do not override current DevilutionX mechanics.

**Recommended approach:** use current DevilutionX as the base, port in small
feature groups, and use its `mods/` data/archive system where it can express
the content. Use existing engine mechanisms first. Add narrowly gated engine
support only when needed to represent a distinctive mod asset, story element,
character, item, or data value, not to reproduce fork algorithms. A
literal `git rebase` or wholesale directory copy would replay obsolete upstream
changes, overwrite later fixes, and encounter major data/API refactors.

## 1. Prepare a safe, reproducible baseline

1. Record both revisions above and recheck both worktrees before starting.
   Both are currently dirty: the target has tracked asset deletions and many
   generated/untracked build files; the fork has a modified
   `3rdParty/PKWare/Makefile` and generated/untracked files. Do not clean,
   reset, overwrite, or silently include any of them. Determine whether any
   non-generated local changes are intended inputs before proceeding.
2. Create a separate branch and clean worktree for the port at the pinned
   target revision, with a separate out-of-tree build directory. Keep the
   original repositories and existing builds untouched. Preserve a second
   isolated build of the pinned fork as a content reference.
3. Inventory the fork history and final diff, distinguishing mod changes from
   fork-era upstream updates, formatting, reverted experiments, and fixes
   already in the current engine. Useful starting commands:

   ```sh
   git -C /home/mmachura/src/DevilutionX-MiddleEarthMod \
     log --first-parent --reverse --oneline \
     30a9595020ef627c006d412e751aa80615fd9993..aac82a9c183203c1eb5dbb337f4fe281e30bb9a4
   git -C /home/mmachura/src/DevilutionX-MiddleEarthMod \
     diff --stat 30a9595020ef627c006d412e751aa80615fd9993 \
     aac82a9c183203c1eb5dbb337f4fe281e30bb9a4
   ```

   Use `git show`, per-file history, and merge parent comparisons to make a
   content ledger: old location/commit, mod content or data, current-engine
   representation, dependencies, tests, and port status. Inspect non-first-parent
   commits and merge resolutions as well; the command above is only an index.
   `git cherry` can identify patch equivalents, but is not proof of semantic
   equivalence. Exclude old experimental binary/disassembly dumps from the
   deliverable.
4. Build and run the reference and an unmodified current baseline. Record
   toolchain, configure flags, test results, runtime options, and any existing
   failures. Use separate disposable save/config directories and copies of
   test saves. Do not copy `diabdat.mpq`: both installations already use the
   same game data.

**Exit:** a clean port workspace, reproducible baseline, and categorized
feature ledger; no existing user data changed.

## 2. Content, assets, and identity

1. Translate the fork's final hard-coded item, prefix/suffix, unique item,
   monster, unique monster, spell, missile, sound, text, object, and town
   tables into the current `assets/txtdata/` schemas and mod overrides under
   a dedicated `mods/middleearth/` tree, where supported. Compare field by
   field, including IDs/order, flags, level ranges, difficulty scaling,
   animations and resources. Prefer current-engine processing and make any
   necessary content-specific extension narrowly gated.
   Current `mods/hf/` and `CMake/Mods.cmake` are examples, not proof that
   every table or behavior is overridable.
2. Audit the 182 tracked files under the fork's
   `Packaging/resources/assets/`: separate actual custom art/audio from
   inherited DevilutionX assets. The fork also has an untracked `assets/`
   directory and an ignored `devilutionx.mpq`; these may be generated or
   stale, so compare provenance and contents before treating either as
   authoritative. Historical `ME Mod assets.zip` was later deleted; use
   history to identify any missing content, not as an automatic replacement
   for the final tree.
3. Map each required resource path, case, format, dimensions, palette and
   lookup priority to the current loader; convert legacy formats only where
   required and test both loose development assets and the packaged archive.
   Retain modern core `devilutionx.mpq` rather than replacing it with the old
   fork's archive. Check ownership, licensing and redistribution permissions
   for custom assets before packaging; document any external prerequisites.
4. Add a mod manifest and packaging based on the current system, with a
   distinct identity/save extension and mod-appropriate attribution. Verify
   actual loading and precedence rather than relying on manifest metadata
   alone. Decide whether a dedicated branded executable is necessary only
   after testing the mod system's limits; keep vanilla behavior unchanged
   when Middle-earth is inactive.

**Exit:** a loadable mod package with a complete resource inventory and
field-level comparisons against the reference.

## 3. Integrate mod content using current engine mechanisms

1. Establish mod activation, isolated saves, and supported modes using the
   current mod system. Avoid imposing obsolete fork restrictions unless they
   are necessary for the content to work.
2. Translate monsters, characters, items, spells, world and story data into
   current schemas, preserving their mod-specific identities and statistics.
3. Use current DevilutionX combat, regeneration, progression, spawn, input,
   networking, and save implementations. Do not port fork formulas or fixes
   simply to match their historical behavior.
4. Where a distinctive item power, spell, story event, or resource cannot be
   represented, implement only the minimum gated support needed for that
   content, using current engine APIs.
5. Audit the existing port changes against this policy before activation.
   Preserve useful content work; remove or replace fork-specific engine
   behavior that is not needed to represent the mod.

Test content and integration, including vanilla regressions, save isolation,
and matching peers. Differences from the old fork's algorithms are acceptable.

## 4. Saves and migration policy

The fork uses a separate `Diablo/MiddleEarth` preference path and removed
item-ID remapping in `840c0b52`; modern save formats and item definitions may
have changed. A different extension or manifest identity prevents accidental
collisions but does **not** make old saves compatible.

Source inspection of the pinned fork shows that hero archives use
`single_`, `multi_`, `spawn_`, or `share_` names and `.sv` or `.hsv`
extensions; stash archives use `stash` or `stash_spawn` with separate
`spstashitems` and `mpstashitems` entries. The fork's packed items store
their fork item index directly, whereas the current engine applies Diablo and
spawn index remapping when packing and unpacking. Items are reconstructed
from their index, creation information and seed, so a similar binary layout
does not establish that their content or powers survive a load. The fork
also stores Etherealize in a player-pack field now reserved by the engine.
Both source versions declare stash version 0, but that alone does not establish
item or stash compatibility. No representative legacy save fixtures were
found in the fork checkout or the session's shallow fixture search; actual
legacy files, their item mappings and round trips remain unverified.

The staged save-extension guard depends on successfully reading the mod
manifest. A missing, empty, unreadable or malformed manifest can currently
fall back to a shared namespace. Activation must fail safely when the
Middle-earth manifest or its required extension is unavailable; the current
staging must not be activated until that behavior and packaging are verified.

1. Inspect actual legacy hero, item, stash and multiplayer save formats and
   representative backed-up fixtures; map item IDs, powers, spells, class,
   inventory and stash explicitly. Verify both loading and subsequent
   save/reload.
2. Default to a new isolated save namespace. Do not automatically import
   or overwrite existing vanilla or Middle-earth saves. If conversion can be
   proven correct, implement an explicit, reversible import into a new
   destination with validation and clear errors. Otherwise document legacy
   saves as unsupported and keep the original version usable.
3. Test that vanilla saves are untouched, incompatible mod versions are
   rejected, and any declared manifest compatibility is backed by tested
   save compatibility, not just matching names.

## 5. Verification and release gates

- Configure a fresh network-enabled build with `BUILD_TESTING=ON`, using the
  target's documented prerequisites. Build and run targeted tests for each
  group, then the full applicable CTest suite. Example after configuring an
  isolated build directory: `cmake --build <build-dir>` followed by
  `ctest --test-dir <build-dir> --output-on-failure`. Record failures against
  the clean target baseline; do not hide new failures.
- Add data-integrity checks covering every ported row/ID and resource
  reference, plus deterministic gameplay assertions at Normal, Nightmare and
  Hell. Exercise unique spawns, drop eligibility, boss events, item powers,
  spells, XP sharing and save round trips, including boundary values.
- Manually compare mod content and presentation for character creation, loopback,
  levels 1 and 16, towns, difficulty transitions, inventories/stash, sound,
  art, and input. Run a two-peer TCP multiplayer session covering
  synchronization, save/rejoin and mismatched-mod rejection; test ZeroTier
  where available. Confirm that disabling the mod preserves normal
  Diablo/Hellfire selection and behavior.
- Build and smoke-test the packed distribution, including startup from a
  clean directory with the existing game data available, mod discovery,
  archive precedence and missing-asset errors. Check Linux case sensitivity.
  Validate Android and other supported release targets with their existing
  toolchains/CI; report unavailable platforms explicitly rather than claiming
  they passed.
- Update installation, supported modes, compatibility, credits/asset
  prerequisites, save migration policy and release notes. Do not ship until
  the feature ledger is reconciled, tests pass or baseline exceptions are
  documented, and remaining behavior differences are explicitly accepted.

## Open decisions before implementation

- The user selected a fresh isolated save namespace, without automatic legacy
  import.
- The user selected the existing mod system, prioritizing Linux rather than a
  separately branded executable.
- Resolve any discrepancy between final fork behavior, historical commits,
  and original-mod data with the project owner; keep a list of decisions and
  unresolved gaps in the feature ledger.

## Implementation workspace

The port is being developed on branch `migration/middleearth` in the separate
worktree `/home/mmachura/src/devilutionx-middleearth-port`, with an isolated
build in `/home/mmachura/src/devilutionx-middleearth-build`. The original
checkouts and their existing changes must remain untouched. Early test
fixtures are not a playable or packaged mod.

### Local inputs and history inventory

The pinned tracked fork is the working source of truth, **not** a confirmed
decision that all local assets are disposable. The fork's only tracked local
change is a CMake-generated `3rdParty/PKWare/Makefile`. Its untracked `assets/`
contains 176 files identical to tracked `Packaging/resources/assets/` and 19
generated translation `.gmo` files; the untracked `middleearthmod` is an ELF
build output. The ignored `devilutionx.mpq` has unknown provenance and
contents: it is excluded from authoritative inputs until the separate resource
audit establishes what it contains. The historical zip is likewise evidence
to investigate, not an automatic input. The original worktrees were not
cleaned or modified.

The fork's ancestor-to-tip diff comprises 412 paths: 219 under `Source/`,
100 under `Packaging/`, 20 translations, 18 Android, 14 CMake modules,
13 GitHub files, seven third-party, seven tests, and 14 other paths. It
contains 48,110 insertions and 30,167 deletions, including generated/dump
material. The history has 112 reachable commits and eight merges. In
`git log --merges --remerge-diff`, seven merges have no retained resolution
diff; `e2ac2d83` resolves deletion of `ME Mod assets.zip`. Non-first-parent
changes include Etherealize (`cce7d58a`, `04bc1978`, `a9df9c75`), restoration
of Diablo fire/lightning arrow handling (`9749cbdf`), arrow holiness
(`d75b0f33`), class restrictions/Android (`25d69eaa`, `b3d9cd81`,
`1934e9a4`), and Linux asset case fixes (`ab4b06d3`); the other
non-first-parent commits update the README. Merge parent histories must
therefore be inspected, not just first-parent commits.

In particular, `d0fc902c` is a single-parent upstream 1.4 integration
touching 342 paths, not a pure mod feature or a merge whose parent can be
excluded. `b93e55a3` removes an earlier special Diablo HP setting, `6b021d6b`
reverts a project-name change, `840c0b52` removes item load/save remapping,
and `53f42bcb` restores Etherealize networking after an intermediate
disable. Do not replay those earlier states. Compare surviving changes with
the current engine as well as the fork tip; upstream-equivalent fixes should
not be reintroduced blindly. The full path-by-path semantic reconciliation
of the large mixed diff remains outstanding.

### Feature ledger (partial, fork-tip behavior)

This historical ledger describes fork differences, not a mandate to port
their implementations. Reclassify every entry and existing port change under
the content-first policy above before using it as an implementation task.
References below are relative to the pinned fork unless explicitly described
as target. Test requirements apply with the mod both enabled and disabled.
Data-table row-by-row reconciliation, complete target mapping, and reference
gameplay comparisons remain open.

| Area and fork reference | Final behavior or migration concern | Target/status and required validation |
| --- | --- | --- |
| Classes: `Source/player.cpp` `CreatePlayer`, `NextPlrLevel`; `fc340800` | Modified starting/max attributes and life/mana progression for Diablo classes. | Staged class tables preserve starting/max attributes, block bonuses and life/mana progression. Tests cover levels 1, 2 and 50 and stat gains; other class fields use current-engine defaults, with gameplay validation still open. |
| Restrictions: `Source/DiabloUI/{mainmenu,selhero}.cpp`, `Source/diablo.cpp`; `743ee8f2`, `25d69eaa`, `6d634699` | Diablo only; multiplayer only, including loopback; unsupported classes cannot be selected. | Target menu, startup and controller flows: not ported; test all entry paths and unchanged vanilla/Hellfire. |
| Monster tables/spawns: `Source/monstdat.cpp`, `Source/monster.cpp`; `50d5d971`, `774995e6`, `f657f179` | Changed monsters, availability and unique/level-16 placement. | All 138 base rows and 97 unique rows are staged and independently compared to the fork, with modern special-unique slots mapped and tested. Spawn rules and boundaries remain open. |
| Unique levels and HP: `Source/monstdat.cpp`, `Source/monster.cpp`; `29f7c017` | Unique levels explicitly specify all difficulties; normal/unique HP have different difficulty scaling. | Explicit `difficultyLevels` remains subject to audit. Fork-specific HP scaling has been removed; staged base HP uses current-engine difficulty scaling. |
| Life steal and Stone Curse: `Source/monster.cpp`, `Source/missiles.cpp`; `f646f7f9`, `c676c86f` | Flagged monster melee life steal; explicit immunity and AI-based targeting exclusion. | Preserve explicit monster immunity and life-steal data; remove the fork-specific AI targeting exclusion. Gameplay and multiplayer validation remain. |
| Regeneration and monster info: `Source/monster.cpp`; `ec8d3e44`, `b3d8db65`, `5e9a2f04` | Fork regeneration and information display differ. | Retain current-engine regeneration; integrate mod monster data into current displays. |
| Monster combat: `Source/monster.cpp` `MonsterAttackPlayer`, `Source/missiles.cpp`; `fc340800`, `f646f7f9` | Fork attack and block calculations differ. | Retain current-engine melee, ranged, block, and reflection calculations. |
| Experience: `Source/player.cpp` `AddPlrExperience`/`AddPlrMonstExper`, `Source/monster.cpp`; `94107f5a` | Fork experience sharing and caps differ. | Retain current-engine experience handling while transferring mod monster experience data. |
| Item content/equipment: `Source/itemdat.cpp`, `Source/items.cpp`, `Source/player.{h,cpp}`; `5b7995a7`, `fc340800`, `9a43522b` | Changed base/unique/affix data, inherent equipment powers, animations and graphics; `GetArmor` uses Dex/4 and item resistances clamp to `MAXRESIST` 85. | Target item TSV tables and `Source/{items,player}.cpp`: not ported; compare IDs/rows, calculations and graphics, and test cap interactions. |
| Drops/stores: `Source/items.cpp`, `Source/objects.cpp`; `fa6ee6a9`, `6bd332dc`, `35706707` | Item-generation changes include final quality-level eligibility fixes; premium item value threshold changed. | Fork-specific unique drop weighting and book eligibility were removed; use current-engine selection. Validate the migrated item data in current stores and drops. |
| Gold stacks: `Source/items.h`, `Source/{items,inv,player}.cpp` | The fork raises the base gold stack limit from 5,000 to 65,000. | The fork-specific override was removed; inventory and gold handling use current-engine limits. |
| Holiness and arrows: `Source/items.cpp`, `Source/player.cpp`, `Source/missiles.cpp`; `c676c86f`, `9749cbdf`, `d75b0f33` | Prevents monster healing, including ordinary, fire and lightning arrows; merged change restores Diablo rather than Hellfire arrow handling. | Target item powers, ranged attack and missile collision paths: not reconciled; test melee/each arrow and no-heal lifetime. |
| Spells: `Source/spelldat.cpp`, `Source/missiles.cpp`, `Source/panels/spell_book.cpp`; `fc340800`, `4f7cd34d` | Thunder appears in spellbook; Firewall duration, Fireball damage/explosion pattern and Chain Lightning targeting/scaling differ. Other spell data also changed. | Target spell tables, missile handlers and spellbook: not ported; compare each final spell and test damage, cost, duration, targeting and UI. |
| Etherealize: `Source/missiles.cpp`, `Source/msg.cpp`, `Source/{player,pack,loadsave}.cpp`; `53f42bcb` | Applies timed physical immunity and synchronizes its duration to peers. | Target spell, network and save paths: not ported; use current protocol/integrity mechanisms and test expiration, death and two-peer state. |
| Boss/world/UI: `Source/{monster,trigs,towners,objdat,objects}.cpp`, `Source/controls/`, `Source/effects.cpp`, `Source/textdat.cpp`; `6b80d909`, `85ed4dd3`, `f657f179`, `e7d73ddb`, `b9f57a88` | Diablo death no longer ends the game but its sound is restored; town placement, urn labels, controller spell slots, effects and speech change. | Thirteen changed speeches and 22 voice and effect mappings are staged; compare remaining world/UI changes and validate playback. |
| Save identity and protocol: `Source/utils/paths.cpp`, `Source/{pack,loadsave,msg}.cpp`; `648e4e83`, `840c0b52` | Fork uses `Diablo/MiddleEarth` preferences and removed legacy item remapping. | The staged manifest chooses `middleearthsv`, and save metadata now includes loose mods without assigning them a multiplayer identity. Focused tests verify loose and packed manifest loading, isolated hero and stash reads and hero deletion, and single- and multiplayer hero and stash write/reload. Hero round trips use current-engine content, not the inactive mod tables. The manifest requires its save extension and rejects conflicting mod ordering; full packed/unpacked distributions, active-mod saves and multiplayer identity mismatch rejection remain unverified. The current `SatisfiesRequiredIdentifier` helper has no production call site, and `GetGameId` uses branding rather than the content hash: do not assume mismatched packed versions are rejected. |
| Assets: `Packaging/resources/assets/`, `Source/init.cpp`; `0f8759b5` | Custom resources are packaged and loaded by the fork. | 51 fork-added resources staged and byte-checked outside the mod tree; five spider animations load; rights, archive provenance, rest of assets and packaging remain open. |

Do not distribute or activate the fixtures as a mod: most content, gameplay
rules, mode restrictions and save isolation are still missing.

### Clean reference baselines

Detached clean worktrees of the pinned fork and target and separate Ninja
builds are under this session's `files/baselines/` directory. CMake 4.5.0,
GNU C++ 16.2.1 and Ninja 1.13.2 were used. Both configurations use
`NONET=OFF`, `BUILD_ASSETS_MPQ=OFF`, `FETCHCONTENT_FULLY_DISCONNECTED=ON`
and existing local FetchContent source directories. The fork additionally
uses `BUILD_TESTING=OFF` and `CMAKE_POLICY_VERSION_MINIMUM=3.5`; the target
uses `BUILD_TESTING=ON`. The fork's existing dependency sources are under
`/home/mmachura/src/DevilutionX-MiddleEarthMod/_deps/`; the target's are under
`/home/mmachura/src/devilutionx-middleearth-build/_deps/`. CMake cache entries
in the respective build directories record the exact source overrides.
Configuration succeeded without downloading dependencies. The isolated fork
`cmake --build <fork-build> --target middleearthmod -j 2` succeeded, with
compiler warnings including old ZeroTier and fmt code. A headless startup
using `SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`,
`SDL_RENDER_DRIVER=software`, `-n --diablo --verbose`, and separate
`--data-dir`, `--save-dir`, `--config-dir`, `HOME`, and XDG directories
reached `mainmenu_restart_repintro` under GDB after loading the main menu.
The data directory contained only a symlink to the existing `diabdat.mpq`;
the build's tracked loose assets were used instead of the unknown archive.
Logs reported missing optional archives and keymapper names. This is a
startup smoke test, not a gameplay, visual, audio or multiplayer comparison.

The target `cmake --build <target-build> --target devilutionx missiles_test
player_test -j 2` also succeeded. GCC reported potential uninitialized
`curFormattedColor` in `Source/engine/render/text_render.cpp` and ignored
`nodiscard` results in `Source/dvlnet/{base,tcp_server}.cpp`; these are
baseline warnings, not changes introduced by the port. The same headless
startup procedure reached `mainmenu_restart_repintro` with its own disposable
config/save directories. The target logged missing optional fonts/Hellfire
archives; its loose build assets and existing game data were used.

The clean target's three `Missiles` tests and `Player.PM_DoGotHit` and
`Player.CreatePlayer` passed. The two player tests ran separately, and
`CreatePlayer` used a temporary symlink in the target build directory to the
existing game archive, so it did not skip for missing data. These focused
tests and menu startup are not a full-suite or gameplay validation.

The staged resources are the 44 tracked files under `monsters/`, `objects/`
and `sfx/`, six added UI images, and `data/inv/objcurs.cel`. They were
added by fork commit `0f8759b5`, match the pinned fork's clean tracked files,
and were checked against their source copies. They are staging inputs, not an
assertion that their owners permit redistribution. No `diabdat.mpq` was copied.

Verification so far: the isolated, network-enabled `player_test` target
builds, the Middle-earth class fixture test passes, and the existing player
creation and hit-recovery tests pass separately with the existing game data.
The three classes' starting and maximum stats were also compared directly with
the pinned fork source. The `monster_test` target builds and its life-steal
test passes for explicit and absent flags, invincibility, out-of-range attacks,
Skeleton King compatibility, and reflected damage in local loopback. Explicit
life steal now follows the current Skeleton King implementation and uses
damage after reflection. Reflection reduction occurs only on the local
player, so two-peer consistency still needs verification; this is not a
two-peer network test. Stone Curse tests cover base and unique data parsing, immunity,
fallback targeting, Hell resistance, acid immunity and Diablo's vanilla
exception. They check that the removed AI-threshold exclusion no longer
blocks targets; they do not exercise Stone Curse immunity through monster
initialization.
All 50 character experience thresholds match the pinned fork and the
current engine's `Experience.tsv`; no mod override is needed for them.
The 13 fork-modified speeches and 22 voice and effect mappings are staged in
current-engine tables. The tables regenerate byte-for-byte, and a focused test
loads representative entries and restores vanilla data. The 19 distinct WAV
paths have valid nonempty sample metadata in the supplied Diablo archive;
playback remains unverified.
Nine object graphic substitutions and the two urn labels are staged in the
modern object table, with a generic optional name override. The table
regenerates byte-for-byte and focused tests cover all substituted records and
vanilla restoration. CEL frame headers were checked; in-game rendering and
palettes remain unverified. Both staged urn CELs load with nonempty frames
in the current engine.
The three relocated town NPCs are staged in the modern towner table; the
table regenerates byte-for-byte and all ten towner-data tests passed in
three shuffled runs. The fork's four portal positions are staged in an
optional table consumed by the current town registry; tests check those
positions, vanilla restoration and invalid input, and all 38 town-registry
tests passed twice in shuffled order. In-game walkability, NPC interactions
and portal travel remain unverified.
All 24 fork quest records match the current quest table in all nine fields;
no quest-data override is needed. Quest interactions remain unverified.
Unique-level tests cover explicit
Normal/Nightmare/Hell values, zero, non-linear levels, and vanilla base and
unique calculations. Health-scaling tests initialize ordinary and unique
monsters using staged data across difficulties, Diablo/Hellfire and
single-/multiplayer, including fractional and minimum health. Five
monster tests and three missile tests passed previously; all seven current monster tests pass in
five shuffled orders. Earlier player regressions passed.
The full suite, gameplay comparison, and multiplayer validation remain
outstanding; the reference startup smoke is described above.

The fork excluded Stone Curse targets whose current AI is `AI_DIABLO` or
later, independently of explicit `IMMUNE_SC` statistics. That AI-based rule
was removed; staged explicit immunity values are retained and current-engine
targeting applies. The fork uses explicit Normal, Nightmare and Hell levels
for unique monsters rather than the current engine's derived levels. The
optional `difficultyLevels` unique-monster data column implements this, but
is populated in the staged fork-order reference table but needs spawn mapping
and gameplay validation. The fork-specific HP scaling override was removed;
the base and unique HP data use current-engine difficulty scaling and still
need validation in gameplay and multiplayer. After removal, all seven monster
tests passed and the base-monster verifier checked all 138 staged rows.

The preliminary Huge Spider and Skeleton King records use the original
monster IDs, converted dungeon-level bounds, and an explicit `NOLIFESTEAL`
for Skeleton King to suppress the current engine's vanilla special case.
Thirty-two translated fields per record were independently compared with the
fork, including paths, animation values, stats, flags and resistances, before
adding that opt-in flag.
In the normal MPQ-enabled build, all five staged Huge Spider and five Biclops CL2 animations
also load through the current engine and contain sufficient frames for all
eight directions. The unpacked-asset build and sound paths remain untested.
The unique Skeleton King fixture independently matches the fork's data,
including its 16/31/46 difficulty levels. The same fixture contains one
synthetic row for level-boundary testing.

The staging directory now contains 138 converted base rows, 97 converted
fork-order unique reference rows, and a 100-row unique table for current-engine
slots. The latter preserves the first ten special slots, inserts the current
engine's Hork Demon, Defiler and Na-Krul records, and shifts the remaining
fork records by three. Reserved records retain their current-engine fields and
use difficulty levels derived from the current engine's formula and the staged
base data; they do not imply Hellfire support. A focused test loads the staged
tables and checks every mapped field against the fork-order reference. These
tables are not yet a playable mod, and spawn behavior remains to be verified.
The conversion honors the fork's translation-enable flag; three non-null
translation paths are deliberately omitted because the fork disables them.
`verify_base_monsters.py` independently compares all 138 base rows against
the pinned fork and current slots, including availability, paths, AI, combat
values, animation data and resistances. It detects a deliberately altered
combat field. `verify_unique_monsters.py` independently compares every fork
unique field in both staged tables and checks the three reserved engine rows
and their derived difficulty levels. It rejects a deliberately altered unique
name. Remaining resource loading, spawning, gameplay health scaling, and other
monster mechanics remain open.

All 156 legacy base-item records are also staged in a reference TSV with their
original indices and all three drop-rate fields. Its extractor was run on both
the clean pinned snapshot and the fork checkout with identical output.
The current engine reserves item slots absent from the fork's rearranged
table and filters availability by index, so the fork-order reference cannot
be activated directly. Fork-only cursor names and effects, including
no-healing weapons, must also be reconciled.
All 156 base records now also have a fork-order candidate in current table
format. Scalar fields, numeric cursor IDs and inherent effects were checked
against the fork; class, equipment, item type, unique base, misc and positional
spell identities were independently compared. Regeneration is byte-for-byte
reproducible and two records load and create in an engine test. All unique
candidates reference a base category, and 34 new categories fit the engine's
ID limit. Two rows retain the unsupported no-heal flag. The candidate does not
remap positional IDs, availability, multiplayer or saves and is not active.
`map_base_items.py` also stages a 168-slot candidate using the engine's Diablo
save and packed-player index conversion; all 156 records retain their fields, and the
12 non-fork placeholders cannot drop. Tests check every index against the
engine's actual conversion in both directions. The fork's books at 109-112 map
to the engine's book slots 114-117, and the fork's Sorcerer staff at 5 maps
to the engine's Diablo staff slot. A per-row `diabloAvailable` override enables
the fork records otherwise filtered by modern slot restrictions, while leaving
vanilla defaults, Hellfire, and spawn restrictions intact. Six focused item
tests passed in three shuffled runs.
The previously added 65,000-gold stack override was removed under the
content-first policy. Gold generation, inventory validation, and Auric
handling use current-engine limits. Full save/reload and two-peer validation
remain open.

The mapped candidate is not active: no-heal powers, quest uses of repurposed
slots 32 and 33, complete item-generation behavior, full save/reload and real
multiplayer compatibility remain unresolved. Ordinary item messages use modern slot IDs
directly. The index round-trip alone does
not establish old-save compatibility.

The item staging area also contains 83 converted prefixes, 95 converted
suffixes as a reference, and all 89 unique items with their six ordered power
slots. The latter two are not active tables: the fork uses `NOHEALMON`
and `INVCURS` powers that the current item-data parser does not support
directly.
An additional candidate table translates all 89 unique records in fork order,
moving 22 final `INVCURS` powers into the engine's existing cursor field.
Their parameter ranges do not consume random numbers in the fork. The fields
were compared with the reference and one converted item was generated in a
focused test. Five rows still use unsupported `NOHEALMON`, and base-ID and
hardcoded unique-slot reconciliation remain open.
The `INFRAVISION` power is supported and tested for identified, usable equipment,
independently of spell-based infravision. Each reference was regenerated
identically from the pinned
snapshot and fork checkout. The prefix table loads in a focused test. The
fork's separate unique-monster drop weights remain in the reference table,
but the fork-specific weighted selector, cap and book rule were removed in
favor of current-engine selection. Item power semantics and ID
mapping remain open.
After both drop-selection and gold-limit removals, all 12 item tests passed;
all 156 mapped item rows were checked against their candidates.

All 37 fork spell records and their three missile slots are staged as a
reproducible reference. The 36 non-null records have also been converted to
an engine-loadable positional table; all scalar fields were compared against
the reference. The engine supports three missiles, the larger Escape staff
cost, and lazy lookup of Escape's Cast3 sound in both Diablo and Hellfire
sound tables. The sound exists in the supplied game archive; playback remains
untested. Focused spell, sound and item tests pass in five shuffled runs.
The translated table is not active: ID-dependent behavior and gameplay
reconciliation for Thunder, Escape and other spells remain open. The opt-in
`MiddleEarthThunder` flag now selects the fork's spellbook position, icon and
damage description. Fork-specific Thunder and Escape resource-consumption
algorithms were removed: both now use current-engine casting rules and their
own configured costs. Focused tests cover mana, scrolls, staff charges, a
blocked teleport with a surviving portal, ordinary Phasing, remote-player
casting and vanilla data. The complete 11-test missile suite passes in three
shuffled runs. Real two-peer synchronization and other Escape gameplay remain
unverified.

The staged replacement item cursor CEL has 267 frames, versus 179 in the
supplied original game archive. A reproducible extractor validates every fork
width and height against the encoded frames. It infers 56-pixel widths for
two zero-width fork entries, whose actual frames are 56 by 84 pixels. The
current engine loads all 267 staged frames in focused tests; the fork's item
cursor-to-drop-animation mapping is also staged as an optional 256-entry
override, with tests for loading, reset to the built-in mapping and rejection
of an incomplete file. Its values match the pinned fork. All 35 referenced
Diablo animation CELs exist in the supplied archive with sufficient frames.
The fork uses 10 frames for the rock animation where the current engine uses
20. The port retains 20: the current pedestal animation uses frames 10-19,
and reducing its frame count would cause it to reset to the floor frames.
A focused test checks elevated frame advancement. Its three differing sign
and blood stone sound paths are staged and tested, with WAV headers checked in the
supplied archive. Sound playback and packed-asset handling remain open.

The historical asset ZIP contains the same 51 tracked resources byte-for-byte.
The 31 staged WAV files have valid headers and nonempty sample metadata; engine
playback remains untested. The ignored fork MPQ's listfile names 139 entries,
mostly current core/Hellfire resources and none of the obvious staged custom
paths; its provenance and possible unlisted entries remain unresolved.
