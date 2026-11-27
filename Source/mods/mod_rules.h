/**
 * @file mod_rules.h
 *
 * Game-wide rules a mod may set in the optional txtdata\mod_rules.tsv (key, value).
 * Without the file every rule keeps its vanilla default.
 */
#pragma once

#include "utils/attributes.h"

namespace devilution {

struct ModRules {
	/** Hide Single Player: the mod is played in multiplayer games (loopback for solo play). */
	bool multiplayerOnly = false;
	/** Never run together with Hellfire: the hf mod is not loaded and no startup choice is offered. */
	bool diabloOnly = false;
	/** Ranged attacks are sped up by Fast, Faster and Fastest Attack like melee, not only by Fast Attack. */
	bool rangedAttackSpeedFromAllFlags = false;
};

/** @brief The rules of the active mods, as loaded by LoadModRules(). */
DVL_API_FOR_TEST const ModRules &GetModRules();

/** @brief Reloads the rules from the active asset archives; call after mods change. */
DVL_API_FOR_TEST void LoadModRules();

} // namespace devilution
