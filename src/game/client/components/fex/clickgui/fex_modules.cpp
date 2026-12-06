// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "fex_modules.h"

#include <base/str.h>

#include <engine/font_icons.h>

#include <iterator>

namespace
{
	// The registry only lists features FeX itself adds. Stock DDNet and TClient
	// settings keep their own pages; this panel is the FeX layer, so it never
	// duplicates them.
	//
	// -------------------------------------------------------------- Gameplay
	const SFeXSetting s_aFastInputSettings[] = {
		{"Fast input", "Predict your input before the next game tick. Replaces the TClient prediction.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInput, 0, 1, nullptr, nullptr, 0},
		{"Lead", "1.00 is the normal lead, every extra tick removes another tick of delay, up to 5.00.", EFeXSettingType::TICKS, &g_Config.m_FexFastInputTicks, 100, 500, nullptr, nullptr, 0},
		{"Smoothing", "How softly the lead follows its target.", EFeXSettingType::SLIDER, &g_Config.m_FexFastInputSmoothing, 0, 100, "%", nullptr, 0},
		{"Auto margin", "Predict one spare tick so the lead never sits on the window edge.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputAutoMargin, 0, 1, nullptr, nullptr, 0},
		{"Apply to others", "Move other players with the same lead.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputOthers, 0, 1, nullptr, nullptr, 0},
		{"Repredict hooks", "Refresh the aim when a hook direction changes inside one tick.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputRepredictHook, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aFastInputModule = {"FeX Fast input", "Input prediction measured in ticks, with smoothing and an automatic safety margin.", EFeXCategory::GAMEPLAY, s_aFastInputSettings, (int)std::size(s_aFastInputSettings), true};

	// --------------------------------------------------------------- Visuals
	const SFeXSetting s_aPresenceSettings[] = {
		{"Discord presence", "Show what you are playing on Discord.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpc, 0, 1, nullptr, nullptr, 0},
		{"Player count", "Include the server player count.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpcShowPlayers, 0, 1, nullptr, nullptr, 0},
		{"Play time", "Include how long you have been playing.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpcShowTime, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aPresenceModule = {"Discord presence", "Your profile card, built from FeX format strings.", EFeXCategory::VISUALS, s_aPresenceSettings, (int)std::size(s_aPresenceSettings), false};

	const SFeXSetting s_aMotionSettings[] = {
		{"Animations", "The shared FeX spring animation kit.", EFeXSettingType::TOGGLE, &g_Config.m_FexUiAnimations, 0, 1, nullptr, nullptr, 0},
		{"Motion profile", "How much movement the interface uses: 0 = off, 1 = reduced, 2 = full.", EFeXSettingType::SLIDER, &g_Config.m_FexUiMotion, 0, 2, nullptr, nullptr, 0},
		{"Animation speed", "Scales every FeX spring speed.", EFeXSettingType::SLIDER, &g_Config.m_FexUiAnimSpeed, 50, 200, "%", nullptr, 0},
		{"Motion debug", "Draw the animation debug overlay.", EFeXSettingType::TOGGLE, &g_Config.m_FexUiAnimDebug, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aMotionModule = {"UI motion", "The spring animations shared by the menu, the HUD and this panel.", EFeXCategory::VISUALS, s_aMotionSettings, (int)std::size(s_aMotionSettings), false};

	// ----------------------------------------------------------------- 1v1
	const SFeXSetting s_aDuelSettings[] = {
		{"Match running", "Only a running match moves the score. Start it here or in the 1v1 panel.", EFeXSettingType::TOGGLE, &g_Config.m_FexDuelEnable, 0, 1, nullptr, nullptr, 0, EFeXAction::NONE},
		{"Points to win", "How many points win the match.", EFeXSettingType::SLIDER, &g_Config.m_FexDuelMaxScore, 1, 100, nullptr, nullptr, 0, EFeXAction::NONE},
		{"Point delay", "Seconds a side has to stay frozen before the other side scores.", EFeXSettingType::SLIDER, &g_Config.m_FexDuelDelay, 0, 30, " s", nullptr, 0, EFeXAction::NONE},
		{"Freeze scoring", "Give a side the point when the other side stays frozen in a team.", EFeXSettingType::TOGGLE, &g_Config.m_FexDuelFreezeMode, 0, 1, nullptr, nullptr, 0, EFeXAction::NONE},
		{"Score overlay", "Show the score under the timer while the match runs.", EFeXSettingType::TOGGLE, &g_Config.m_FexDuelHud, 0, 1, nullptr, nullptr, 0, EFeXAction::NONE},
		{"Open the 1v1 panel", "Names, win target, delay and the start button.", EFeXSettingType::ACTION, nullptr, 0, 1, nullptr, nullptr, 0, EFeXAction::OPEN_DUEL},
	};
	const SFeXModule s_aDuelModule = {"1v1", "Your own and the other player's name, with a win target, a point delay and freeze detection.", EFeXCategory::GAMEPLAY, s_aDuelSettings, (int)std::size(s_aDuelSettings), true};

	// ------------------------------------------------------------ HUD editor
	const SFeXSetting s_aHudEditorSettings[] = {
		{"Open the HUD editor", "Every HUD element on a 16:9 canvas: drag to move, corner to resize.", EFeXSettingType::ACTION, nullptr, 0, 1, nullptr, nullptr, 0, EFeXAction::OPEN_HUD_EDITOR},
		{"Snap to grid", "Snap moved elements to the grid instead of free placement.", EFeXSettingType::TOGGLE, &g_Config.m_FeXHudEditorSnap, 0, 1, nullptr, nullptr, 0, EFeXAction::NONE},
		{"Grid size", "Grid spacing in HUD units (the HUD is 300 units high).", EFeXSettingType::SLIDER, &g_Config.m_FeXHudEditorGrid, 2, 32, nullptr, nullptr, 0, EFeXAction::NONE},
	};
	const SFeXModule s_aHudEditorModule = {"HUD editor", "Move, resize and hide health, timer, score, vote and the rest of the HUD.", EFeXCategory::HUD, s_aHudEditorSettings, (int)std::size(s_aHudEditorSettings), true};

	const SFeXSetting s_aPasswordSettings[] = {
		{"Open the password manager", "Saved logins with one-click /login and /register.", EFeXSettingType::ACTION, nullptr, 0, 1, nullptr, nullptr, 0, EFeXAction::OPEN_PASSWORDS},
	};
	const SFeXModule s_aPasswordModule = {"Saved logins", "Per-server register and login credentials, kept on this computer.", EFeXCategory::GAMEPLAY, s_aPasswordSettings, (int)std::size(s_aPasswordSettings), true};

	const SFeXSetting s_aQuickActionsSettings[] = {
		{"Open quick actions", "Add, run and edit named console sequences in FeX settings.", EFeXSettingType::ACTION, nullptr, 0, 1, nullptr, nullptr, 0, EFeXAction::OPEN_QUICK_ACTIONS},
	};
	const SFeXModule s_aQuickActionsModule = {"Quick actions", "The radial wheel, hotbar and palette, authored in FeX settings.", EFeXCategory::GAMEPLAY, s_aQuickActionsSettings, (int)std::size(s_aQuickActionsSettings), true};

	// Not listed, not counted and not matched by an empty search: this one only
	// appears to somebody who already knows what to type.
	const SFeXSetting s_aSecretSettings[] = {
		{"...", "You found the entry the release notes do not mention.", EFeXSettingType::ACTION, nullptr, 0, 1, nullptr, nullptr, 0, EFeXAction::CELEBRATE},
	};
	const SFeXModule s_aSecretModule = {"???", "There is no module here.", EFeXCategory::VISUALS, s_aSecretSettings, (int)std::size(s_aSecretSettings), false};

	const SFeXModule s_aModules[] = {
		s_aFastInputModule,
		s_aPresenceModule,
		s_aMotionModule,
		s_aDuelModule,
		s_aHudEditorModule,
		s_aPasswordModule,
		s_aQuickActionsModule,
		s_aSecretModule,
	};
	static_assert((int)std::size(s_aModules) <= FeXModules::MAX_MODULES, "FeX module registry is full");

	bool ContainsNoCase(const char *pHaystack, const char *pNeedle)
	{
		return pNeedle[0] == '\0' || str_find_nocase(pHaystack, pNeedle) != nullptr;
	}

	bool IsSecret(const SFeXModule &Module)
	{
		return str_comp(Module.m_pName, "???") == 0;
	}
} // namespace

int FeXModules::Count()
{
	return (int)std::size(s_aModules);
}

const SFeXModule &FeXModules::Get(int Index)
{
	return s_aModules[Index];
}

const char *FeXModules::CategoryName(EFeXCategory Category)
{
	switch(Category)
	{
	case EFeXCategory::HUD: return "HUD";
	case EFeXCategory::GAMEPLAY: return "Gameplay";
	case EFeXCategory::VISUALS: return "Visuals";
	case EFeXCategory::NUM: break;
	}
	return "";
}

const char *FeXModules::CategoryIcon(EFeXCategory Category)
{
	switch(Category)
	{
	case EFeXCategory::HUD: return FontIcon::LIST_UL;
	case EFeXCategory::GAMEPLAY: return FontIcon::KEYBOARD;
	case EFeXCategory::VISUALS: return FontIcon::EYE;
	case EFeXCategory::NUM: break;
	}
	return "";
}

int FeXModules::CountInCategory(EFeXCategory Category)
{
	int Count = 0;
	for(const SFeXModule &Module : s_aModules)
		if(Module.m_Category == Category && !IsSecret(Module))
			Count++;
	return Count;
}

bool FeXModules::Matches(const SFeXModule &Module, const char *pQuery)
{
	if(IsSecret(Module))
	{
		if(pQuery[0] == '\0')
			return false;
		return str_find_nocase("fex", pQuery) != nullptr || str_find_nocase("konami", pQuery) != nullptr || str_find_nocase("egg", pQuery) != nullptr || str_find_nocase("secret", pQuery) != nullptr;
	}
	if(ContainsNoCase(Module.m_pName, pQuery) || ContainsNoCase(Module.m_pDescription, pQuery))
		return true;
	for(int i = 0; i < Module.m_NumSettings; i++)
		if(ContainsNoCase(Module.m_pSettings[i].m_pLabel, pQuery))
			return true;
	return false;
}
