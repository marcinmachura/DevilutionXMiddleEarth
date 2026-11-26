// Dumps the Middle-earth fork's spell table as raw TSV (fork enum values, fork order).
// Built against the fork's own sources; see convert_spells.py and regenerate.sh.
#include <cstdio>

#include "spelldat.h"

using namespace devilution;

int main()
{
	// The fork only defines rows up to Bone Spirit (its Diablo spells).
	for (int i = 0; i <= SPL_BONESPIRIT; i++) {
		const SpellData &s = spelldata[i];
		std::printf("%d\t%d\t%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", i, (int)s.sName, s.sManaCost,
		    (int)s.sType, s.sNameText ? s.sNameText : "", s.sSkillText ? s.sSkillText : "", s.sBookLvl, s.sStaffLvl,
		    s.sTargeted, s.sTownSpell, s.sMinInt, (int)s.sSFX, (int)s.sMissiles[0], (int)s.sMissiles[1], (int)s.sMissiles[2],
		    s.sManaAdj, s.sMinMana, s.sStaffMin, s.sStaffMax, s.sBookCost, s.sStaffCost);
	}
	return 0;
}
