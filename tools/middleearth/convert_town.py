#!/usr/bin/env python3
"""Write the fork's Tristram and class name changes as mod data.

- towners.tsv: the fork moves Adria, Gillian and Wirt (Source/towners.cpp TownerInitList) and
  renames the Diablo NPCs (Init* functions in Source/towners.cpp). The fork kept the vanilla
  short names in its shop menus; the port uses the matching Middle-earth short names instead.
- classes/classdat.tsv: class display names (Source/panels/charpanel.cpp ClassStrTbl).
- tristram.tsv: town portal positions (Source/portal.cpp WarpDrop) and town warp labels
  (Source/trigs.cpp), read by InitializeTristram.

Usage: convert_town.py <current towners.tsv> <current classdat.tsv> <mod-txtdata-dir>
"""

import sys

MOVED = {'TOWN_WITCH': (43, 66), 'TOWN_BMAID': (54, 64), 'TOWN_PEGBOY': (48, 63)}
NAMES = {
    'TOWN_SMITH': ('Celebrimbor of Eregion', 'Celebrimbor'),
    'TOWN_HEALER': ('Herb-Master', 'Herb-Master'),
    'TOWN_DEADGUY': ('Wounded Knight', ''),
    'TOWN_TAVERN': ('Barliman Butterbur', 'Barliman'),
    'TOWN_STORY': ('Gandalf the Grey', 'Gandalf'),
    'TOWN_DRUNK': ('Grima son of Galmod', 'Grima'),
    'TOWN_WITCH': ('Galadriel', 'Galadriel'),
    'TOWN_BMAID': ('Rosie Cotton', 'Rosie'),
    'TOWN_PEGBOY': ('Gollum the Wicked', 'Gollum'),
}
CLASS_NAMES = {'Warrior': 'Dunadan', 'Rogue': 'Noldo', 'Sorcerer': 'Istar'}
PORTALS = [(57, 67), (57, 74), (64, 67), (64, 74)]
WARP_LABELS = {
    'warpLabel.catacombs': 'To the Paths of the Dead',
    'warpLabel.caves': 'To the Bowels of the Earth',
    'warpLabel.hell': 'To the Pits of Angband',
}


def read_lines(path):
    return open(path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()


def main(towners_path, classdat_path, txtdata_dir):
    out_dir = f'{txtdata_dir}/towners'
    lines = read_lines(towners_path)
    header = lines[0].split('\t')
    x_col, y_col = header.index('position_x'), header.index('position_y')
    name_col, short_col = header.index('name'), header.index('shortName')
    moved, names = dict(MOVED), dict(NAMES)
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        if cols[0] in moved:
            cols[x_col], cols[y_col] = map(str, moved.pop(cols[0]))
        if cols[0] in names:
            cols[name_col], cols[short_col] = names.pop(cols[0])
        out.append('\t'.join(cols))
    if moved or names:
        sys.exit(f'towners not found: {sorted(set(moved) | set(names))}')
    with open(f'{out_dir}/towners.tsv', 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')

    with open(f'{out_dir}/tristram.tsv', 'w', encoding='utf-8', newline='\n') as f:
        f.write('key\tvalue\n')
        for slot, (x, y) in enumerate(PORTALS):
            f.write(f'portal{slot}\t{x},{y}\n')
        for key, label in WARP_LABELS.items():
            f.write(f'{key}\t{label}\n')

    lines = read_lines(classdat_path)
    class_col = lines[0].split('\t').index('className')
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        cols[class_col] = CLASS_NAMES.get(cols[class_col], cols[class_col])
        out.append('\t'.join(cols))
    with open(f'{txtdata_dir}/classes/classdat.tsv', 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
