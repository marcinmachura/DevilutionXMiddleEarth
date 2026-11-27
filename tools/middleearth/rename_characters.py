#!/usr/bin/env python3
"""Use the Middle-earth NPC and boss names in dialogue, quest names and item names.

The fork renamed the Tristram NPCs (Source/towners.cpp) and some bosses (its monster tables:
Diablo is Morgoth, Lazarus is Sauron the Abhorred, the Butcher is Bert) but left the dialogue
mentioning the vanilla names. At the owner's request the port also renames them in text, and
gives the bosses the fork kept a Middle-earth name (owner's request, 2026-11-27; see
field-tests.md): the Skeleton King is the King of the Dead (King of the Mountains when alive),
Lachdanan is Baldor, Zhar is Alatar, Gharbad is Grishnakh, Snotspill is Snaga and the Warlord
of Blood is the Black Serpent. Monster names in the monster tables get the same treatment.

Usage: rename_characters.py <mod-txtdata-dir> <current questdat.tsv>
  Rewrites <mod>/text/textdat.tsv, <mod>/items/itemdat.tsv and the monster tables in place and
  writes <mod>/quests/questdat.tsv from the current table.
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
    # Bosses the fork kept, named by the port (owner's request).
    ('Skeleton King', 'King of the Dead'),
    ('Captain of King Leoric\'s Knights', 'Captain of the Knights of the King of the Mountains'),
    ('King Leoric\'s son', 'the King of the Mountains\' son'),
    ('our King Leoric', 'our King of the Mountains'),
    ('the good King Leoric', 'the good King of the Mountains'),
    ('The Curse of King Leoric', 'The Curse of the King of the Mountains'),
    ('King Leoric', 'the King of the Mountains'),
    ('Leoric is King', 'The King of the Mountains is King'),
    ('fall of Leoric', 'fall of the King'),
    ('as Leoric had', 'as the King had'),
    ('Leoric seemed', 'the King seemed'),
    ('Zhar the Mad', 'Alatar the Mad'),
    ('Gharbad the Weak', 'Grishnakh the Weak'),
    ('Gharbad The Weak', 'Grishnakh The Weak'),
    ('the Warlord of Blood', 'the Black Serpent'),
    ('Warlord of Blood', 'Black Serpent'),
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
    'Lachdanan': 'Baldor',
    'Gharbad': 'Grishnakh',
    'Zhar': 'Alatar',
    'Snotspill': 'Snaga',
    'Warlord': 'Serpent',
}
# Typos in the fork's own monster table.
MONSTER_NAME_FIXES = {'allen Istar': 'Fallen Istar'}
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


def rewrite_column(path, column, out_path=None, fixes=None):
    lines = open(path, encoding='utf-8', newline='').read().replace('\r\n', '\n').splitlines()
    col = lines[0].split('\t').index(column)
    out = [lines[0]]
    for line in lines[1:]:
        cols = line.split('\t')
        if col < len(cols):
            cols[col] = rename((fixes or {}).get(cols[col], cols[col]))
        out.append('\t'.join(cols))
    with open(out_path or path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')


def main(mod_dir, questdat_path):
    rewrite_column(f'{mod_dir}/text/textdat.tsv', 'txtstr')
    rewrite_column(f'{mod_dir}/items/itemdat.tsv', 'name')
    rewrite_column(f'{mod_dir}/monsters/monstdat.tsv', 'name', fixes=MONSTER_NAME_FIXES)
    rewrite_column(f'{mod_dir}/monsters/unique_monstdat.tsv', 'name')
    os.makedirs(f'{mod_dir}/quests', exist_ok=True)
    rewrite_column(questdat_path, 'qlstr', f'{mod_dir}/quests/questdat.tsv')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
