#!/usr/bin/env python3
"""Convert the fork's spell table to the current spelldat.tsv schema.

Input is `dump_spells` output (fork rows 0-36, Null to Bone Spirit, positional by SpellID).
Conversion rules:
- Sounds and missiles map by name; the name pairs were derived from the common ancestor, whose
  spell table names them in both conventions.
- The fork's Escape uses IS_CAST3 (sfx\\misc\\cast3.wav), which current DevilutionX no longer
  lists; the row keeps the current table's sound instead (reported on stderr).
- bookCost10/staffCost10 are the fork's gold costs divided by 10.
- iconFrame is written only where the fork's spelicon.cel frame differs from the current one.

Usage: convert_spells.py <raw-spells.tsv> <fork-Source-dir> <current-root> <output.tsv>
"""

import re
import sys

from convert_items import parse_enum, read

SOUNDS = {'IS_CAST2': 'CastFire', 'IS_CAST4': 'CastLightning', 'IS_CAST6': 'CastSkill', 'IS_CAST8': 'CastHealing'}
MISSILES = {
    'MIS_FIREBOLT': 'Firebolt', 'MIS_HEAL': 'Healing', 'MIS_LIGHTCTRL': 'LightningControl',
    'MIS_FLASH': 'FlashBottom', 'MIS_FLASH2': 'FlashTop', 'MIS_IDENTIFY': 'Identify',
    'MIS_FIREWALLC': 'FireWallControl', 'MIS_TOWN': 'TownPortal', 'MIS_STONE': 'StoneCurse',
    'MIS_INFRA': 'Infravision', 'MIS_RNDTELEPORT': 'Phasing', 'MIS_MANASHIELD': 'ManaShield',
    'MIS_FIREBALL': 'Fireball', 'MIS_GUARDIAN': 'Guardian', 'MIS_CHAIN': 'ChainLightning',
    'MIS_WAVE': 'FlameWaveControl', 'MIS_NOVA': 'Nova', 'MIS_FLAMEC': 'InfernoControl',
    'MIS_GOLEM': 'Golem', 'MIS_BLODBOIL': 'Rage', 'MIS_TELEPORT': 'Teleport', 'MIS_APOCA': 'Apocalypse',
    'MIS_ETHEREALIZE': 'Etherealize', 'MIS_REPAIR': 'ItemRepair', 'MIS_RECHARGE': 'StaffRecharge',
    'MIS_DISARM': 'TrapDisarm', 'MIS_ELEMENT': 'Elemental', 'MIS_CBOLT': 'ChargedBolt',
    'MIS_HBOLT': 'HolyBolt', 'MIS_RESURRECT': 'Resurrect', 'MIS_TELEKINESIS': 'Telekinesis',
    'MIS_HEALOTHER': 'HealOther', 'MIS_FLARE': 'BloodStar', 'MIS_BSTAR': 'BloodStar', 'MIS_BONESPIRIT': 'BoneSpirit',
}
MAGIC_TYPES = ['Fire', 'Lightning', 'Magic']
HEADER = ['id', 'name', 'soundId', 'bookCost10', 'staffCost10', 'manaCost', 'flags', 'bookLevel',
          'staffLevel', 'minIntelligence', 'missiles', 'manaMultiplier', 'minMana', 'staffMin', 'staffMax',
          'iconFrame']


def table(text, name):
    body = re.search(name + r'\[\]\s*=\s*\{(.*?)\};', text, re.S).group(1)
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', body, flags=re.S)


def main(raw_path, fork_src, root, out_path):
    fork_effects = read(f'{fork_src}/effects.h') if 'enum _sfx_id' in read(f'{fork_src}/effects.h') else read(f'{fork_src}/sound_effect_enums.h')
    sounds = parse_enum(fork_effects, '_sfx_id')
    missiles = parse_enum(read(f'{fork_src}/spelldat.h'), 'missile_id')
    fork_icons = [int(x) for x in re.findall(r'-?\d+', table(read(f'{fork_src}/panels/spell_icons.cpp'), 'SpellITbl'))]
    icon_values = {v: k for k, v in parse_enum(read(f'{root}/Source/panels/spell_icons.hpp'), 'SpellIcon').items()}
    current_icons = [icon_values[n] for n in re.findall(r'SpellIcon::(\w+)', table(read(f'{root}/Source/panels/spell_icons.cpp'), 'SpellITbl'))]
    current = [line.split('\t') for line in read(f'{root}/assets/txtdata/spells/spelldat.tsv').splitlines()[1:]]

    rows = []
    for line in read(raw_path).splitlines():
        c = line.split('\t')
        i = int(c[0])
        if i == 0:
            continue  # the Null spell is implicit
        (mana, mtype) = int(c[2]), int(c[3])
        name = c[4]
        (book, staff, targeted, town, min_int, sfx) = map(int, c[6:12])
        mis = [MISSILES[missiles[int(m)]] for m in c[12:15] if int(m) != -1]
        (adj, min_mana, staff_min, staff_max, book_cost, staff_cost) = map(int, c[15:21])
        cur = current[i - 1]
        sound = SOUNDS.get(sounds.get(sfx, ''), None)
        if sound is None:
            sound = cur[2]
            print(f'{name}: sound {sounds.get(sfx)} is not available; keeping {sound}', file=sys.stderr)
        flags = [MAGIC_TYPES[mtype]] + (['Targeted'] if targeted else []) + (['AllowedInTown'] if town else [])
        assert book_cost % 10 == 0 and staff_cost % 10 == 0, name
        icon = fork_icons[i] if fork_icons[i] != current_icons[i] else ''
        rows.append([cur[0], name, sound, book_cost // 10, staff_cost // 10, mana, ','.join(flags), book, staff,
                     min_int & 0xFF, ','.join(mis), adj, min_mana, staff_min, staff_max, icon])  # skills' -1 is stored unsigned

    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\t'.join(HEADER) + '\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    main(*sys.argv[1:])
