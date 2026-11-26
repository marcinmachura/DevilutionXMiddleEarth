// Dumps the Middle-earth fork's item tables (base items; or "prefix", "suffix", "unique") as raw TSV (fork enum values, fork order).
// Built against the fork's own sources; see convert_items.py and regenerate.sh.
#include <cstdio>
#include <string_view>

#include "itemdat.h"

using namespace devilution;

namespace {

void DumpAffixes(const PLStruct *affixes)
{
	for (int i = 0; affixes[i].power.type != IPL_INVALID || affixes[i].PLName[0] != '\0'; i++) {
		const PLStruct &a = affixes[i];
		std::printf("%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", i, a.PLName, (int)a.power.type, a.power.param1,
		    a.power.param2, a.PLMinLvl, (int)a.PLIType, (int)a.PLGOE, a.PLDouble, a.PLOk, a.minVal, a.maxVal, a.multVal);
	}
}

void DumpUniques()
{
	for (int i = 0; UniqueItems[i].UIItemId != UITYPE_INVALID; i++) {
		const UniqueItem &u = UniqueItems[i];
		std::printf("%d\t%s\t%d\t%d\t%d\t%d", i, u.UIName, (int)u.UIItemId, u.UIMinLvl, u.UINumPL, u.UIValue);
		for (const ItemPower &p : u.powers)
			std::printf("\t%d\t%d\t%d", (int)p.type, p.param1, p.param2);
		std::printf("\n");
	}
}

} // namespace

int main(int argc, char **argv)
{
	const std::string_view mode = argc > 1 ? argv[1] : "";
	if (mode == "prefix") {
		DumpAffixes(ItemPrefixes);
		return 0;
	}
	if (mode == "suffix") {
		DumpAffixes(ItemSuffixes);
		return 0;
	}
	if (mode == "unique") {
		DumpUniques();
		return 0;
	}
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
