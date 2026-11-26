#!/usr/bin/env python3
"""Apply the fork's dialogue changes to the current textdat.tsv.

Inputs are `dump_text` output built against the fork and against the common ancestor
(30a95950). Only speeches whose text the fork changed (ignoring whitespace) are replaced, so
upstream text fixes made since the ancestor are kept everywhere else.

Usage: convert_text.py <fork-text.tsv> <ancestor-text.tsv> <fork-Source-dir> <current textdat.tsv> <output.tsv>
"""

import sys

from convert_items import parse_enum, read


def load(path):
    return [line.split('\t', 3) for line in read(path).splitlines()]


def normalized(text):
    return ' '.join(text.replace('\\t', ' ').replace('\\n', ' ').split())


def main(fork_path, ancestor_path, fork_src, current_path, out_path):
    fork, ancestor = load(fork_path), load(ancestor_path)
    ids = parse_enum(read(f'{fork_src}/textdat.h'), '_speech_id')
    changed = {ids[int(f[0])]: f[3] for f, a in zip(fork, ancestor) if normalized(f[3]) != normalized(a[3])}

    lines = read(current_path).splitlines()
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        if cols[0] in changed:
            cols[1] = changed.pop(cols[0])
        out.append('\t'.join(cols))
    if changed:
        sys.exit(f'speech IDs missing from the current table: {sorted(changed)}')
    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    main(*sys.argv[1:])
