/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H
#define GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H

#include <game/client/lineinput.h>
#include <game/client/ui.h>
#include <game/client/ui_scrollregion.h>

#include "fex_modules.h"

/**
 * FeX ClickGUI.
 *
 * A single overlay that hosts every FeX feature: category rail, search, module
 * cards and the shared pill switches. It draws on top of both the menu and the
 * running game, uses the same liquid/frosted glass surface as the rest of FeX
 * and paints its own red gradient, which is the default look.
 *
 * The panel is deliberately state-light: which category is open, which module
 * cards are expanded and the search text. Every value it shows lives in the
 * config, so nothing has to be synchronised back.
 */
class CFeXClickGui
{
public:
	bool IsOpen() const { return m_Open; }
	bool SearchActive() const { return m_Search.IsActive(); }
	/** Adopts an external `fex_clickgui` change without rewriting the config. */
	void SyncConfig();
	void Toggle();
	void Close();

	/** Renders the overlay. Call after the menu content has been drawn. */
	void Render(CUi *pUi, const CUIRect &Screen);

private:
	bool DoSettingRow(CUi *pUi, const CUIRect &Row, const SFeXSetting &Setting, int UniqueIndex);
	void DoModule(CUi *pUi, CScrollRegion &Scroll, CUIRect &Content, const SFeXModule &Module, int ModuleIndex, float Alpha);
	void DoCategoryRail(CUi *pUi, const CUIRect &Rail, float Alpha);

	bool m_Open = false;
	bool m_Initialised = false;
	int m_SelectedCategory = (int)EFeXCategory::HUD;
	bool m_aCategoryOpen[(int)EFeXCategory::NUM] = {true, true, true};
	bool m_aModuleOpen[FeXModules::MAX_MODULES] = {};

	CLineInputBuffered<48> m_Search;
	CScrollRegion m_Scroll;

	// Stable ids. CButtonContainer only needs a unique address, so these arrays
	// give every category, module header and setting row an identity that
	// survives a search, a category switch and a reopened panel.
	CButtonContainer m_aCategoryButtons[(int)EFeXCategory::NUM];
	CButtonContainer m_aModuleButtons[FeXModules::MAX_MODULES];
	CButtonContainer m_aSettingButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS];
	CButtonContainer m_aChoiceButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS * 4];
	CButtonContainer m_CloseButton;
	CButtonContainer m_CategoryHeaderButton;
	CButtonContainer m_BackdropButton;
};

#endif
