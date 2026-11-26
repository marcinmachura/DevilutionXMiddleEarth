#pragma once

#include <cstddef>
#include <expected>
#include <string>

#include "engine/clx_sprite.hpp"
#include "engine/surface.hpp"
#include "tables/spelldat.h"

namespace devilution {

std::expected<void, std::string> InitSpellBook();
void FreeSpellBook();
/** @brief Resets the spellbook layout and applies the optional txtdata\\spells\\spellbook.tsv. */
void LoadSpellBookLayout();
/** @brief Spell shown at a spellbook page and entry (page 0, entry 0 is the class skill). */
SpellID GetSpellFromSpellPage(size_t page, size_t entry);
void CheckSBook();
void DrawSpellBook(const Surface &out);

} // namespace devilution
