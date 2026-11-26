#!/usr/bin/env python3
"""Apply the fork's object graphic and label changes to the current objdat.tsv.

The fork (Source/objdat.cpp ObjMasterLoadList, Source/objects.cpp) changes three graphics files
and calls barrels "Urn". Its custom objects\\urn.cel and objects\\barrelex.cel ship in the mod.
Usage: convert_objects.py <current objdat.tsv> <output.tsv>
"""

import sys

FILES = {'book2': 'book1', 'bcase': 'bshelf', 'barrel': 'urn'}
NAMES = {'OBJ_BARREL': 'Urn', 'OBJ_BARRELEX': 'Urn'}


def main(current_path, out_path):
    lines = open(current_path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()
    header = lines[0].split('\t')
    file_col, name_col = header.index('file'), header.index('name')
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        cols[file_col] = FILES.get(cols[file_col], cols[file_col])
        cols[name_col] = NAMES.get(cols[0], cols[name_col])
        out.append('\t'.join(cols))
    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
