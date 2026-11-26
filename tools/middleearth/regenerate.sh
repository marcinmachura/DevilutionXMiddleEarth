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
echo "Regenerated tables in $OUT"
