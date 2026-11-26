// Dumps the Middle-earth fork's monster tables (pass "unique" for unique monsters) as raw TSV (fork units, fork enum order).
// Built against the fork's own sources so values are exact; see convert_monsters.py.
#include <cstdio>
#include <string_view>
#include "monstdat.h"

using namespace devilution;

int main(int argc, char **argv)
{
	if (argc > 1 && std::string_view(argv[1]) == "unique") {
		for (int i = 0; UniqueMonstersData[i].mtype != MT_INVALID; i++) {
			const UniqueMonsterData &u = UniqueMonstersData[i];
			std::printf("%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", i, (int)u.mtype, u.mName,
			    u.mTrnName ? u.mTrnName : "", u.mlevel, u.mmaxhp, (int)u.mAi, u.mint, u.mMinDamage, u.mMaxDamage,
			    (unsigned)u.mMagicRes, (int)u.monsterPack, u.customToHit, u.customArmorClass, u.mlevelNorm, u.mlevelNM,
			    u.mlevelHell, (int)u.mtalkmsg);
		}
		return 0;
	}
	for (int i = 0; i < NUM_MTYPES; i++) {
		const MonsterData &m = MonstersData[i];
		std::printf("%d\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d", i, m.mName, m.GraphicType ? m.GraphicType : "", m.sndfile ? m.sndfile : "",
		    m.TransFile ? m.TransFile : "", m.width, m.mImage, m.has_special, m.snd_special, m.has_trans);
		for (int f : m.Frames) std::printf("\t%d", f);
		for (int r : m.Rate) std::printf("\t%d", r);
		std::printf("\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%u\t%d\t%u\t%u\t%d\n",
		    m.mMinDLvl, m.mMaxDLvl, m.mLevel, m.mMinHP, m.mMaxHP, (int)m.mAi, (unsigned)m.mFlags, m.mInt, m.mHit, m.mAFNum,
		    m.mMinDamage, m.mMaxDamage, m.mHit2, m.mAFNum2, m.mMinDamage2, m.mMaxDamage2, m.mArmorClass, (int)m.mMonstClass,
		    (unsigned)m.mMagicRes, (unsigned)m.mMagicRes2, m.mSelFlag, (unsigned)m.mTreasure, (unsigned)m.mExp, (int)MonstAvailTbl[i]);
	}
	return 0;
}
