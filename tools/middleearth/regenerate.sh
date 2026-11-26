#!/usr/bin/env bash
# Regenerates mods/middleearth/txtdata tables from the Middle-earth fork.
# Usage: tools/middleearth/regenerate.sh <fork-checkout>
# The fork checkout must be configured (it needs compile_commands.json and its _deps).
set -euo pipefail
FORK=$(realpath "${1:?usage: $0 <fork-checkout>}")
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# Compile flags for the fork's monstdat.cpp, so the dumper sees exactly what the fork built.
FLAGS=$(python3 - "$FORK" <<'PY'
import json, shlex, sys
cc = json.load(open(sys.argv[1] + '/compile_commands.json'))
entry = next(e for e in cc if e['file'].endswith('Source/monstdat.cpp'))
args = shlex.split(entry['command'])
out, i = [], 1
while i < len(args):
    a = args[i]
    if a in ('-o', '-c'):
        i += 2
        continue
    if a == '-isystem':
        out += [a, args[i + 1]]
        i += 2
        continue
    if a.startswith(('-I', '-D', '-std')):
        out.append(a)
    i += 1
print(shlex.join(out))
PY
)
eval "g++ $FLAGS -w \"$HERE/dump_monsters.cpp\" \"$FORK/Source/monstdat.cpp\" -o \"$WORK/dump_monsters\""
"$WORK/dump_monsters" > "$WORK/monsters.tsv"
"$WORK/dump_monsters" unique > "$WORK/uniques.tsv"

OUT="$ROOT/mods/middleearth/txtdata/monsters"
mkdir -p "$OUT"
python3 "$HERE/convert_monsters.py" "$WORK/monsters.tsv" "$ROOT/mods/hf/txtdata/monsters/monstdat.tsv" "$OUT/monstdat.tsv"
python3 "$HERE/convert_uniques.py" "$WORK/uniques.tsv" "$ROOT/mods/hf/txtdata/monsters/monstdat.tsv" \
  "$ROOT/assets/txtdata/monsters/unique_monstdat.tsv" "$ROOT/Source/tables/textdat.h" "$OUT/unique_monstdat.tsv"
ITEM_FLAGS=$(echo "$FLAGS")  # same include paths and defines as monstdat.cpp
eval "g++ $ITEM_FLAGS -w \"$HERE/dump_items.cpp\" \"$FORK/Source/itemdat.cpp\" -o \"$WORK/dump_items\""
"$WORK/dump_items" > "$WORK/items.tsv"
ITEMS="$ROOT/mods/middleearth/txtdata/items"
mkdir -p "$ITEMS"
python3 "$HERE/convert_items.py" "$WORK/items.tsv" "$FORK/Source" "$ROOT" "$ITEMS/itemdat.tsv"
for kind in prefix suffix unique; do "$WORK/dump_items" "$kind" > "$WORK/$kind.tsv"; done
(cd "$HERE" && python3 convert_affixes.py "$WORK/prefix.tsv" "$WORK/suffix.tsv" "$WORK/unique.tsv" "$FORK/Source" "$ITEMS")
SPELL_FLAGS=$(python3 - "$FORK" <<'PY'
import json, shlex, sys
cc = json.load(open(sys.argv[1] + '/compile_commands.json'))
entry = next(e for e in cc if e['file'].endswith('Source/spelldat.cpp'))
args = shlex.split(entry['command'])
out, i = [], 1
while i < len(args):
    a = args[i]
    if a in ('-o', '-c'):
        i += 2
        continue
    if a == '-isystem':
        out += [a, args[i + 1]]
        i += 2
        continue
    if a.startswith(('-I', '-D', '-std')):
        out.append(a)
    i += 1
print(shlex.join(out))
PY
)
eval "g++ $SPELL_FLAGS -w \"$HERE/dump_spells.cpp\" \"$FORK/Source/spelldat.cpp\" -o \"$WORK/dump_spells\""
"$WORK/dump_spells" > "$WORK/spells.tsv"
mkdir -p "$ROOT/mods/middleearth/txtdata/spells"
(cd "$HERE" && python3 convert_spells.py "$WORK/spells.tsv" "$FORK/Source" "$ROOT" "$ROOT/mods/middleearth/txtdata/spells/spelldat.tsv")
# Dialogue: the fork's text is compared with the common ancestor's to find the mod's changes.
TEXT_FLAGS=$(python3 - "$FORK" <<'PY'
import json, shlex, sys
cc = json.load(open(sys.argv[1] + '/compile_commands.json'))
entry = next(e for e in cc if e['file'].endswith('Source/textdat.cpp'))
args = shlex.split(entry['command'])
out, i = [], 1
while i < len(args):
    a = args[i]
    if a in ('-o', '-c'):
        i += 2
        continue
    if a == '-isystem':
        out += [a, args[i + 1]]
        i += 2
        continue
    if a.startswith(('-I', '-D', '-std')):
        out.append(a)
    i += 1
print(shlex.join(out))
PY
)
mkdir -p "$WORK/ancestor"
git -C "$FORK" archive 30a9595020ef627c006d412e751aa80615fd9993 Source | tar -x -C "$WORK/ancestor"
eval "g++ $TEXT_FLAGS -w \"$HERE/dump_text.cpp\" \"$FORK/Source/textdat.cpp\" -o \"$WORK/dump_text\""
eval "g++ ${TEXT_FLAGS//$FORK\/Source/$WORK\/ancestor\/Source} -w \"$HERE/dump_text.cpp\" \"$WORK/ancestor/Source/textdat.cpp\" -o \"$WORK/dump_text_ancestor\""
"$WORK/dump_text" > "$WORK/text.tsv"
"$WORK/dump_text_ancestor" > "$WORK/text_ancestor.tsv"
MOD="$ROOT/mods/middleearth/txtdata"
mkdir -p "$MOD/text" "$MOD/sound" "$MOD/objects" "$MOD/towners"
(cd "$HERE" && python3 convert_text.py "$WORK/text.tsv" "$WORK/text_ancestor.tsv" "$FORK/Source" "$ROOT/assets/txtdata/text/textdat.tsv" "$MOD/text/textdat.tsv")
python3 "$HERE/convert_effects.py" "$FORK" "$ROOT/assets/txtdata/sound/effects.tsv" "$MOD/sound/effects.tsv"
python3 "$HERE/convert_objects.py" "$ROOT/assets/txtdata/objects/objdat.tsv" "$MOD/objects/objdat.tsv"
mkdir -p "$MOD/classes"
python3 "$HERE/convert_town.py" "$ROOT/assets/txtdata/towners/towners.tsv" "$ROOT/assets/txtdata/classes/classdat.tsv" "$MOD"
python3 "$HERE/convert_drop_animations.py" "$FORK/Source" "$ROOT" "$ITEMS/cursor_drop_animations.tsv"
# Must run last: it rewrites the generated text and item tables.
python3 "$HERE/rename_characters.py" "$MOD" "$ROOT/assets/txtdata/quests/questdat.tsv"
echo "Regenerated tables in $OUT and $ITEMS"
