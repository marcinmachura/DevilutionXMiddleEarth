#!/usr/bin/env python3
"""Write the fork's Tristram changes as mod data.

- towners.tsv: the fork moves Adria, Gillian and Wirt (Source/towners.cpp TownerInitList).
- tristram.tsv: town portal positions (Source/portal.cpp WarpDrop) and town warp labels
  (Source/trigs.cpp), read by InitializeTristram.

Usage: convert_town.py <current towners.tsv> <out-dir>
"""

import sys

MOVED = {'TOWN_WITCH': (43, 66), 'TOWN_BMAID': (54, 64), 'TOWN_PEGBOY': (48, 63)}
PORTALS = [(57, 67), (57, 74), (64, 67), (64, 74)]
WARP_LABELS = {
    'warpLabel.catacombs': 'To the Paths of the Dead',
    'warpLabel.caves': 'To the Bowels of the Earth',
    'warpLabel.hell': 'To the Pits of Angband',
}


def main(towners_path, out_dir):
    lines = open(towners_path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()
    header = lines[0].split('\t')
    x_col, y_col = header.index('position_x'), header.index('position_y')
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        if cols[0] in MOVED:
            cols[x_col], cols[y_col] = map(str, MOVED.pop(cols[0]))
        out.append('\t'.join(cols))
    if MOVED:
        sys.exit(f'towners not found: {sorted(MOVED)}')
    with open(f'{out_dir}/towners.tsv', 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')

    with open(f'{out_dir}/tristram.tsv', 'w', encoding='utf-8', newline='\n') as f:
        f.write('key\tvalue\n')
        for slot, (x, y) in enumerate(PORTALS):
            f.write(f'portal{slot}\t{x},{y}\n')
        for key, label in WARP_LABELS.items():
            f.write(f'{key}\t{label}\n')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
