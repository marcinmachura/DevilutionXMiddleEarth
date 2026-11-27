# Middle-earth migration handoff

**Since 2026-11-27 the work lives in `/home/mmachura/src/DevilutionXMiddleEarth`**,
the owner's fork on GitHub (github.com/marcinmachura/DevilutionXMiddleEarth),
branch `middleearth`. The older `/home/mmachura/src/devilutionx` checkout is
no longer used. Builds stay next to the repository in `/home/mmachura/src`.

Status as of 2026-11-26: **the port worktree was lost.** The directories
`devilutionx-middleearth-port` and `devilutionx-middleearth-build` and the
Copilot session snapshots referenced below no longer exist, and the work in them
was never committed. Work now continues on branch `middleearth` in
`/home/mmachura/src/devilutionx`, with an out-of-tree build in
`/home/mmachura/src/build-middleearth`. Commit after every checklist item.
Sections below describe the lost state and are kept for its findings.

### 2026-11-27 — porting done, next is playing it

All of "still to port" in progres.md is done: mod rules file
(`txtdata/mod_rules.tsv`: multiplayer only, Diablo only, full bow speed),
the fork's boss names in text, item description lines, Thunder damage text,
Escape's cast3 sound, and a working Etherealize. Owner decisions are recorded
in progres.md; features the owner judges by playing are in
[field-tests.md](field-tests.md). Open next: in-game checks (progres.md
section 5), a mod-aware multiplayer join check, and packing the mod (needed
for multiplayer outside debug builds).

### Paused 2026-11-26 — where to resume

The mod content is ported and loads; it has only been smoke-tested to the
main menu, not played. Done (see `git log master..middleearth` and the notes
under each item in [progres.md](progres.md)):

- Save namespace (`.mesv`, safe with a missing/broken manifest), mod skeleton.
- All monsters and unique monsters, items, affixes, unique items, cursor sheet
  and floor graphics, class stats, spells (Thunder, Escape), dialogue and
  sound changes, object graphics, Tristram layout, Morgoth not ending the game.
- Middle-earth NPC and class names, also in dialogue/quest/item text (owner's
  request, beyond the fork). Boss names: see the 2026-11-27 note above.
- Engine additions are all optional data columns/files/flags, empty or unused
  in vanilla tables; vanilla behavior is checked in `middleearth_test`.

How to work on it:

- Regenerate all mod tables from the fork:
  `tools/middleearth/regenerate.sh ../DevilutionX-MiddleEarthMod`
  (reproducible; see `tools/middleearth/README.md`).
- `smpq` (system package) packs the mod into `mods/middleearth.mpq`.
- `./middleearth.sh release` (repository root) builds `../middleearth.tar.gz`,
  a copy-and-play package for another Linux PC (see progres.md section 7).
- Quick build/run for the owner: `./middleearth.sh build|run` (repository
  root; builds go to `../build-middleearth*`; refuses to run if the repository
  has in-source build files). `diabdat.mpq` sits in the repository root,
  ignored by git.
- Build: `cmake --build /home/mmachura/src/build-middleearth --target middleearth_test devilutionx -j 4`
  (Debug + ASan; `diabdat.mpq` is symlinked into the build dir for tests).
  Never run cmake inside the repository: an in-source build on 2026-11-26 deleted
  tracked assets and had to be cleaned up.
- Run with the mod in a separate test folder (does not touch real saves):
  `ASAN_OPTIONS=detect_leaks=0 ./devilutionx --diablo --save-dir /home/mmachura/src/me-testrun/save --config-dir /home/mmachura/src/me-testrun/config`
  from the build dir. `me-testrun/save/mods/middleearth` links to the built mod.

Open decisions for the owner and remaining work are listed in
[progres.md](progres.md) (rewritten 2026-11-26 as a shorter checklist by game
area; the old numbered items are in git history). Next: in-game testing.

Side effect to keep in mind: builds without `smpq` ship Hellfire as a loose
`mods/hf/` folder, which used to save as `.sv`; it now uses `.hsv` like
release builds.

Previous status (2026-11-25): **the mod is not playable or ready to activate**.
This handoff records where the work is and how to resume it. See
[migration.md](migration.md) for the plan and detailed ledger, and
[progres.md](progres.md) for the dependency-ordered checklist. Keep the
checklist current as work proceeds.

## Guiding decisions

- Current DevilutionX is authoritative for implementation and engine
  behavior. Middle-earth is the source for mod assets, plot, characters,
  item and monster statistics, and other content. Prefer current mechanisms;
  add minimal gated engine support only where needed to express mod content.
  Earlier port changes still need this audit.
- Do not literally rebase or copy the fork wholesale: its merges, upstream
  squash, and older APIs would also replay obsolete upstream behavior.
- Use a new isolated save namespace; do not automatically import or overwrite
  vanilla or old Middle-earth saves. Legacy compatibility is unproven.
- Do not copy `diabdat.mpq`. Both installations already have the game data.
  The original game archive is an external prerequisite, not a deliverable.
- The fork historically supported Diablo multiplayer only, with loopback for
  solo play. Treat these as historical constraints to reassess, not automatic
  requirements for the modern engine.

## Locations and revisions

| Purpose | Location |
| --- | --- |
| Plan and checklist | [devilutionx/](./) |
| Active port worktree | [devilutionx-middleearth-port/](../devilutionx-middleearth-port/) |
| Port staging and converter documentation | [migration/middleearth/](../devilutionx-middleearth-port/migration/middleearth/) |
| Out-of-tree port build | [devilutionx-middleearth-build/](../devilutionx-middleearth-build/) |
| Original Middle-earth fork | [DevilutionX-MiddleEarthMod/](../DevilutionX-MiddleEarthMod/) |

The port worktree is on branch `migration/middleearth`, based on target
`e1c377775a206274f73b5f01c84a967d06e74d54`; the pinned fork is
`aac82a9c183203c1eb5dbb337f4fe281e30bb9a4`, and their common ancestor is
`30a9595020ef627c006d412e751aa80615fd9993`. The port contains extensive
**uncommitted and untracked work**, including the staged data and scripts.
Preserve it. The original checkouts are also dirty; inspect before editing and
do not reset, clean, or overwrite unrelated files.

Clean reference snapshots and an unpacked test build exist under
`/home/mmachura/.copilot/session-state/f806aa0e-0dc6-406f-8d8c-2bf6ccffd648/files/`.
Session storage may not be retained indefinitely. The pinned revisions above
allow clean reference worktrees to be recreated if needed. The ignored old
fork `devilutionx.mpq` has unresolved provenance; do not assume it is a
valid or complete source of mod assets.

## Current state

The staging directory is deliberately outside discoverable mods. Its
[README](../devilutionx-middleearth-port/migration/middleearth/README.md)
describes the converters, reference tables, verification, limitations, and
regeneration order. Staged data includes 138 base monsters, 97 fork uniques
mapped into 100 engine slots, 156 base items mapped to modern Diablo
serialization slots, class and spell tables, dialogue, town data, and 51
custom art/audio resources. Reference and candidate tables are **not** proof
of working gameplay. Asset ownership and redistribution permissions remain
unverified.

All 24 fork quest records and all 50 character experience thresholds match
the current tables, so no overrides were needed for those data. Fork-specific
health scaling, weighted drops, gold limits, and AI-based Stone Curse
exclusions were removed during the content-first audit. Thunder and Escape
use current-engine casting resource consumption.

Key unresolved integration issues:

- The staged item table is inactive: quest item slot collisions, `NOHEALMON`
  powers, item generation, and multiplayer/save behavior need resolution.
  A no-heal implementation would need melee, ranged attacks, healing paths,
  synchronization, and save/rejoin coverage.
- Staged spell, monster, world, audio, and art content still needs activation
  and gameplay, resource lookup, and presentation validation. The unique
  monster reference table is not the engine's active table.
- Multiplayer compatibility is not enforced by the existing
  `SatisfiesRequiredIdentifier` helper: it has no production call site, and
  `GetGameId` uses branding rather than the content hash. Do not assume
  different packed mod versions are rejected.

## Save safety

The staged [manifest](../devilutionx-middleearth-port/migration/middleearth/assets/manifest.ini)
declares `saveExtension=middleearthsv` and `requireSaveExtension=1`.
[assets.cpp](../devilutionx-middleearth-port/Source/engine/assets.cpp) and
[mod_identity.cpp](../devilutionx-middleearth-port/Source/mods/mod_identity.cpp)
record save metadata for loose and packed mods and reject conflicting selected
extensions. In `UNPACKED_MPQS` builds, the manifest must come from the
directory actually selected by `LoadMPQ`, whose search order differs from
the menu manifest lookup.

**Activation is unsafe until missing, empty, unreadable, or malformed
Middle-earth manifests fail safely:** the current loader can otherwise fall
back to a shared namespace. (Since fixed in `1218dae1f`; the save/reload round trip is
still in the in-game checks.) The guard does not establish
multiplayer identity or compatibility. Source inspection also found that the
old fork stores item indices without the modern Diablo/spawn remapping and
uses a now-reserved player field for Etherealize. No representative legacy
save fixtures were found in the fork checkout or a shallow session search;
do not infer compatibility from similar layouts or matching stash versions.

## Latest verification and resumption

After rebuilding the packed test targets, 24 `ModAssets` and `ModIdentity`
tests passed, and `Writehero.SaveNamespacesKeepHeroesSeparate` passed three
times with the existing game archive available through a temporary symlink.
Five `ModAssets` tests also passed in the separate `UNPACKED_MPQS` build,
including loaded-directory manifest precedence. These hero tests use
current-engine data, not the inactive Middle-earth tables; they do not prove
active-mod, legacy, or multiplayer compatibility. `git diff --check` was
clean for the port. The temporary archive symlink was removed.

Useful focused commands for the existing packed build:

```sh
cmake --build /home/mmachura/src/devilutionx-middleearth-build \
  --target assets_test mod_identity_test writehero_test -j 4
ctest --test-dir /home/mmachura/src/devilutionx-middleearth-build \
  --output-on-failure -R '^(ModIdentity\.|ModAssets\.)'
```

Hero round-trip testing needs access to the existing game archive and an
isolated test save location. Never replace an existing file or touch real saves.
The unpacked build above uses local dependency-source overrides and may need
reconfiguration if session files disappear.

Resume by inspecting the current worktree and checklist, then make the
required manifest/activation failure path safe before enabling content.
Continue the content-first engine audit, reconcile item and spell data,
establish multiplayer mismatch rejection, and finish packaging and gameplay,
save/rejoin, two-peer, platform, and vanilla/Hellfire regression testing.
Do not mark the migration complete while the mod is inactive or checklist
items remain.
