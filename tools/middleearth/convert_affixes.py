#!/usr/bin/env python3
"""Convert the fork's item prefixes, suffixes and unique items to the current TSV schemas.

Inputs are `dump_items prefix|suffix|unique` output. Conversion rules:
- `chance` is 2 for the fork's PLDouble affixes, else 1 (the vanilla convention).
- The fork's IPL_INVCURS unique power sets the item's inventory picture; it becomes the unique
  item's `cursorGraphic` column. Only the fork's first UINumPL powers are active.

Usage: convert_affixes.py <prefix.tsv> <suffix.tsv> <unique.tsv> <fork-Source-dir> <out-dir>
"""

import sys

from convert_items import parse_enum, read

AFFIX_TYPES = {1: 'Misc', 2: 'Bow', 4: 'Staff', 8: 'Weapon', 16: 'Shield', 32: 'Armor'}
ALIGNMENT = ['Any', 'Evil', 'Good']
AFFIX_HEADER = ['name', 'power', 'power.value1', 'power.value2', 'minLevel', 'itemTypes', 'alignment',
                'chance', 'useful', 'minVal', 'maxVal', 'multVal']
UNIQUE_HEADER = ['name', 'cursorGraphic', 'uniqueBaseItem', 'minLevel', 'value'] + [
    f'power{i}{suffix}' for i in range(6) for suffix in ('', '.value1', '.value2')]


def write(path, header, rows):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\t'.join(header) + '\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')


def main(prefix_path, suffix_path, unique_path, fork_src, out_dir):
    fork_items_h = read(f'{fork_src}/itemdat.h')
    powers = parse_enum(fork_items_h, 'item_effect_type')
    bases = parse_enum(fork_items_h, 'unique_base_item')

    def power(value):
        return powers[value][len('IPL_'):]

    def affixes(path):
        rows = []
        for line in read(path).splitlines():
            (_, name, ptype, p1, p2, lvl, itypes, goe, double, ok, min_val, max_val, mult) = line.split('\t')
            types = [n for bit, n in AFFIX_TYPES.items() if int(itypes) & bit]
            rows.append([name, power(int(ptype)), p1, p2, lvl, ','.join(types), ALIGNMENT[int(goe)],
                         2 if int(double) else 1, str(bool(int(ok))).lower(), min_val, max_val, mult])
        return rows

    write(f'{out_dir}/item_prefixes.tsv', AFFIX_HEADER, affixes(prefix_path))
    write(f'{out_dir}/item_suffixes.tsv', AFFIX_HEADER, affixes(suffix_path))

    uniques = []
    for line in read(unique_path).splitlines():
        c = line.split('\t')
        name, base, lvl, num_powers, value = c[1], int(c[2]), c[3], int(c[4]), c[5]
        cursor = ''
        active = []
        for k in range(num_powers):
            ptype, p1, p2 = int(c[6 + 3 * k]), c[7 + 3 * k], c[8 + 3 * k]
            if powers[ptype] == 'IPL_INVCURS':
                cursor = p1
            else:
                active += [power(ptype), p1, p2]
        active += [''] * (18 - len(active))
        uniques.append([name, cursor, bases[base][len('UITYPE_'):], lvl, value] + active)
    write(f'{out_dir}/unique_itemdat.tsv', UNIQUE_HEADER, uniques)


if __name__ == '__main__':
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    main(*sys.argv[1:])
