/**
 * @file middleearth_test.cpp
 *
 * Checks that the Middle-earth mod's data loads through the engine's own loaders when the mod
 * is active, and that deactivating it restores the vanilla data.
 */
#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "engine/assets.hpp"
#include "mods/mod_identity.h"
#include "monster.h"
#include "tables/monstdat.h"
#include "utils/str_cat.hpp"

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

TEST_F(MiddleEarthTest, LoadsUniqueMonstersIntoEngineSlots)
{
	ASSERT_EQ(UniqueMonstersData.size(), 100u);
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::Lazarus)].mName, "Sauron the Abhorred");
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::Butcher)].mName, "Bert");
	// Hellfire's reserved special slots keep their own records.
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::HorkDemon)].mName, "Hork Demon");
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::NaKrul)].mName, "Na-Krul");
	// The fork's first random unique follows them.
	EXPECT_EQ(UniqueMonstersData[13].mName, "Skulleater");
}

TEST_F(MiddleEarthTest, UniqueMonstersUseExplicitDifficultyLevels)
{
	Monster king {};
	king.uniqueType = UniqueMonsterType::SkeletonKing;
	EXPECT_EQ(king.level(DIFF_NORMAL), 16u);
	EXPECT_EQ(king.level(DIFF_NIGHTMARE), 31u);
	EXPECT_EQ(king.level(DIFF_HELL), 46u);
}

// Every monster that can spawn in Diablo's 16 dungeon levels must have all of the sprite and
// sound files the engine loads for it; a missing file is a fatal level-load error.
TEST_F(MiddleEarthTest, SpawnableMonstersHaveAllAssets)
{
	LoadCoreArchives();
	LoadGameArchives();
	if (!HaveMainData())
		GTEST_SKIP() << "MPQ assets (spawn.mpq or DIABDAT.MPQ) not found";
	// Re-register the mod above the archives that were just loaded.
	const std::string_view mods[] = { "middleearth" };
	LoadModArchives(mods);

	constexpr char AnimLetters[] = "nwahds";
	constexpr const char *SoundPrefixes[] = { "a", "h", "d", "s" };
	int checked = 0;
	for (const MonsterData &monster : MonstersData) {
		if (monster.availability == MonsterAvailability::Never || monster.minDunLvl > 16)
			continue;
		++checked;
		const size_t numAnims = monster.hasSpecial ? 6 : 5; // as GetNumAnims() in monster.cpp
		for (size_t i = 0; i < numAnims; ++i) {
			if (!monster.hasAnim(i))
				continue;
			const std::string path = StrCat("monsters\\", monster.spritePath(), std::string_view(&AnimLetters[i], 1), ".cl2");
			EXPECT_TRUE(FindAsset(path).ok()) << monster.name << ": " << path;
		}
		for (const char *prefix : SoundPrefixes) {
			if (prefix[0] == 's' && !monster.hasSpecialSound)
				continue;
			for (int j = 1; j <= 2; ++j) {
				const std::string path = StrCat("monsters\\", monster.soundPath(), prefix, j, ".wav");
				EXPECT_TRUE(FindAsset(path).ok()) << monster.name << ": " << path;
			}
		}
	}
	EXPECT_GT(checked, 100);

	for (const MonsterData &monster : MonstersData) {
		if (monster.availability == MonsterAvailability::Never || monster.minDunLvl > 16 || monster.trnFile.empty())
			continue;
		const std::string path = StrCat("monsters\\", monster.trnFile, ".trn");
		EXPECT_TRUE(FindAsset(path).ok()) << monster.name << ": " << path;
	}
	for (const UniqueMonsterData &unique : UniqueMonstersData) {
		if (unique.mTrnName.empty())
			continue;
		const std::string path = StrCat("monsters\\monsters\\", unique.mTrnName, ".trn");
		EXPECT_TRUE(FindAsset(path).ok()) << unique.mName << ": " << path;
	}
}

TEST(MiddleEarthInactive, VanillaUniqueLevelsAreDerived)
{
	UnloadModArchives();
	ClearModIdentifiers();
	LoadMonsterData();

	Monster gharbad {};
	gharbad.uniqueType = UniqueMonsterType::Garbud;
	ASSERT_EQ(UniqueMonstersData[0].mlevel, 4);
	EXPECT_EQ(gharbad.level(DIFF_NORMAL), 8u);
	EXPECT_EQ(gharbad.level(DIFF_NIGHTMARE), 23u);
	EXPECT_EQ(gharbad.level(DIFF_HELL), 38u);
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
