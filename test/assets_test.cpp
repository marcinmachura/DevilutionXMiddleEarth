#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <string_view>
#include <string>
#include <vector>

#include "engine/assets.hpp"
#include "mods/mod_identity.h"
#include "utils/file_util.h"
#include "utils/paths.h"

using namespace devilution;

namespace {

class HasLooseLogicAssetsTest : public ::testing::Test {
protected:
	void SetUp() override
	{
		savedOverridePaths_ = OverridePaths;
		savedAssetsPath_ = paths::AssetsPath();
		OverridePaths.clear();

		const auto *testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		root_ = std::string("Test_") + testInfo->test_suite_name() + "_" + testInfo->name() + DIRECTORY_SEPARATOR_STR;
		assetsRoot_ = root_ + "fake_assets" DIRECTORY_SEPARATOR_STR;

		// A fake `/assets` directory providing the canonical assets that loose files can shadow.
		CreateFileAt(assetsRoot_ + "levels" DIRECTORY_SEPARATOR_STR "l1data" DIRECTORY_SEPARATOR_STR "l1.sol");
		CreateFileAt(assetsRoot_ + "txtdata" DIRECTORY_SEPARATOR_STR "towners" DIRECTORY_SEPARATOR_STR "towners.tsv");
		paths::SetAssetsPath(assetsRoot_);
	}

	void TearDown() override
	{
		for (const std::string &file : createdFiles_)
			RemoveFile(file.c_str());
		OverridePaths = savedOverridePaths_;
		paths::SetAssetsPath(savedAssetsPath_);
	}

	// Creates an empty file in the override root, creating parent directories as needed.
	void CreateFile(const std::string &relativePath)
	{
		CreateFileAt(root_ + relativePath);
	}

	std::string root_;

private:
	void CreateFileAt(const std::string &path)
	{
		const std::string dir { Dirname(path) };
		RecursivelyCreateDir(dir.c_str());
		FILE *file = OpenFile(path.c_str(), "wb");
		ASSERT_NE(file, nullptr);
		std::fclose(file);
		createdFiles_.push_back(path);
	}

	std::string assetsRoot_;
	std::vector<std::string> savedOverridePaths_;
	std::string savedAssetsPath_;
	std::vector<std::string> createdFiles_;
};

TEST_F(HasLooseLogicAssetsTest, NoOverridePaths)
{
	EXPECT_FALSE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, OnlyNonLogicFiles)
{
	CreateFile("readme.txt");
	CreateFile("sub" DIRECTORY_SEPARATOR_STR "sprite.clx");
	CreateFile("tsv"); // Extension-less name shorter than the extensions being matched.
	OverridePaths.push_back(root_);
	EXPECT_FALSE(HasLooseLogicAssets());
}

#ifndef UNPACKED_MPQS
TEST_F(HasLooseLogicAssetsTest, LuaModEntryPoint)
{
	CreateFile("lua" DIRECTORY_SEPARATOR_STR "mods" DIRECTORY_SEPARATOR_STR "cheat" DIRECTORY_SEPARATOR_STR "init.lua");
	OverridePaths.push_back(root_);
	EXPECT_TRUE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, LuaOutsideLuaNamespaceIsInert)
{
	// The game only requests lua modules under `lua\`, so this file can never be loaded.
	CreateFile("cheat.lua");
	OverridePaths.push_back(root_);
	EXPECT_FALSE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, TsvShadowingExistingAsset)
{
	CreateFile("txtdata" DIRECTORY_SEPARATOR_STR "towners" DIRECTORY_SEPARATOR_STR "towners.tsv");
	OverridePaths.push_back(root_);
	EXPECT_TRUE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, SolShadowingExistingAsset)
{
	CreateFile("levels" DIRECTORY_SEPARATOR_STR "l1data" DIRECTORY_SEPARATOR_STR "l1.sol");
	OverridePaths.push_back(root_);
	EXPECT_TRUE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, BackupDirectoryIsInert)
{
	// A renamed directory does not shadow any asset the game requests.
	CreateFile("levels.bak" DIRECTORY_SEPARATOR_STR "l1data" DIRECTORY_SEPARATOR_STR "l1.sol");
	OverridePaths.push_back(root_);
	EXPECT_FALSE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, UppercaseLuaIsFlagged)
{
	CreateFile("LUA" DIRECTORY_SEPARATOR_STR "MODS" DIRECTORY_SEPARATOR_STR "CHEAT" DIRECTORY_SEPARATOR_STR "INIT.LUA");
	OverridePaths.push_back(root_);
	EXPECT_TRUE(HasLooseLogicAssets());
}

TEST_F(HasLooseLogicAssetsTest, InactiveLooseModsAreInert)
{
	// Inactive loose mods under `mods/` are not override roots and their paths are never
	// requested relative to the pref path. Active loose mods get their own override root,
	// under which their lua files sit at `lua/mods/<name>/...` and are caught by the lua rule.
	CreateFile("mods" DIRECTORY_SEPARATOR_STR "inactive" DIRECTORY_SEPARATOR_STR "lua" DIRECTORY_SEPARATOR_STR "mods" DIRECTORY_SEPARATOR_STR "inactive" DIRECTORY_SEPARATOR_STR "init.lua");
	OverridePaths.push_back(root_);
	EXPECT_FALSE(HasLooseLogicAssets());
}

// Loads a single loose-directory-only mod from a temporary base/pref path and returns the
// resulting save extension. `manifest` is written as the mod's manifest.ini unless nullptr.
class LooseModSaveNamespaceTest : public ::testing::Test {
protected:
	void SetUp() override
	{
		savedOverridePaths_ = OverridePaths;
		savedBasePath_ = paths::BasePath();
		savedPrefPath_ = paths::PrefPath();
		const auto *testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		root_ = std::string("Test_") + testInfo->test_suite_name() + "_" + testInfo->name() + DIRECTORY_SEPARATOR_STR;
		modDir_ = root_ + "mods" DIRECTORY_SEPARATOR_STR "melooseprobe" DIRECTORY_SEPARATOR_STR;
		RecursivelyCreateDir(modDir_.c_str());
		paths::SetBasePath(root_);
		paths::SetPrefPath(root_);
	}

	void TearDown() override
	{
		UnloadModArchives();
		ClearModIdentifiers();
		RemoveFile(manifestPath().c_str());
		OverridePaths = savedOverridePaths_;
		paths::SetBasePath(savedBasePath_);
		paths::SetPrefPath(savedPrefPath_);
	}

	std::string manifestPath() const { return modDir_ + "manifest.ini"; }

	std::string LoadWithManifest(const char *manifest)
	{
		if (manifest != nullptr) {
			FILE *file = OpenFile(manifestPath().c_str(), "wb");
			EXPECT_NE(file, nullptr);
			if (file != nullptr) {
				std::fwrite(manifest, 1, std::strlen(manifest), file);
				std::fclose(file);
			}
		}
		const std::string_view mods[] = { "melooseprobe" };
		LoadModArchives(mods);
		return std::string(GetActiveModSaveExtension());
	}

private:
	std::string root_;
	std::string modDir_;
	std::vector<std::string> savedOverridePaths_;
	std::string savedBasePath_;
	std::string savedPrefPath_;
};

TEST_F(LooseModSaveNamespaceTest, DeclaredExtensionIsUsed)
{
	EXPECT_EQ(LoadWithManifest("[mod]\nname=Probe\nsaveExtension=mesv\n"), "mesv");
	ASSERT_EQ(ActiveLooseMods.size(), 1u);
	EXPECT_EQ(ActiveLooseMods[0].name, "melooseprobe");
}

TEST_F(LooseModSaveNamespaceTest, MissingManifestUsesModNamespace)
{
	EXPECT_EQ(LoadWithManifest(nullptr), "msv");
}

TEST_F(LooseModSaveNamespaceTest, EmptyManifestUsesModNamespace)
{
	EXPECT_EQ(LoadWithManifest(""), "msv");
}

TEST_F(LooseModSaveNamespaceTest, MalformedManifestUsesModNamespace)
{
	EXPECT_EQ(LoadWithManifest("\x01\x02 not an ini [[[\nsaveExtension\n"), "msv");
}

TEST_F(LooseModSaveNamespaceTest, VanillaExtensionCannotBeClaimed)
{
	EXPECT_EQ(LoadWithManifest("[mod]\nsaveExtension=sv\n"), "msv");
}
#endif // !UNPACKED_MPQS

} // namespace
