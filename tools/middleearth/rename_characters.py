#!/usr/bin/env python3
"""Use the Middle-earth NPC and boss names in dialogue, quest names and item names.

The fork renamed the Tristram NPCs (Source/towners.cpp) and some bosses (its monster tables:
Diablo is Morgoth, Lazarus is Sauron the Abhorred, the Butcher is Bert) but left the dialogue
mentioning the vanilla names. At the owner's request the port also renames them in text.
Bosses the fork did not rename (Leoric, Zhar, Gharbad...) are listed in field-tests.md for the
owner to decide.

Usage: rename_characters.py <mod-txtdata-dir> <current questdat.tsv>
  Rewrites <mod>/text/textdat.tsv and <mod>/items/itemdat.tsv in place and writes
  <mod>/quests/questdat.tsv from the current table.
"""

import os
import re
import sys

# Longer, more specific phrases first; then the bare names.
PHRASES = [
    ('Deckard Cain the Elder', 'Gandalf the Grey'),
    ('Deckard Cain', 'Gandalf'),
    ('Pepin the Healer', 'the Herb-Master'),
    ('the healer Pepin', 'the Herb-Master'),
    ('The healer Pepin', 'The Herb-Master'),
    ('old Pepin', 'the old Herb-Master'),
    ('Cain the Elder', 'Gandalf the Grey'),
    ('Griswold the Blacksmith', 'Celebrimbor of Eregion'),
    ('Ogden the Tavern owner', 'Barliman Butterbur'),
    ('Adria the Witch', 'Galadriel'),
    ('Gillian the Barmaid', 'Rosie Cotton'),
    ('Wirt the Peg-legged boy', 'Gollum the Wicked'),
    ('Farnham the Drunk', 'Grima son of Galmod'),
    # Bosses, as named in the fork's monster tables.
    ('Arch-Bishop Lazarus', 'Sauron the Abhorred'),
    ('Archbishop Lazarus', 'Sauron the Abhorred'),
    ('The Butcher', 'Bert'),
    ('the Butcher', 'Bert'),
]
NAMES = {
    'Griswold': 'Celebrimbor',
    'Pepin': 'the Herb-Master',
    'Ogden': 'Barliman',
    'Cain': 'Gandalf',
    'Farnham': 'Grima',
    'Adria': 'Galadriel',
    'Gillian': 'Rosie',
    'Wirt': 'Gollum',
    'Lazarus': 'Sauron',
    'Butcher': 'Bert',
    'Diablo': 'Morgoth',
}
# "the Herb-Master" must be capitalised where a sentence or line starts.
SENTENCE_START = re.compile(r'(^|[.!?]\s+|\x00\s*|"\s*|-\s+)the Herb-Master')


def rename(text):
    # Line breaks are stored as the two characters "\\n"; hide them so "\\nCain" matches "Cain".
    text = text.replace('\\n', '\x00')
    for old, new in PHRASES:
        text = text.replace(old, new)
    for old, new in NAMES.items():
        text = re.sub(rf'\b{old}\b', new, text)
    text = SENTENCE_START.sub(lambda m: m.group(1) + 'The Herb-Master', text)
    return text.replace('\x00', '\\n')


def rewrite_column(path, column, out_path=None):
    lines = open(path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()
    col = lines[0].split('\t').index(column)
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        if col < len(cols):
            cols[col] = rename(cols[col])
        out.append('\t'.join(cols))
    with open(out_path or path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


def main(mod_dir, questdat_path):
    rewrite_column(f'{mod_dir}/text/textdat.tsv', 'txtstr')
    rewrite_column(f'{mod_dir}/items/itemdat.tsv', 'name')
    os.makedirs(f'{mod_dir}/quests', exist_ok=True)
    rewrite_column(questdat_path, 'qlstr', f'{mod_dir}/quests/questdat.tsv')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
