#include "mods/mod_rules.h"

#include <string>
#include <string_view>

#include "appfat.h"
#include "data/file.hpp"
#include "data/record_reader.hpp"
#include "engine/assets.hpp"
#include "utils/str_cat.hpp"

namespace devilution {

namespace {

ModRules Rules;

bool ParseFlag(std::string_view filename, std::string_view key, std::string_view value)
{
	if (value == "1" || value == "true")
		return true;
	if (value == "0" || value == "false" || value.empty())
		return false;
	DisplayFatalErrorAndExit("Loading Mod Rules Failed", StrCat(filename, ": expected 1 or 0 for ", key, ", got \"", value, "\""));
}

} // namespace

const ModRules &GetModRules()
{
	return Rules;
}

void LoadModRules()
{
	Rules = {};
	constexpr std::string_view Filename = "txtdata\\mod_rules.tsv";
	if (!FindAsset(Filename).ok())
		return;
	DataFile dataFile = DataFile::loadOrDie(Filename);
	dataFile.skipHeaderOrDie(Filename);
	for (DataFileRecord record : dataFile) {
		RecordReader reader { record, Filename };
		std::string key;
		std::string value;
		reader.readString("key", key);
		reader.readString("value", value);
		if (key == "multiplayerOnly")
			Rules.multiplayerOnly = ParseFlag(Filename, key, value);
		else if (key == "diabloOnly")
			Rules.diabloOnly = ParseFlag(Filename, key, value);
		else if (key == "rangedAttackSpeedFromAllFlags")
			Rules.rangedAttackSpeedFromAllFlags = ParseFlag(Filename, key, value);
		else
			DisplayFatalErrorAndExit("Loading Mod Rules Failed", StrCat(Filename, ": unknown key \"", key, "\""));
	}
}

} // namespace devilution
