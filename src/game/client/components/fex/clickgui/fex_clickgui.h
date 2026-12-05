/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H
#define GAME_CLIENT_COMPONENTS_FEX_CLICKGUI_FEX_CLICKGUI_H

#include <game/client/components/fex/ui/fex_ui.h>
#include <game/client/lineinput.h>

#include "fex_modules.h"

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
	bool IsOpen() const { return m_Open; }
	bool SearchActive() const { return m_Search.IsActive(); }
	/** Adopts an external `fex_clickgui` change. */
	void SyncConfig();
	void Open();
	void Toggle();
	void Close();

	/** Renders the overlay. Call after the menu content has been drawn. */
	void Render(CUi *pUi, const SFeXRect &Screen);

private:
	bool DoSettingRow(CFeXUi &Ui, const SFeXRect &Row, const SFeXSetting &Setting, int UniqueIndex);
	void DoModule(CFeXUi &Ui, SFeXRect &Content, const SFeXModule &Module, int ModuleIndex, float Alpha);
	void DoCategoryRail(CFeXUi &Ui, const SFeXRect &Rail, float Alpha);

	bool m_Open = false;
	bool m_Initialised = false;
	int m_SelectedCategory = (int)EFeXCategory::HUD;
	bool m_aCategoryOpen[(int)EFeXCategory::NUM] = {true, true, true};
	bool m_aModuleOpen[FeXModules::MAX_MODULES] = {};

	CLineInputBuffered<48> m_Search;
	CFeXUi m_Ui;

	// Stable ids. CButtonContainer only needs a unique address, so these arrays
	// give every category, module header and setting row an identity that
	// survives a search, a category switch and a reopened panel.
	CButtonContainer m_aCategoryButtons[(int)EFeXCategory::NUM];
	CButtonContainer m_aModuleButtons[FeXModules::MAX_MODULES];
	CButtonContainer m_aSettingButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS];
	CButtonContainer m_aChoiceButtons[FeXModules::MAX_MODULES * FeXModules::MAX_SETTINGS * 4];
	CButtonContainer m_CloseButton;
	CButtonContainer m_CategoryHeaderButton;
};

#endif
