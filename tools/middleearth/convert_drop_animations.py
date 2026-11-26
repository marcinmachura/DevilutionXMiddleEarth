#!/usr/bin/env python3
"""Write the fork's item cursor -> floor (drop) animation changes as cursor_drop_animations.tsv.

Only cursors whose animation differs from the engine's built-in table are listed.
Usage: convert_drop_animations.py <fork-Source-dir> <current-root> <output.tsv>
"""

import re
import sys


def table(text, name):
    body = re.search(name + r'\[\]\s*=\s*\{(.*?)\};', text, re.S).group(1)
    return [int(x) for x in re.findall(r'-?\d+', re.sub(r'//[^\n]*', '', body))]


def main(fork_src, root, out_path):
    fork_text = open(f'{fork_src}/items.cpp', encoding='utf-8').read()
    current = table(open(f'{root}/Source/items.cpp', encoding='utf-8').read(), 'DefaultItemCAnimTbl')
    fork = table(fork_text, 'ItemCAnimTbl')
    names = re.findall(r'"([^"]+)"', re.search(r'ItemDropNames\[\] = \{(.*?)\};', fork_text, re.S).group(1))
    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('cursor\tanimation\n')
        for cursor, anim in enumerate(fork):
            if cursor >= len(current) or current[cursor] != anim:
                f.write(f'{cursor}\t{names[anim].lower()}\n')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
