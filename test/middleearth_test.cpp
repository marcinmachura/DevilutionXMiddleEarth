/**
 * @file middleearth_test.cpp
 *
 * Checks that the Middle-earth mod's data loads through the engine's own loaders when the mod
 * is active, and that deactivating it restores the vanilla data.
 */
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <string_view>

#include "cursor.h"
#include "data/file.hpp"
#include "data/record_reader.hpp"
#include "engine/assets.hpp"
#include "cursor_defs.hpp"
#include "game_mode.hpp"
#include "items.h"
#include "mods/mod_identity.h"
#include "mods/mod_rules.h"
#include "levels/dun_tile_data.hpp"
#include "levels/town_data.h"
#include "missiles.h"
#include "monster.h"
#include "objects.h"
#include "towners.h"
#include "panels/spell_book.hpp"
#include "panels/spell_icons.hpp"
#include "tables/itemdat.h"
#include "tables/monstdat.h"
#include "tables/playerdat.hpp"
#include "tables/objdat.h"
#include "tables/spelldat.h"
#include "tables/textdat.h"
#include "tables/townerdat.hpp"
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
		LoadItemData();
		LoadItemDropAnimations();
		LoadPlayerDataFiles();
		LoadSpellData();
		LoadSpellBookLayout();
		LoadTextData();
		LoadObjectData();
		LoadTownerData();
		InitializeTristram();
		LoadModRules();
	}

	void TearDown() override
	{
		UnloadModArchives();
		ClearModIdentifiers();
		LoadMonsterData();
		LoadItemData();
		LoadItemDropAnimations();
		LoadPlayerDataFiles();
		LoadSpellData();
		LoadSpellBookLayout();
		LoadTextData();
		LoadObjectData();
		LoadTownerData();
		InitializeTristram();
		LoadModRules();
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

TEST_F(MiddleEarthTest, MorgothDoesNotEndTheGame)
{
	const MonsterData &morgoth = MonstersData[MT_DIABLO];
	EXPECT_EQ(morgoth.name, "Morgoth Bauglir");
	EXPECT_NE(morgoth.abilityFlags & MFLAG_NO_GAME_END, 0);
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
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::SkeletonKing)].mName, "King of the Dead");
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::Lachdan)].mName, "Baldor");
	EXPECT_EQ(UniqueMonstersData[static_cast<size_t>(UniqueMonsterType::WarlordOfBlood)].mName, "Black Serpent");
	EXPECT_EQ(MonstersData[MT_YFALLSP].name, "Fallen Istar"); // typo "allen Istar" in the fork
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

TEST_F(MiddleEarthTest, LoadsBaseItemsIntoEngineSlots)
{
	ASSERT_EQ(AllItemsList.size(), 168u);
	EXPECT_EQ(AllItemsList[IDI_WARRIOR].iName, "Long Knife");
	EXPECT_EQ(AllItemsList[IDI_SORCERER_DIABLO].iName, "Short Staff of Charged Bolt"); // Diablo index 5
	EXPECT_EQ(AllItemsList[IDI_LAZSTAFF].iName, "+Moria Plate+");                    // Lazarus quest item slot
	EXPECT_EQ(AllItemsList[IDI_BOOK1].iMiscId, IMISC_BOOK);                            // Diablo index 109
	// Slots the fork does not use keep their vanilla rows.
	EXPECT_EQ(AllItemsList[IDI_SORCERER].iName, "Short Staff of Mana");
}

TEST_F(MiddleEarthTest, BaseItemsDescribeTheirBuiltInEffects)
{
	const auto described = std::count_if(AllItemsList.begin(), AllItemsList.end(),
	    [](const ItemData &item) { return !item.description.empty(); });
	EXPECT_EQ(described, 34);
	EXPECT_EQ(AllItemsList[IDI_BARDSWORD].iName, "Heavy Crossbow");
	EXPECT_EQ(AllItemsList[IDI_BARDSWORD].description, "Grants Haste & Harmony");
	EXPECT_EQ(AllItemsList[IDI_GOLD].description, "");
}

TEST_F(MiddleEarthTest, ReusedHellfireSlotsAreAvailableInDiablo)
{
	const bool wasHellfire = gbIsHellfire;
	const bool wasSpawn = gbIsSpawn;
	gbIsHellfire = false;
	gbIsSpawn = false;
	EXPECT_TRUE(IsItemAvailable(IDI_LGTFORGE)); // War Helm
	EXPECT_TRUE(IsItemAvailable(IDI_OIL));      // Dwarven Shield
	EXPECT_TRUE(IsItemAvailable(IDI_AURIC));    // Elven Bow
	EXPECT_FALSE(IsItemAvailable(83));          // Blacksmith Oil is still Hellfire-only
	EXPECT_FALSE(IsItemAvailable(IDI_SORCERER));
	gbIsHellfire = wasHellfire;
	gbIsSpawn = wasSpawn;
}

TEST_F(MiddleEarthTest, SpecialItemsDropOnlyFromUniqueMonsters)
{
	const ItemData &moriaPlate = AllItemsList[IDI_LAZSTAFF];
	EXPECT_EQ(moriaPlate.dropRate, 0);
	EXPECT_EQ(moriaPlate.uniqueDropRate, 1);
	// Every Middle-earth row sets the unique rate explicitly; no row inherits the vanilla rule.
	EXPECT_EQ(AllItemsList[IDI_GOLD].uniqueDropRate, 1);
	EXPECT_EQ(AllItemsList[IDI_SORCERER].uniqueDropRate, -1); // unused vanilla slot
}

TEST_F(MiddleEarthTest, NoHealWeaponsCarryTheirPower)
{
	int noHeal = 0;
	for (const ItemData &item : AllItemsList) {
		if (HasAnyOf(item.iFlags, ItemSpecialEffect::NoHealOnMonsters))
			++noHeal;
	}
	EXPECT_EQ(noHeal, 2); // +Morgul Knife+ and Elven Blade
}

TEST_F(MiddleEarthTest, LoadsAffixesAndUniqueItems)
{
	EXPECT_EQ(ItemPrefixes.size(), 83u);
	EXPECT_EQ(ItemSuffixes.size(), 95u);
	ASSERT_EQ(UniqueItems.size(), 89u);
	// Quest uniques keep their engine slots but carry Middle-earth items.
	EXPECT_EQ(UniqueItems[UITEM_OPTAMULET].UIName, "Phial of Galadriel");
	EXPECT_EQ(UniqueItems[UITEM_CLEAVER].UIName, "Tuor's Mail of Vinyamar");

	int withCursor = 0;
	int infravision = 0;
	for (const UniqueItem &unique : UniqueItems) {
		if (unique.UICurs != ICURS_DEFAULT)
			++withCursor;
		for (int i = 0; i < unique.UINumPL; ++i) {
			if (unique.powers[i].type == IPL_INFRAVISION)
				++infravision;
		}
	}
	EXPECT_EQ(withCursor, 22); // the fork's IPL_INVCURS powers
	EXPECT_GT(infravision, 0);
}

TEST_F(MiddleEarthTest, EveryUniqueItemHasABaseItem)
{
	for (const UniqueItem &unique : UniqueItems) {
		const bool found = std::any_of(AllItemsList.begin(), AllItemsList.end(),
		    [&unique](const ItemData &item) { return item.iItemId == unique.UIItemId; });
		EXPECT_TRUE(found) << unique.UIName;
	}
}

TEST_F(MiddleEarthTest, DropAnimationsAreOverridden)
{
	EXPECT_EQ(ItemCAnimTbl[22], 0); // armor2 in the fork, a potion animation in vanilla
	EXPECT_EQ(ItemCAnimTbl[254], 14); // larmor; the vanilla table ends at 228
}

TEST_F(MiddleEarthTest, ItemCursorsExistInTheModCursorSheet)
{
	LoadCoreArchives();
	LoadGameArchives();
	if (!HaveMainData())
		GTEST_SKIP() << "MPQ assets (spawn.mpq or DIABDAT.MPQ) not found";
	const std::string_view mods[] = { "middleearth" };
	LoadModArchives(mods);

	InitCursor();
	for (const ItemData &item : AllItemsList) {
		if (item.iCurs == ICURS_DEFAULT)
			continue;
		const ClxSprite sprite = GetInvItemSprite(item.iCurs + CURSOR_FIRSTITEM);
		EXPECT_GT(sprite.width(), 0) << item.iName;
		EXPECT_GT(sprite.height(), 0) << item.iName;
	}
	for (const UniqueItem &unique : UniqueItems) {
		if (unique.UICurs == ICURS_DEFAULT)
			continue;
		EXPECT_GT(GetInvItemSprite(unique.UICurs + CURSOR_FIRSTITEM).width(), 0) << unique.UIName;
	}
	EXPECT_EQ(GetInvItemSprite(238 + 1).width(), 56); // frames the fork listed with width 0
	FreeCursor();
}

TEST_F(MiddleEarthTest, ClassesUseMiddleEarthAttributes)
{
	const ClassAttributes &warrior = GetClassAttributes(HeroClass::Warrior);
	EXPECT_EQ(warrior.baseStr, 30);
	EXPECT_EQ(warrior.baseMag, 0);
	EXPECT_EQ(warrior.baseVit, 30);
	EXPECT_EQ(warrior.maxStr, 255);
	EXPECT_EQ(warrior.maxVit, 120);
	const ClassAttributes &rogue = GetClassAttributes(HeroClass::Rogue);
	EXPECT_EQ(rogue.baseDex, 35);
	EXPECT_EQ(rogue.maxDex, 255);
	const ClassAttributes &sorcerer = GetClassAttributes(HeroClass::Sorcerer);
	EXPECT_EQ(sorcerer.baseStr, 0);
	EXPECT_EQ(sorcerer.baseMag, 40);
	EXPECT_EQ(sorcerer.maxStr, 5);
}

TEST_F(MiddleEarthTest, ThunderAndEscapeSpells)
{
	ASSERT_EQ(SpellsData.size(), 37u);
	const SpellData &thunder = GetSpellData(SpellID::Rage);
	EXPECT_EQ(thunder.sNameText, "Thunder");
	EXPECT_EQ(thunder.type(), MagicType::Lightning);
	for (const MissileID missile : thunder.sMissiles)
		EXPECT_EQ(missile, MissileID::LightningControl);
	EXPECT_EQ(GetSpellIconFrame(SpellID::Rage), 18);
	EXPECT_EQ(GetSpellFromSpellPage(2, 4), SpellID::Rage); // where Flame Wave was

	const SpellData &escape = GetSpellData(SpellID::Phasing);
	EXPECT_EQ(escape.sNameText, "Escape");
	EXPECT_EQ(escape.staffCost(), 3000); // needs more than 8 bits of tens
	EXPECT_EQ(escape.sMissiles[0], MissileID::TownPortal);
	EXPECT_EQ(escape.sMissiles[1], MissileID::Teleport);
}

TEST_F(MiddleEarthTest, ThunderShowsTheDamageOfItsThreeBolts)
{
	Players.resize(1);
	MyPlayerId = 0;
	MyPlayer = &Players[MyPlayerId];
	*MyPlayer = {};
	MyPlayer->setCharacterLevel(10);
	const DamageRange thunder = GetDamageAmt(SpellID::Rage, 1);
	EXPECT_EQ(thunder.min, 6);
	EXPECT_EQ(thunder.max, 36);
	const DamageRange lightning = GetDamageAmt(SpellID::Lightning, 1);
	EXPECT_EQ(lightning.min, 2);
	EXPECT_EQ(lightning.max, 12);
}

TEST_F(MiddleEarthTest, DialogueUsesMiddleEarthNames)
{
	EXPECT_EQ(Speeches[TEXT_VILE4].txtstr, "Sauron the Abhorred");
	EXPECT_EQ(Speeches[TEXT_VILE1].txtstr, "Morgoth Bauglir and his servant Sauron the Abhorred");
	EXPECT_EQ(Speeches[TEXT_STORY10].txtstr, "Azmodan and Belial");
}

TEST_F(MiddleEarthTest, BarrelsAreUrns)
{
	Object barrel {};
	barrel._otype = OBJ_BARREL;
	EXPECT_EQ(barrel.name().str(), "Urn");
	Object bookcase {};
	bookcase._otype = OBJ_BOOKCASEL;
	EXPECT_EQ(bookcase.name().str(), "Bookcase"); // built-in name, new graphics
}

TEST_F(MiddleEarthTest, CharactersUseMiddleEarthNames)
{
	EXPECT_EQ(GetPlayerDataForClass(HeroClass::Warrior).className, "Dunadan");
	EXPECT_EQ(GetPlayerDataForClass(HeroClass::Rogue).className, "Noldo");
	EXPECT_EQ(GetPlayerDataForClass(HeroClass::Sorcerer).className, "Istar");

	const auto find = [](_talker_id type) {
		return *std::find_if(TownersDataEntries.begin(), TownersDataEntries.end(),
		    [type](const TownerDataEntry &entry) { return entry.type == type; });
	};
	EXPECT_EQ(find(TOWN_SMITH).name, "Celebrimbor of Eregion");
	EXPECT_EQ(find(TOWN_STORY).name, "Gandalf the Grey");
	EXPECT_EQ(find(TOWN_WITCH).name, "Galadriel");
	EXPECT_EQ(GetTownerShortName(TOWN_SMITH), "Celebrimbor");
	EXPECT_EQ(GetTownerShortName(TOWN_PEGBOY), "Gollum");
}

TEST_F(MiddleEarthTest, DialogueUsesMiddleEarthNpcNames)
{
	for (const Speech &speech : Speeches) {
		for (const std::string_view name : { "Griswold", "Pepin", "Ogden", "Cain", "Farnham", "Adria", "Gillian", "Wirt", "Lazarus", "Diablo", "Butcher", "Leoric", "Skeleton King", "Lachdanan", "Zhar", "Gharbad", "Snotspill", "Warlord" })
			EXPECT_EQ(speech.txtstr.find(name), std::string::npos) << name << " in: " << speech.txtstr.substr(0, 60);
	}
	EXPECT_EQ(AllItemsList[IDI_GRISWOLD].iName, "Celebrimbor's Edge");
}

TEST_F(MiddleEarthTest, TristramUsesMiddleEarthLayout)
{
	const auto witch = std::find_if(TownersDataEntries.begin(), TownersDataEntries.end(),
	    [](const TownerDataEntry &entry) { return entry.type == TOWN_WITCH; });
	ASSERT_NE(witch, TownersDataEntries.end());
	EXPECT_EQ(witch->position, Point(43, 66));

	GetTownRegistry().SetCurrentTown(TristramTownId);
	EXPECT_EQ(GetPortalTownPosition(0), Point(57, 67));
	EXPECT_EQ(GetPortalTownPosition(3), Point(64, 74));
	const std::string *hell = GetTownWarpLabel(DTYPE_HELL);
	ASSERT_NE(hell, nullptr);
	EXPECT_EQ(*hell, "To the Pits of Angband");
}

TEST_F(MiddleEarthTest, IsMultiplayerAndDiabloOnlyWithFastBows)
{
	const ModRules &rules = GetModRules();
	EXPECT_TRUE(rules.multiplayerOnly);
	EXPECT_TRUE(rules.diabloOnly);
	EXPECT_TRUE(rules.rangedAttackSpeedFromAllFlags);
}

TEST_F(MiddleEarthTest, GaladrielIsInTown)
{
	LoadCoreArchives();
	LoadGameArchives();
	if (!HaveMainData())
		GTEST_SKIP() << "MPQ assets (spawn.mpq or DIABDAT.MPQ) not found";
	const std::string_view mods[] = { "middleearth" };
	LoadModArchives(mods);
	GetTownRegistry().SetCurrentTown(TristramTownId);

	InitTowners();
	const auto witch = std::find_if(Towners.begin(), Towners.end(),
	    [](const Towner &towner) { return towner._ttype == TOWN_WITCH; });
	ASSERT_NE(witch, Towners.end());
	EXPECT_EQ(witch->position, Point(43, 66));
	EXPECT_EQ(witch->name, "Galadriel");
	EXPECT_EQ(dMonster[43][66], static_cast<int16_t>(witch - Towners.begin() + 1));
	FreeTownerGFX();
}

TEST_F(MiddleEarthTest, EtherealizeMakesThePlayerImmuneForATime)
{
	LoadMissileData();
	Players.resize(1);
	MyPlayerId = 0;
	MyPlayer = &Players[MyPlayerId];
	*MyPlayer = {};
	MyPlayer->setCharacterLevel(10);
	Missiles.clear();

	Missile *missile = AddMissile({ 10, 10 }, { 10, 10 }, Direction::South, MissileID::Etherealize, TARGET_MONSTERS, *MyPlayer, 0, 2);
	ASSERT_NE(missile, nullptr);
	EXPECT_EQ(missile->duration, 101); // 80, +1/8 per spell level (as in the fork)
	EXPECT_TRUE(HasAnyOf(MyPlayer->_pSpellFlags, SpellFlag::Etherealize));

	// Recasting renews the running effect.
	missile->duration = 5;
	AddMissile({ 10, 10 }, { 10, 10 }, Direction::South, MissileID::Etherealize, TARGET_MONSTERS, *MyPlayer, 0, 2);
	EXPECT_EQ(missile->duration, 101);

	missile->duration = 2;
	ProcessEtherealize(*missile);
	EXPECT_TRUE(HasAnyOf(MyPlayer->_pSpellFlags, SpellFlag::Etherealize));
	ProcessEtherealize(*missile);
	EXPECT_FALSE(HasAnyOf(MyPlayer->_pSpellFlags, SpellFlag::Etherealize));
	EXPECT_TRUE(missile->_miDelFlag);
	Missiles.clear();
}

TEST_F(MiddleEarthTest, PackedModAllowsMultiplayer)
{
	bool packed = false;
	for (const ModIdentifier &mod : ActiveModIdentifiers)
		packed = packed || mod.name == "middleearth";
	if (!packed)
		GTEST_SKIP() << "mods/middleearth.mpq not built (smpq missing); the loose folder is in use";
	EXPECT_FALSE(HasLooseLogicAssets());
	EXPECT_NE(GetActiveModsFingerprint(), (std::array<uint8_t, 3> {}));
}

TEST_F(MiddleEarthTest, ObjectAndSoundFilesExist)
{
	LoadCoreArchives();
	LoadGameArchives();
	if (!HaveMainData())
		GTEST_SKIP() << "MPQ assets (spawn.mpq or DIABDAT.MPQ) not found";
	const std::string_view mods[] = { "middleearth" };
	LoadModArchives(mods);

	for (const char *file : { "objects\\book1.cel", "objects\\bshelf.cel", "objects\\urn.cel", "objects\\barrelex.cel", "missiles\\ethrshld.cl2" })
		EXPECT_TRUE(FindAsset(file).ok()) << file;

	constexpr std::string_view Filename = "txtdata\\sound\\effects.tsv";
	DataFile dataFile = DataFile::loadOrDie(Filename);
	dataFile.skipHeaderOrDie(Filename);
	int checked = 0;
	for (DataFileRecord record : dataFile) {
		RecordReader reader { record, Filename };
		std::string id;
		std::string flags;
		std::string path;
		reader.readString("id", id);
		reader.readString("flags", flags);
		reader.readString("path", path);
		if (id.starts_with("Accessibility"))
			continue; // DevilutionX's own sounds, shipped in devilutionx.mpq
		EXPECT_TRUE(FindAsset(path).ok()) << id << ": " << path;
		++checked;
	}
	EXPECT_GT(checked, 800);
}

TEST(MiddleEarthInactive, VanillaItemsHaveNoDescriptions)
{
	LoadItemData();
	for (const ItemData &item : AllItemsList)
		EXPECT_EQ(item.description, "") << item.iName;
}

TEST(MiddleEarthInactive, VanillaHasNoModRules)
{
	LoadModRules();
	const ModRules &rules = GetModRules();
	EXPECT_FALSE(rules.multiplayerOnly);
	EXPECT_FALSE(rules.diabloOnly);
	EXPECT_FALSE(rules.rangedAttackSpeedFromAllFlags);
}

TEST(MiddleEarthInactive, VanillaItemDataIsUnchanged)
{
	UnloadModArchives();
	ClearModIdentifiers();
	LoadItemData();
	LoadItemDropAnimations();

	EXPECT_EQ(AllItemsList[IDI_WARRIOR].iName, "Short Sword");
	LoadPlayerDataFiles();
	EXPECT_EQ(GetClassAttributes(HeroClass::Warrior).baseMag, 10);
	EXPECT_EQ(GetClassAttributes(HeroClass::Sorcerer).baseStr, 15);
	EXPECT_EQ(GetPlayerDataForClass(HeroClass::Warrior).className, "Warrior");
	LoadSpellData();
	LoadSpellBookLayout();
	EXPECT_EQ(GetSpellData(SpellID::Rage).sNameText, "Rage");
	EXPECT_EQ(GetSpellData(SpellID::Phasing).sMissiles[2], MissileID::Null);
	EXPECT_EQ(GetSpellFromSpellPage(2, 4), SpellID::FlameWave);
	for (const SpellData &spell : SpellsData)
		EXPECT_EQ(spell.iconFrame, -1) << spell.sNameText;
	LoadTextData();
	LoadObjectData();
	InitializeTristram();
	EXPECT_NE(Speeches[TEXT_VILE4].txtstr, "Sauron the Abhorred");
	for (const ObjectData &object : AllObjects)
		EXPECT_TRUE(object.name.empty());
	GetTownRegistry().SetCurrentTown(TristramTownId);
	EXPECT_EQ(GetPortalTownPosition(0), Point(57, 40));
	EXPECT_EQ(GetTownWarpLabel(DTYPE_HELL), nullptr);
	for (const ItemData &item : AllItemsList) {
		EXPECT_EQ(item.uniqueDropRate, -1) << item.iName;
		EXPECT_FALSE(item.diabloAvailable.has_value()) << item.iName;
		EXPECT_FALSE(HasAnyOf(item.iFlags, ItemSpecialEffect::NoHealOnMonsters)) << item.iName;
	}
	const bool wasHellfire = gbIsHellfire;
	gbIsHellfire = false;
	EXPECT_FALSE(IsItemAvailable(IDI_LGTFORGE));
	gbIsHellfire = wasHellfire;
	EXPECT_EQ(ItemCAnimTbl[22], 38);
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
		EXPECT_EQ(monster.abilityFlags & MFLAG_NO_GAME_END, 0) << monster.name;
	}
	EXPECT_TRUE(GetActiveModSaveExtension().empty());
}

} // namespace
