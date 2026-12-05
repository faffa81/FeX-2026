#include "fex_modules.h"

#include <base/str.h>

#include <engine/font_icons.h>

#include <iterator>

namespace
{
	// ------------------------------------------------------------------- HUD
	const SFeXSetting s_aHudSettings[] = {
		{"Show HUD", "The whole in-game overlay.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhud, 0, 1, nullptr, nullptr, 0},
		{"Health and ammo", "Health, shields and the ammo bar.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhudHealthAmmo, 0, 1, nullptr, nullptr, 0},
		{"Score", "The score and team score line.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhudScore, 0, 1, nullptr, nullptr, 0},
		{"Player position", "Your current position above the tee.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhudPlayerPosition, 0, 1, nullptr, nullptr, 0},
		{"FPS", "The frame rate counter.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowfps, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aHudModules[] = {
		{"HUD basics", "Everything the default overlay draws while you play.", EFeXCategory::HUD, s_aHudSettings, (int)std::size(s_aHudSettings), true},
	};

	const SFeXSetting s_aDummyHudSettings[] = {
		{"Dummy actions", "Show what the dummy is doing next to it.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhudDummyActions, 0, 1, nullptr, nullptr, 0},
		{"Dummy position", "Show the dummy position while it is active.", EFeXSettingType::TOGGLE, &g_Config.m_TcShowhudDummyPosition, 0, 1, nullptr, nullptr, 0},
		{"Jumps indicator", "Show the remaining jumps.", EFeXSettingType::TOGGLE, &g_Config.m_ClShowhudJumpsIndicator, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aDummyHudModule = {"Dummy HUD", "Extra information for dummy play and race attempts.", EFeXCategory::HUD, s_aDummyHudSettings, (int)std::size(s_aDummyHudSettings), false};

	// -------------------------------------------------------------- Gameplay
	const SFeXSetting s_aFastInputSettings[] = {
		{"Fast input", "Predict your input before the next game tick.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInput, 0, 1, nullptr, nullptr, 0},
		{"Lead", "1.00 is the normal lead, 2.00 removes one more tick of delay.", EFeXSettingType::TICKS, &g_Config.m_FexFastInputTicks, 100, 300, nullptr, nullptr, 0},
		{"Smoothing", "How softly the lead follows its target.", EFeXSettingType::SLIDER, &g_Config.m_FexFastInputSmoothing, 0, 100, "%", nullptr, 0},
		{"Auto margin", "Keep the lead inside the predicted window automatically.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputAutoMargin, 0, 1, nullptr, nullptr, 0},
		{"Apply to others", "Move other players with the same lead.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputOthers, 0, 1, nullptr, nullptr, 0},
		{"Repredict hooks", "Refresh the aim when a hook direction changes inside one tick.", EFeXSettingType::TOGGLE, &g_Config.m_FexFastInputRepredictHook, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aFastInputModule = {"FeX Fast input", "Input prediction measured in ticks, with smoothing and an automatic safety margin.", EFeXCategory::GAMEPLAY, s_aFastInputSettings, (int)std::size(s_aFastInputSettings), true};

	const SFeXSetting s_aAimSettings[] = {
		{"Sub-tick aiming", "Send the exact mouse position inside a tick.", EFeXSettingType::TOGGLE, &g_Config.m_ClSubTickAiming, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aAimModule = {"Aiming", "How the client turns your mouse into hook and weapon aim.", EFeXCategory::GAMEPLAY, s_aAimSettings, (int)std::size(s_aAimSettings), false};

	const SFeXSetting s_aAntiPingSettings[] = {
		{"AntiPing", "Predict other players instead of showing them late.", EFeXSettingType::TOGGLE, &g_Config.m_ClAntiPing, 0, 1, nullptr, nullptr, 0},
		{"Smooth others", "Soften the movement of predicted players.", EFeXSettingType::TOGGLE, &g_Config.m_ClAntiPingSmooth, 0, 1, nullptr, nullptr, 0},
		{"Predict weapons", "Predict weapon fire of other players.", EFeXSettingType::TOGGLE, &g_Config.m_ClAntiPingWeapons, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aAntiPingModule = {"AntiPing", "Everything that hides your ping.", EFeXCategory::GAMEPLAY, s_aAntiPingSettings, (int)std::size(s_aAntiPingSettings), false};

	// --------------------------------------------------------------- Visuals
	const SFeXSetting s_aPresenceSettings[] = {
		{"Discord presence", "Show what you are playing on Discord.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpc, 0, 1, nullptr, nullptr, 0},
		{"Player count", "Include the server player count.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpcShowPlayers, 0, 1, nullptr, nullptr, 0},
		{"Play time", "Include how long you have been playing.", EFeXSettingType::TOGGLE, &g_Config.m_FexRpcShowTime, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aPresenceModule = {"Discord presence", "Your profile card, built from FeX format strings.", EFeXCategory::VISUALS, s_aPresenceSettings, (int)std::size(s_aPresenceSettings), false};

	const SFeXSetting s_aFrozenSettings[] = {
		{"Colored frozen tees", "Tint frozen tees with their own colors.", EFeXSettingType::TOGGLE, &g_Config.m_TcColorFreeze, 0, 1, nullptr, nullptr, 0},
		{"Frozen katana", "Draw a katana on frozen players.", EFeXSettingType::TOGGLE, &g_Config.m_TcFrozenKatana, 0, 1, nullptr, nullptr, 0},
		{"Freeze stars", "Draw the freeze stars around frozen tees.", EFeXSettingType::TOGGLE, &g_Config.m_ClFreezeStars, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aFrozenModule = {"Frozen tees", "How frozen players look.", EFeXCategory::VISUALS, s_aFrozenSettings, (int)std::size(s_aFrozenSettings), false};

	const SFeXSetting s_aMotionSettings[] = {
		{"Animations", "The shared FeX spring animation kit.", EFeXSettingType::TOGGLE, &g_Config.m_FexUiAnimations, 0, 1, nullptr, nullptr, 0},
		{"Motion profile", "How much movement the interface uses: 0 = off, 1 = reduced, 2 = full.", EFeXSettingType::SLIDER, &g_Config.m_FexUiMotion, 0, 2, nullptr, nullptr, 0},
		{"Animation speed", "Scales every FeX spring speed.", EFeXSettingType::SLIDER, &g_Config.m_FexUiAnimSpeed, 50, 200, "%", nullptr, 0},
		{"Motion debug", "Draw the animation debug overlay.", EFeXSettingType::TOGGLE, &g_Config.m_FexUiAnimDebug, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aMotionModule = {"UI motion", "The spring animations shared by the menu, the HUD and this panel.", EFeXCategory::VISUALS, s_aMotionSettings, (int)std::size(s_aMotionSettings), false};

	const SFeXSetting s_aNameplateSettings[] = {
		{"Ping circle", "Show a ping colored circle in nameplates.", EFeXSettingType::TOGGLE, &g_Config.m_TcNameplatePingCircle, 0, 1, nullptr, nullptr, 0},
		{"Country flags", "Show country flags in nameplates.", EFeXSettingType::TOGGLE, &g_Config.m_TcNameplateCountry, 0, 1, nullptr, nullptr, 0},
		{"Skin names", "Show skin names in nameplates.", EFeXSettingType::TOGGLE, &g_Config.m_TcNameplateSkins, 0, 1, nullptr, nullptr, 0},
	};
	const SFeXModule s_aNameplateModule = {"Nameplates", "The extra lines above other players.", EFeXCategory::VISUALS, s_aNameplateSettings, (int)std::size(s_aNameplateSettings), false};

	const SFeXModule s_aModules[] = {
		s_aHudModules[0],
		s_aDummyHudModule,
		s_aFastInputModule,
		s_aAimModule,
		s_aAntiPingModule,
		s_aPresenceModule,
		s_aFrozenModule,
		s_aMotionModule,
		s_aNameplateModule,
	};
	static_assert((int)std::size(s_aModules) <= FeXModules::MAX_MODULES, "FeX module registry is full");

	bool ContainsNoCase(const char *pHaystack, const char *pNeedle)
	{
		return pNeedle[0] == '\0' || str_find_nocase(pHaystack, pNeedle) != nullptr;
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
		if(Module.m_Category == Category)
			Count++;
	return Count;
}

bool FeXModules::Matches(const SFeXModule &Module, const char *pQuery)
{
	if(ContainsNoCase(Module.m_pName, pQuery) || ContainsNoCase(Module.m_pDescription, pQuery))
		return true;
	for(int i = 0; i < Module.m_NumSettings; i++)
		if(ContainsNoCase(Module.m_pSettings[i].m_pLabel, pQuery))
			return true;
	return false;
}
