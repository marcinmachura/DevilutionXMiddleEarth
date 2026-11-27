#!/usr/bin/env python3
"""Convert the Middle-earth fork's base item table to the current itemdat.tsv schema.

Input is `dump_items` output: one row per fork item in fork (= Diablo) index order. Fork row i
goes to the engine slot RemapItemIdxFromDiablo(i) (Source/loadsave.cpp); the engine slots the
fork does not use keep their current rows and vanilla availability.

Usage: convert_items.py <raw-items.tsv> <fork-Source-dir> <current-root> <output.tsv>
"""

import re
import sys

CLASSES = ['None', 'Weapon', 'Armor', 'Misc', 'Gold', 'Quest']
EQUIP = ['None', 'One-handed', 'Two-handed', 'Armor', 'Helm', 'Ring', 'Amulet', 'Unequippable', 'Belt']
ITEM_TYPES = ['Misc', 'Sword', 'Axe', 'Bow', 'Mace', 'Shield', 'LightArmor', 'Helm', 'MediumArmor',
              'HeavyArmor', 'Staff', 'Gold', 'Ring', 'Amulet']
# Fork ItemSpecialEffect bits -> current names (Source/tables/itemdat.cpp ParseItemSpecialEffect).
EFFECTS = {
    1: 'RandomStealLife', 2: 'RandomArrowVelocity', 3: 'FireArrows', 4: 'FireDamage',
    5: 'LightningDamage', 6: 'DrainLife', 9: 'MultipleArrows', 11: 'Knockback',
    12: 'NoHealOnMonsters', 13: 'StealMana3', 14: 'StealMana5', 15: 'StealLife3', 16: 'StealLife5',
    17: 'QuickAttack', 18: 'FastAttack', 19: 'FasterAttack', 20: 'FastestAttack',
    21: 'FastHitRecovery', 22: 'FasterHitRecovery', 23: 'FastestHitRecovery', 24: 'FastBlock',
    25: 'LightningArrows', 26: 'Thorns', 27: 'NoMana', 28: 'HalfTrapDamage', 30: 'TripleDemonDamage',
    31: 'ZeroResistance',
}

HEADER = [
    'id', 'dropRate', 'class', 'equipType', 'cursorGraphic', 'itemType', 'uniqueBaseItem', 'name',
    'shortName', 'minMonsterLevel', 'durability', 'minDamage', 'maxDamage', 'minArmor', 'maxArmor',
    'minStrength', 'minMagic', 'minDexterity', 'specialEffects', 'miscId', 'spell', 'usable', 'value',
    'uniqueDropRate', 'diabloAvailable', 'description',
]


def read(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read().replace('\r\n', '\n')


def parse_enum(text, name):
    """Returns {value: identifier} for a C/C++ enum (first identifier wins for duplicates)."""
    body = re.search(r'enum\s+(?:class\s+)?' + re.escape(name) + r'\b[^{]*\{(.*?)\};', text, re.S).group(1)
    body = re.sub(r'//[^\n]*|/\*.*?\*/', '', body, flags=re.S)
    values, names, nxt = {}, {}, 0
    for entry in (e.strip() for e in body.split(',')):
        if not entry:
            continue
        ident, _, expr = (p.strip() for p in entry.partition('='))
        if expr:
            expr = re.sub(r'static_cast<[^>]*>\(([^)]*)\)', r'\1', expr)
            nxt = int(eval(expr, {}, dict(names)))  # values/aliases/shifts from the header itself
        names[ident] = nxt
        values.setdefault(nxt, ident)
        nxt += 1
    return values


def remap_from_diablo(i):
    if i == 5:
        return 166  # IDI_SORCERER_DIABLO
    if i >= 156:
        i += 5
    if i >= 88:
        i += 1
    if i >= 83:
        i += 4
    return i


def panel_texts(fork_items_cpp):
    """The fork's ItemPanelList: {fork item index: extra description line}."""
    body = re.search(r'ItemPanelData ItemPanelList\[\]\s*\{(.*?)\};', fork_items_cpp, re.S).group(1)
    texts = {}
    for idx, text in re.findall(r'\{\s*(\d+)\s*,\s*"([^"]*)"\s*\}', body):
        if int(idx) != 0:
            texts[int(idx)] = text[:1].upper() + text[1:]  # a few start in lower case
    return texts


def convert(raw_path, fork_src, root, out_path):
    fork_items_h = read(f'{fork_src}/itemdat.h')
    descriptions = panel_texts(read(f'{fork_src}/itemdat.cpp'))
    fork_spells_h = read(f'{fork_src}/spelldat.h')
    cur_items_cpp = read(f'{root}/Source/tables/itemdat.cpp')
    cur_spells_h = read(f'{root}/Source/tables/spelldat.h')

    uniq_base = parse_enum(fork_items_h, 'unique_base_item')
    misc = parse_enum(fork_items_h, 'item_misc_id')
    fork_curs = parse_enum(fork_items_h, 'item_cursor_graphic')
    fork_spells = parse_enum(fork_spells_h, 'spell_id')
    cur_spells = parse_enum(cur_spells_h, 'SpellID')
    # Cursor names the current parser accepts, with the frame each one means.
    cur_items_h = read(f'{root}/Source/tables/itemdat.h')
    cur_curs_values = {v: k for k, v in parse_enum(cur_items_h, 'item_cursor_graphic').items()}
    cur_curs_names = dict(re.findall(r'if \(value == "(\w+)"\) return (ICURS_\w+);', cur_items_cpp))

    def cursor(value):
        name = fork_curs.get(value, '')
        short = name[len('ICURS_'):]
        if short in cur_curs_names and cur_curs_values.get(cur_curs_names[short]) == value:
            return short
        return str(value)  # the parser also accepts the frame number

    def spell(value):
        if value == 22:
            return 'Rage'  # the fork's Thunder occupies the engine's slot 22 (see spell tables)
        fork_name = fork_spells[value]
        name = cur_spells[value]
        if fork_name == 'SPL_NULL' and name != 'Null':
            sys.exit('spell enums are misaligned')
        return name

    def effects(value, row):
        out = []
        for bit in range(32):
            if value >> bit & 1:
                if bit not in EFFECTS:
                    sys.exit(f'row {row}: unsupported effect bit {bit}')
                out.append(EFFECTS[bit])
        return ','.join(out)

    current = [line.split('\t') for line in read(f'{root}/assets/txtdata/items/itemdat.tsv').splitlines()[1:]]
    rows = [(c + [''] * len(HEADER))[:len(HEADER)] for c in current]

    for line in read(raw_path).splitlines():
        c = line.split('\t')
        i = int(c[0])
        (rnd, _mdrop, udrop, cls, loc, curs, itype, uid) = map(int, c[1:9])
        name, short = c[9], c[10]
        (min_lvl, dur, min_dam, max_dam, min_ac, max_ac, min_str, min_mag, min_dex) = c[11:20]
        flags, misc_id, spell_id, usable, value = int(c[20]), int(c[21]), int(c[22]), int(c[23]), c[24]
        slot = remap_from_diablo(i)
        rows[slot] = [
            current[slot][0], rnd, CLASSES[cls], EQUIP[loc], cursor(curs),
            ITEM_TYPES[itype] if itype >= 0 else 'None', uniq_base[uid][len('UITYPE_'):], name,
            short, min_lvl, dur, min_dam, max_dam, min_ac, max_ac, min_str, min_mag, min_dex,
            effects(flags, i), misc[misc_id][len('IMISC_'):], spell(spell_id), str(bool(usable)).lower(),
            value, udrop, 'true', descriptions.get(i, ''),
        ]

    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\t'.join(HEADER) + '\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    convert(*sys.argv[1:])
