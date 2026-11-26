// Dumps the Middle-earth fork's base item table as raw TSV (fork enum values, fork order).
// Built against the fork's own sources; see convert_items.py and regenerate.sh.
#include <cstdio>

#include "itemdat.h"

using namespace devilution;

int main()
{
	// The table ends with a row whose name is nullptr.
	for (int i = 0; AllItemsList[i].iName != nullptr; i++) {
		const ItemData &d = AllItemsList[i];
		std::printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%d\t%d\t%d\t%u\n", i, d.iRnd, d.iMonstDropRate,
		    d.iUMonstDropRate, (int)d.iClass, (int)d.iLoc, (int)d.iCurs, (int)d.itype, (int)d.iItemId, d.iName,
		    d.iSName ? d.iSName : "", d.iMinMLvl, d.iDurability, d.iMinDam, d.iMaxDam, d.iMinAC, d.iMaxAC, d.iMinStr, d.iMinMag,
		    d.iMinDex, (unsigned)d.iFlags, (int)d.iMiscId, (int)d.iSpell, d.iUsable, (unsigned)d.iValue);
	}
	return 0;
}
