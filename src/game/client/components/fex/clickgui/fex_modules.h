/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_MODULES_H
#define GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_MODULES_H

#include <engine/shared/config.h>

enum class EFeXCategory
{
	HUD = 0,
	GAMEPLAY,
	VISUALS,
	NUM,
};

enum class EFeXSettingType
{
	TOGGLE,
	SLIDER,
	/** Slider whose value is stored in hundredths of a game tick. */
	TICKS,
	CHOICE,
	/** A button that opens another FeX surface instead of editing a value. */
	ACTION,
};

enum class EFeXAction
{
	NONE = 0,
	OPEN_DUEL,
	OPEN_HUD_EDITOR,
	OPEN_PASSWORDS,
	OPEN_QUICK_ACTIONS,
	CELEBRATE,
};

struct SFeXSetting
{
	const char *m_pLabel;
	const char *m_pHelp;
	EFeXSettingType m_Type;
	int *m_pValue;
	int m_Min;
	int m_Max;
	/** Short value suffix for sliders, e.g. "%" or "px". */
	const char *m_pSuffix;
	/** Choice labels, used by EFeXSettingType::CHOICE only. */
	const char *const *m_apChoices;
	int m_NumChoices;
	/** What the row does, used by EFeXSettingType::ACTION only. */
	EFeXAction m_Action;
};

struct SFeXModule
{
	const char *m_pName;
	const char *m_pDescription;
	EFeXCategory m_Category;
	const SFeXSetting *m_pSettings;
	int m_NumSettings;
	bool m_DefaultExpanded;
};

/**
 * The ClickGUI module registry.
 *
 * Everything FeX adds belongs here, so the overlay never needs to know about a
 * component to show it: a module is a name, a category and a list of config
 * values. Adding a FeX feature means appending one entry in fex_modules.cpp and
 * it appears in the GUI, the search and the category counters automatically.
 */
namespace FeXModules
{
	constexpr int MAX_MODULES = 16;
	constexpr int MAX_SETTINGS = 8;

	int Count();
	const SFeXModule &Get(int Index);
	const char *CategoryName(EFeXCategory Category);
	const char *CategoryIcon(EFeXCategory Category);
	int CountInCategory(EFeXCategory Category);
	/** True when the module name, description or one of its settings matches. */
	bool Matches(const SFeXModule &Module, const char *pQuery);
} // namespace FeXModules

#endif
