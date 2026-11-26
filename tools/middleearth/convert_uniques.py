#!/usr/bin/env python3
"""Convert the Middle-earth fork's unique monster table to the current unique_monstdat.tsv schema.

Input is `dump_monsters unique` output. The engine reserves the first 13 rows for special
uniques (UniqueMonsterType in Source/monster.h); the fork has only the first 10 (Diablo's).
Rows 10-12 (Hork Demon, The Defiler, Na-Krul) are therefore copied unchanged from the current
table, and the fork's remaining rows follow them.

Usage: convert_uniques.py <raw-uniques.tsv> <monstdat.tsv> <unique_monstdat.tsv> <textdat.h> <output.tsv>
  monstdat.tsv         any current table, for monster slot names in enum order
  unique_monstdat.tsv  the current vanilla unique table, for the reserved Hellfire rows
  textdat.h            Source/tables/textdat.h, for speech names (identical to the fork's)
"""

import re
import sys

from convert_monsters import AI, RESIST, bits

PACKS = ['None', 'Independent', 'Leashed']
SPECIAL_FORK_ROWS = 10
RESERVED_ROWS = range(10, 13)

HEADER = [
    'type', 'name', 'trn', 'level', 'maxHp', 'ai', 'intelligence', 'minDamage', 'maxDamage',
    'reducePlayerStrength', 'reducePlayerMagic', 'reducePlayerDexterity', 'reducePlayerVitality',
    'reducePlayerMaxHP', 'reducePlayerMaxMana', 'resistance', 'monsterPack', 'customToHit',
    'customArmorClass', 'talkMessage', 'levelNormal', 'levelNightmare', 'levelHell',
]


def read_lines(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read().replace('\r\n', '\n').splitlines()


def convert(raw_path, monstdat_path, unique_path, textdat_path, out_path):
    monster_ids = [line.split('\t', 1)[0] for line in read_lines(monstdat_path)[1:]]
    with open(textdat_path, encoding='utf-8') as f:
        enum_body = f.read().split('enum _speech_id', 1)[1].split('NUM_TEXT', 1)[0]
    speech = re.findall(r'^\s*(TEXT_[A-Z0-9_]+)', enum_body, re.M)
    current = [line.split('\t') for line in read_lines(unique_path)[1:] if line]
    raw = [line.split('\t') for line in read_lines(raw_path)]

    def fork_row(c):
        (idx, mtype, name, trn, mlevel, maxhp, ai, intel, mind, maxd, res, pack, to_hit, ac,
         lvl_n, lvl_nm, lvl_h, talk) = c
        talk = int(talk)
        return [
            monster_ids[int(mtype)], name, trn.lower(), mlevel, maxhp, AI[int(ai)], intel, mind, maxd,
            0, 0, 0, 0, 0, 0, bits(int(res), RESIST, 'resistance', idx), PACKS[int(pack)], to_hit, ac,
            speech[talk] if talk >= 0 else '', lvl_n, lvl_nm, lvl_h,
        ]

    rows = [fork_row(c) for c in raw[:SPECIAL_FORK_ROWS]]
    for i in RESERVED_ROWS:
        rows.append((current[i] + [''] * len(HEADER))[:len(HEADER)])
    rows += [fork_row(c) for c in raw[SPECIAL_FORK_ROWS:]]

    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\t'.join(HEADER) + '\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    convert(*sys.argv[1:])
