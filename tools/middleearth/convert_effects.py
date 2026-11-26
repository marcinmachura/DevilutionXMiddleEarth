#!/usr/bin/env python3
"""Apply the fork's sound path changes to the current effects.tsv.

The fork's sgSFX table (Source/effects.cpp) is parsed as text and aligned with the common
ancestor's; each changed path is applied to the current row that used the ancestor's path.
Rows the fork deleted (Hellfire cow sounds) are left alone.

Usage: convert_effects.py <fork-checkout> <current effects.tsv> <output.tsv>
"""

import difflib
import re
import subprocess
import sys

ANCESTOR = '30a9595020ef627c006d412e751aa80615fd9993'


def sound_paths(text):
    body = text[text.index('TSFX sgSFX[] = {'):]
    body = body[:body.index('\n};')]
    paths = []
    for line in body.splitlines():
        m = re.search(r'\{\s*[^,]+,\s*"([^"]*)"', re.sub(r'//.*', '', line))
        if m:
            paths.append(m.group(1).replace('\\\\', '\\').lower())
    return paths


def main(fork_dir, current_path, out_path):
    fork = sound_paths(open(f'{fork_dir}/Source/effects.cpp', encoding='utf-8').read())
    ancestor = sound_paths(subprocess.run(['git', '-C', fork_dir, 'show', f'{ANCESTOR}:Source/effects.cpp'],
                                          capture_output=True, text=True, check=True).stdout)
    changes = {}
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ancestor, fork, autojunk=False).get_opcodes():
        if op == 'replace':
            if i2 - i1 != j2 - j1:
                sys.exit(f'unaligned change: {ancestor[i1:i2]} -> {fork[j1:j2]}')
            changes.update(zip(ancestor[i1:i2], fork[j1:j2]))
        elif op == 'insert':
            sys.exit(f'fork added sounds: {fork[j1:j2]}')

    lines = open(current_path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()
    out, used = [lines[0]], set()
    for line in lines[1:]:
        cols = line.split('\t')
        if cols[2].lower() in changes:
            used.add(cols[2].lower())
            cols[2] = changes[cols[2].lower()]
        out.append('\t'.join(cols))
    if used != set(changes):
        sys.exit(f'not found in the current table: {sorted(set(changes) - used)}')
    with open(out_path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
