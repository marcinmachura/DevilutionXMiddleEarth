#!/usr/bin/env python3
"""Convert the Middle-earth fork's base monster table to the current monstdat.tsv schema.

Input is the raw dump produced by dump_monsters.cpp (fork units and enum values, one row per
fork _monster_id in enum order). The fork's enum order is identical to the current engine's
138 hardcoded monster slots, so row N becomes the slot named in column 1 of the reference
table (mods/hf/txtdata/monsters/monstdat.tsv).

Usage: convert_monsters.py <raw-dump.tsv> <reference-monstdat.tsv> <output.tsv>
"""

import sys

AI = [
    'Zombie', 'Fat', 'SkeletonMelee', 'SkeletonRanged', 'Scavenger', 'Rhino', 'GoatMelee',
    'GoatRanged', 'Fallen', 'Magma', 'SkeletonKing', 'Bat', 'Gargoyle', 'Butcher', 'Succubus',
    'Sneak', 'Storm', 'FireMan', 'Gharbad', 'Acid', 'AcidUnique', 'Golem', 'Zhar', 'Snotspill',
    'Snake', 'Counselor', 'Mega', 'Diablo', 'Lazarus', 'LazarusSuccubus', 'Lachdanan', 'Warlord',
    'FireBat', 'Torchant', 'HorkDemon', 'Lich', 'ArchLich', 'Psychorb', 'Necromorb', 'BoneDemon',
]

# Fork monster_flag bits (Source/monster.h) -> current abilityFlags names.
FLAGS = {
    1 << 0: 'HIDDEN', 1 << 1: 'LOCK_ANIMATION', 1 << 2: 'ALLOW_SPECIAL',
    1 << 4: 'TARGETS_MONSTER', 1 << 5: 'GOLEM', 1 << 6: 'QUEST_COMPLETE', 1 << 7: 'KNOCKBACK',
    1 << 8: 'SEARCH', 1 << 9: 'CAN_OPEN_DOOR', 1 << 10: 'NO_ENEMY', 1 << 11: 'BERSERK',
    1 << 12: 'LIFESTEAL',
}

RESIST = {
    1 << 0: 'RESIST_MAGIC', 1 << 1: 'RESIST_FIRE', 1 << 2: 'RESIST_LIGHTNING',
    1 << 3: 'IMMUNE_MAGIC', 1 << 4: 'IMMUNE_FIRE', 1 << 5: 'IMMUNE_LIGHTNING',
    1 << 6: 'IMMUNE_STONECURSE', 1 << 7: 'IMMUNE_ACID',
}

SELECTION = {1: 'Bottom', 2: 'Middle', 4: 'Top'}
CLASSES = ['Undead', 'Demon', 'Animal']
AVAILABILITY = ['Never', 'Always', 'Retail']
TREASURE = {0: '', 0x4000: 'None', 0x8000: 'Uniq(CLEAVER)', 0x8001: 'Uniq(SKCROWN)'}

HEADER = [
    '_monster_id', 'name', 'assetsSuffix', 'soundSuffix', 'trnFile', 'availability', 'width',
    'image', 'hasSpecial', 'hasSpecialSound', 'frames[6]', 'rate[6]', 'minDunLvl', 'maxDunLvl',
    'level', 'hitPointsMinimum', 'hitPointsMaximum', 'ai', 'abilityFlags', 'intelligence', 'toHit',
    'animFrameNum', 'minDamage', 'maxDamage', 'toHitSpecial', 'animFrameNumSpecial',
    'minDamageSpecial', 'maxDamageSpecial', 'reducePlayerStrength', 'reducePlayerMagic',
    'reducePlayerDexterity', 'reducePlayerVitality', 'reducePlayerMaxHP', 'reducePlayerMaxMana',
    'armorClass', 'monsterClass', 'resistance', 'resistanceHell', 'selectionRegion', 'treasure',
    'exp',
]


def bits(value, names, what, row):
    out = []
    for bit, name in names.items():
        if value & bit:
            out.append(name)
            value &= ~bit
    if value:
        sys.exit(f'row {row}: unknown {what} bits {value:#x}')
    return ','.join(out)


def strip_path(path, suffix):
    """'Monsters\\Zombie\\Zombie%c%i.WAV' -> 'zombie\\zombie' (current paths are lowercase)."""
    p = path.lower()
    if p.startswith('monsters\\'):
        p = p[len('monsters\\'):]
    if not p.endswith(suffix):
        sys.exit(f'unexpected path {path!r}, expected suffix {suffix!r}')
    return p[:-len(suffix)]


def dun_level(fork_value):
    # Fork spawn check: currlevel in [15 * v / 30 + 1] (integer division).
    return 15 * fork_value // 30 + 1


def convert(raw_path, reference_path, out_path):
    with open(reference_path, encoding='utf-8') as f:
        ids = [line.split('\t', 1)[0] for line in f.read().splitlines()[1:]]
    with open(raw_path, encoding='utf-8') as f:
        raw = [line.split('\t') for line in f.read().splitlines()]
    if len(raw) != len(ids):
        sys.exit(f'{len(raw)} fork rows but {len(ids)} reference slots')

    rows = []
    for c in raw:
        idx = int(c[0])
        (name, gfx, snd, trn) = c[1:5]
        width, image, has_special, snd_special, has_trans = map(int, c[5:10])
        frames = [int(v) for v in c[10:16]]
        rate = [max(1, int(v)) for v in c[16:22]]  # both engines clamp ticksPerFrame <= 0 to 1
        (min_dl, max_dl, level, min_hp, max_hp, ai, flags, intel, hit, af, mind, maxd,
         hit2, af2, mind2, maxd2, ac, mclass, res, res2, sel, treasure, exp, avail) = map(int, c[22:46])

        assets = gfx.lower()
        sound = strip_path(snd, '%c%i.wav')
        flag_names = bits(flags, FLAGS, 'flag', idx)
        if ids[idx] == 'MT_DIABLO':
            # The fork's final boss (Morgoth) does not end the game: DiabloDeath only plays a sound.
            flag_names = ','.join(filter(None, [flag_names, 'NO_GAME_END']))
        if ids[idx] == 'MT_SKING' and 'LIFESTEAL' not in flag_names:
            # The fork replaced Skeleton King's hardcoded multiplayer life steal with the flag.
            flag_names = ','.join(filter(None, [flag_names, 'NOLIFESTEAL']))
        if treasure not in TREASURE:
            sys.exit(f'row {idx}: unsupported treasure {treasure:#x}')

        rows.append([
            ids[idx], name, assets, '' if sound == assets else sound,
            strip_path(trn, '.trn') if has_trans and trn else '',
            AVAILABILITY[avail], width, image, str(bool(has_special)).lower(),
            str(bool(snd_special)).lower(), ','.join(map(str, frames)), ','.join(map(str, rate)),
            dun_level(min_dl), dun_level(max_dl), level, min_hp, max_hp, AI[ai], flag_names, intel,
            hit, af, mind, maxd, hit2, af2, mind2, maxd2, 0, 0, 0, 0, 0, 0, ac, CLASSES[mclass],
            bits(res, RESIST, 'resistance', idx), bits(res2, RESIST, 'resistance', idx),
            bits(sel, SELECTION, 'selection', idx), TREASURE[treasure], exp,
        ])

    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\t'.join(HEADER) + '\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    convert(*sys.argv[1:])
