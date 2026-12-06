/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H
#define GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H

#include <game/client/components/fex/ui/fex_ui.h>
#include <game/client/lineinput.h>

#include "fex_modules.h"

class IClient;
class CGameClient;

/**
 * FeX ClickGUI.
 *
 * A single overlay that hosts every FeX feature: category rail, search, module
 * cards and the shared pill switches. It draws on top of both the menu and the
 * running game, uses the same liquid/frosted glass surface as the rest of FeX
 * and paints its own red gradient, which is the default look.
 *
 * Layout and widgets come from CFeXUi, FeX's own immediate-mode layer, so this
 * screen never touches CUIRect or the shared menu helpers. Every value it shows
 * lives in the config, so nothing has to be synchronised back.
 */
class CFeXClickGui
{
public:
	/** Every destination a ClickGUI hotkey can point at. */
	enum EFeXBindAction
	{
		BIND_TOGGLE_GUI = 0,
		BIND_PASSWORDS,
		BIND_QUICK_ACTIONS,
		BIND_HUD_EDITOR,
		BIND_DUEL,
		BIND_NUM,
	};

	bool IsOpen() const { return m_Open; }
	/** Still drawing the close animation after `Close()`. */
	bool IsAnimating();
	bool SearchActive() const { return m_Search.IsActive(); }
	bool IsMenuOpen() const { return m_MenuOpen; }
	void CloseMenu() { m_MenuOpen = false; }
	/** True once, after the menu's settings entry was chosen. */
	bool ConsumeOpenSettingsRequest();
	/** True once, after the 1v1 module asked for its panel. */
	bool ConsumeOpenDuelRequest();
	/** True once, after the HUD editor module asked for its panel. */
	bool ConsumeOpenHudEditorRequest();
	/** True once, after a hotkey asked for the FeX quick-actions page. */
	bool ConsumeOpenQuickActionsRequest();
	/**
	 * Handles one pressed key. Returns true when the key was a ClickGUI hotkey
	 * or was consumed while the binds page was capturing it.
	 */
	bool OnKeyPressed(int Key);
	/** Adopts an external `fex_clickgui` change. */
	void SyncConfig();
	void Open();
	void Toggle();
	void Close();

	/** Renders the overlay. Call after the menu content has been drawn. */
	void Render(CUi *pUi, const SFeXRect &Screen, IClient *pClient, CGameClient *pGameClient);

private:
	bool DoSettingRow(CFeXUi &Ui, const SFeXRect &Row, const SFeXSetting &Setting, int UniqueIndex);
	void DoModule(CFeXUi &Ui, SFeXRect &Content, const SFeXModule &Module, int ModuleIndex, float Alpha);
	void DoCategoryRail(CFeXUi &Ui, const SFeXRect &Rail, float Alpha);
	/** The password manager page, drawn over the module list. */
	void RenderPasswords(CUi *pUi, CGameClient *pGameClient, float Reveal);
	/** The hotkey page, drawn over the module list. */
	void RenderBinds(CUi *pUi, float Reveal);
	const char *BindActionName(int Action) const;
	void LoadBinds();
	void SaveBinds() const;

	bool m_Open = false;
	bool m_Initialised = false;
	bool m_MenuOpen = false;
	bool m_OpenSettingsRequested = false;
	bool m_OpenDuelRequested = false;
	bool m_OpenHudEditorRequested = false;
	bool m_OpenQuickActionsRequested = false;
	bool m_ShowPasswords = false;
	bool m_ShowBinds = false;
	int m_aBindKeys[(int)BIND_NUM] = {};
	int m_BindCapture = -1;
	bool m_BindsLoaded = false;
	bool m_CelebrateRequested = false;
	/** The secret module only reacts while connected to a server. */
	bool m_CelebrateAvailable = false;
	int m_PasswordSelected = 0;
	int m_SelectedCategory = (int)EFeXCategory::GAMEPLAY;
	int m_LastCategory = -1;
	bool m_aCategoryOpen[(int)EFeXCategory::NUM] = {true, true, true};
	bool m_aModuleOpen[FeXModules::MAX_MODULES] = {};

	CLineInputBuffered<48> m_Search;
	CFeXUi m_Ui;

	// The "new entry" form of the password manager.
	CLineInputBuffered<64> m_NewLabel;
	CLineInputBuffered<64> m_NewName;
	CLineInputBuffered<128> m_NewPassword;
	CScrollRegion m_PasswordScroll;

	// Stable ids. CButtonContainer only needs a unique address, so these arrays
	// give every category, module header and setting row an identity that
	// survives a search, a category switch and a reopened panel.
	CButtonContainer m_aCategoryButtons[(int)EFeXCategory::NUM];
	CButtonContainer m_aModuleButtons[FeXModules::MAX_MODULES];
	CButtonContainer m_aSettingButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS];
	CButtonContainer m_aChoiceButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS * 4];
	CButtonContainer m_CloseButton;
	CButtonContainer m_CategoryHeaderButton;
	CButtonContainer m_MenuButton;
	CButtonContainer m_aMenuButtons[8];
	CButtonContainer m_MenuBackdrop;
	CButtonContainer m_PasswordCloseButton;
	CButtonContainer m_aPasswordRows[64];
	CButtonContainer m_aPasswordActions[4];
	CButtonContainer m_NewAddButton;
	CButtonContainer m_NewSuggestButton;
	CButtonContainer m_BindsCloseButton;
	CButtonContainer m_aBindRows[(int)BIND_NUM];
	CButtonContainer m_aBindKeyButtons[(int)BIND_NUM];
	CButtonContainer m_aBindClearButtons[(int)BIND_NUM];
};

#endif
