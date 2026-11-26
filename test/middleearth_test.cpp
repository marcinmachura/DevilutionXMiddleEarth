/**
 * @file middleearth_test.cpp
 *
 * Checks that the Middle-earth mod's data loads through the engine's own loaders when the mod
 * is active, and that deactivating it restores the vanilla data.
 */
#include <gtest/gtest.h>

#include <string_view>

#include "engine/assets.hpp"
#include "mods/mod_identity.h"
#include "monster.h"
#include "tables/monstdat.h"

using namespace devilution;

namespace {

class MiddleEarthTest : public ::testing::Test {
protected:
	void SetUp() override
	{
		const std::string_view mods[] = { "middleearth" };
		LoadModArchives(mods);
		LoadMonsterData();
	}

	void TearDown() override
	{
		UnloadModArchives();
		ClearModIdentifiers();
		LoadMonsterData();
	}
};

TEST_F(MiddleEarthTest, UsesItsOwnSaveNamespace)
{
	EXPECT_EQ(GetActiveModSaveExtension(), "mesv");
}

TEST_F(MiddleEarthTest, LoadsAllBaseMonsterSlots)
{
	ASSERT_EQ(MonstersData.size(), static_cast<size_t>(NUM_DEFAULT_MTYPES));

	const MonsterData &spider = MonstersData[MT_YZOMBIE];
	EXPECT_EQ(spider.name, "Huge Spider");
	EXPECT_EQ(spider.minDunLvl, 9);
	EXPECT_EQ(spider.maxDunLvl, 10);
	EXPECT_EQ(spider.hitPointsMinimum, 70);
	EXPECT_EQ(spider.hitPointsMaximum, 100);
	EXPECT_EQ(spider.exp, 1750);
	EXPECT_NE(spider.abilityFlags & MFLAG_LIFESTEAL, 0);
	EXPECT_EQ(spider.reducePlayerMaxHP, 0); // the fork removed Black Death's drain from this slot
	for (const int8_t rate : spider.rate)
		EXPECT_EQ(rate, 1);
}

TEST_F(MiddleEarthTest, SkeletonKingDoesNotDrainLife)
{
	const MonsterData &king = MonstersData[MT_SKING];
	EXPECT_NE(king.abilityFlags & MFLAG_NOLIFESTEAL, 0);
	EXPECT_EQ(king.abilityFlags & MFLAG_LIFESTEAL, 0);
}

TEST_F(MiddleEarthTest, StoneCurseImmunityIsLoaded)
{
	int immune = 0;
	for (const MonsterData &monster : MonstersData) {
		if ((monster.resistance & IMMUNE_STONECURSE) != 0)
			++immune;
	}
	EXPECT_GT(immune, 0);
}

TEST(MiddleEarthInactive, VanillaMonsterDataIsUnchanged)
{
	UnloadModArchives();
	ClearModIdentifiers();
	LoadMonsterData();

	const MonsterData &blackDeath = MonstersData[MT_YZOMBIE];
	EXPECT_EQ(blackDeath.name, "Black Death");
	EXPECT_EQ(blackDeath.reducePlayerMaxHP, 1);
	for (const MonsterData &monster : MonstersData) {
		EXPECT_EQ(monster.abilityFlags & MFLAG_LIFESTEAL, 0) << monster.name;
		EXPECT_EQ(monster.resistance & IMMUNE_STONECURSE, 0) << monster.name;
	}
	EXPECT_TRUE(GetActiveModSaveExtension().empty());
}

} // namespace
