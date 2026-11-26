// Dumps the Middle-earth fork's monster tables as raw TSV (fork units, fork enum order).
// Built against the fork's own sources so values are exact; see convert_monsters.py.
#include <cstdio>
#include "monstdat.h"

using namespace devilution;

int main()
{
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
