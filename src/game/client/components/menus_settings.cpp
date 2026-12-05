/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus.h"

#include <base/dbg.h>
#include <base/math.h>
#include <base/str.h>

#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/components/menu_background.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/localization.h>

#include <algorithm>

namespace
{
	constexpr int SETTINGS_CATEGORY_COUNT = 5;
	static const int s_SettingsCategoryPopupAnimId = 2; // unique address; values only distinguish folded constants

	int SettingsCategoryFirst(int Category)
	{
		switch(Category)
		{
		case 0: return CMenus::SETTINGS_LANGUAGE;
		case 1: return CMenus::SETTINGS_GRAPHICS;
		case 2: return CMenus::SETTINGS_DDNET;
		case 3: return CMenus::SETTINGS_TCLIENT;
		case 4: return CMenus::SETTINGS_FEX;
		default: return CMenus::SETTINGS_LANGUAGE;
		}
	}

	int SettingsCategoryCount(int Category)
	{
		switch(Category)
		{
		case 0: return 6;
		case 1: return 2;
		case 2: return 2;
		case 3: return 3;
		case 4: return 2;
		default: return 1;
		}
	}

	const char *SettingsCategoryName(int Category)
	{
		switch(Category)
		{
		case 0: return Localize("Game");
		case 1: return Localize("Display & audio");
		case 2: return Localize("Network & assets");
		case 3: return Localize("TClient");
		case 4: return Localize("FeX");
		default: return Localize("Game");
		}
	}

	int SettingsCategoryForPage(int Page)
	{
		for(int Category = 0; Category < SETTINGS_CATEGORY_COUNT; ++Category)
		{
			if(Page >= SettingsCategoryFirst(Category) && Page < SettingsCategoryFirst(Category) + SettingsCategoryCount(Category))
				return Category;
		}
		return 0;
	}

	struct SSettingsCategoryPopupContext
	{
		CMenus *m_pMenus;
		CUi *m_pUi;
		int m_Current;
	};

	CUi::EPopupMenuFunctionResult SettingsCategoryPopup(void *pContext, CUIRect View, bool Active)
	{
		SSettingsCategoryPopupContext *pPopup = static_cast<SSettingsCategoryPopupContext *>(pContext);
		CMenus *pMenus = pPopup->m_pMenus;
		CUi *pUi = pPopup->m_pUi;
		if(pMenus == nullptr || pUi == nullptr)
			return CUi::POPUP_CLOSE_CURRENT;

		CAnimator &PopupAnimator = CAnimations::Animator(&s_SettingsCategoryPopupAnimId);
		PopupAnimator.Reveal(1.0f);
		const float Reveal = (CAnimations::Off() || CAnimations::ReducedMotion()) ? 1.0f : PopupAnimator.RevealValue();
		View.y += (1.0f - Reveal) * 4.0f;

		static CButtonContainer s_aButtons[SETTINGS_CATEGORY_COUNT];
		pUi->RenderFeXCard(View, 10.0f);

		CUIRect Rows = View;
		Rows.Margin(5.0f, &Rows);
		for(int i = 0; i < SETTINGS_CATEGORY_COUNT; ++i)
		{
			CUIRect Row;
			Rows.HSplitTop(27.0f, &Row, &Rows);
			Rows.HSplitTop(3.0f, nullptr, &Rows);
			if(pUi->DoFeXButton(&s_aButtons[i], Row, nullptr, SettingsCategoryName(i), pPopup->m_Current == i, false, false, 9.0f))
			{
				g_Config.m_UiSettingsCategory = i;
				pMenus->SetSettingsPage(SettingsCategoryFirst(i));
				return CUi::POPUP_CLOSE_CURRENT;
			}
		}
		(void)Active;
		return CUi::POPUP_KEEP_OPEN;
	}
} // namespace

void CMenus::SetNeedSendInfo()
{
	if(m_Dummy)
		m_NeedSendDummyinfo = true;
	else
		m_NeedSendinfo = true;
}

void CMenus::RenderSettings(CUIRect MainView)
{
	const bool NeedRestart = m_NeedRestartGraphics || m_NeedRestartSound || m_NeedRestartUpdate;

	const char *apTabs[SETTINGS_LENGTH] = {
		Localize("Language"),
		Localize("General"),
		Localize("Player"),
		Client()->IsSixup() ? "Tee 0.7" : Localize("Tee"),
		Localize("Appearance"),
		Localize("Controls"),
		Localize("Graphics"),
		Localize("Sound"),
		Localize("DDNet"),
		Localize("Assets"),
		TCLocalize("TClient"),
		Localize("Profiles"),
		Localize("Configs"),
		Localize("FeX"),
		Localize("Credits"),
	};
	const char *apIcons[SETTINGS_LENGTH] = {
		FontIcon::EARTH_AMERICAS,
		FontIcon::HOUSE,
		FontIcon::USER,
		FontIcon::IMAGE,
		FontIcon::EYE,
		FontIcon::KEYBOARD,
		FontIcon::CAMERA,
		FontIcon::MUSIC,
		FontIcon::NETWORK_WIRED,
		FontIcon::FOLDER,
		FontIcon::TERMINAL,
		FontIcon::LAYER_GROUP,
		FontIcon::FILE,
		FontIcon::HEART,
		FontIcon::INFO,
	};

	// The config value can be stale after a page is removed. Fall back to the
	// first page instead of the last one, which is less surprising.
	int ActivePage = g_Config.m_UiSettingsPage;
	if(ActivePage < 0 || ActivePage >= SETTINGS_LENGTH)
	{
		ActivePage = SETTINGS_LANGUAGE;
		g_Config.m_UiSettingsPage = ActivePage;
	}

	CUIRect View;
	MainView.Margin(std::clamp(MainView.w * 0.01f, 8.0f, 10.0f), &View);

	// Category rail on the left, settings page on the right, both on cards like
	// the main menu dashboard. The title lives on the rail so the page below
	// keeps the full height.
	CUIRect RailPanel, ContentPanel;
	View.VSplitLeft(std::clamp(View.w * 0.19f, 150.0f, 196.0f), &RailPanel, &ContentPanel);
	ContentPanel.VSplitLeft(14.0f, nullptr, &ContentPanel);

	Ui()->RenderFeXCard(RailPanel);
	Ui()->RenderFeXCard(ContentPanel);

	CUIRect Rail;
	RailPanel.Margin(10.0f, &Rail);

	SLabelProperties TitleProps;
	TitleProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));

	CUIRect RailTitle, RailCrumb;
	Rail.HSplitTop(28.0f, &RailTitle, &Rail);
	Ui()->DoLabel(&RailTitle, Localize("Settings"), 18.0f, TEXTALIGN_ML, TitleProps);

	// Categories are a real dropdown so the rail stays short and the next
	// click GUI can reuse the same grouping model.
	int Category = std::clamp(g_Config.m_UiSettingsCategory, 0, SETTINGS_CATEGORY_COUNT - 1);
	if(SettingsCategoryForPage(ActivePage) != Category)
	{
		Category = SettingsCategoryForPage(ActivePage);
		g_Config.m_UiSettingsCategory = Category;
	}
	CUIRect CategoryButton;
	Rail.HSplitTop(5.0f, nullptr, &Rail);
	Rail.HSplitTop(27.0f, &CategoryButton, &Rail);
	static CButtonContainer s_CategoryButton;
	if(Ui()->DoFeXButton(&s_CategoryButton, CategoryButton, FontIcon::LAYER_GROUP, SettingsCategoryName(Category), false, false, false, 9.0f))
	{
		static SPopupMenuId s_CategoryPopupId;
		if(Ui()->IsPopupOpen(&s_CategoryPopupId))
			Ui()->ClosePopupMenu(&s_CategoryPopupId);
		else
		{
			static SSettingsCategoryPopupContext s_PopupContext;
			s_PopupContext.m_pMenus = this;
			s_PopupContext.m_pUi = Ui();
			s_PopupContext.m_Current = Category;
			CAnimations::Reset(&s_SettingsCategoryPopupAnimId);
			SPopupMenuProperties Props;
			Props.m_BorderColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
			Props.m_BackgroundColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
			Ui()->DoPopupMenu(&s_CategoryPopupId, CategoryButton.x, CategoryButton.y + CategoryButton.h + 4.0f,
				CategoryButton.w, SETTINGS_CATEGORY_COUNT * 30.0f + 10.0f, &s_PopupContext, SettingsCategoryPopup, Props);
		}
	}

	Rail.HSplitTop(10.0f, &RailCrumb, &Rail);
	Rail.HSplitTop(8.0f, nullptr, &Rail);

	CUIRect BackButton, RailBody;
	Rail.HSplitBottom(30.0f, &RailBody, &BackButton);
	RailBody.HSplitBottom(8.0f, &RailBody, nullptr);

	if(NeedRestart)
	{
		CUIRect RestartButton, WarningRect;
		RailBody.HSplitBottom(28.0f, &RailBody, &RestartButton);
		RailBody.HSplitBottom(4.0f, &RailBody, nullptr);
		RailBody.HSplitBottom(14.0f, &RailBody, &WarningRect);
		RailBody.HSplitBottom(8.0f, nullptr, &RailBody);

		SLabelProperties WarnProps;
		if(m_NeedRestartUpdate)
		{
			WarnProps.SetColor(ColorRGBA(1.0f, 0.4f, 0.4f, 1.0f));
			Ui()->DoLabel(&WarningRect, Localize("Restart to update"), 8.5f, TEXTALIGN_ML, WarnProps);
		}
		else
		{
			WarnProps.SetColor(ColorRGBA(1.0f, 0.72f, 0.35f, 1.0f));
			Ui()->DoLabel(&WarningRect, Localize("Restart required"), 8.5f, TEXTALIGN_ML, WarnProps);
		}

		static CButtonContainer s_RestartButton;
		if(Ui()->DoFeXButton(&s_RestartButton, RestartButton, FontIcon::ARROWS_ROTATE, Localize("Restart"), false, true, false, 9.5f))
		{
			if(Client()->State() == IClient::STATE_ONLINE || GameClient()->Editor()->HasUnsavedData())
			{
				m_Popup = POPUP_RESTART;
			}
			else
			{
				Client()->Restart();
			}
		}
		GameClient()->m_Tooltips.DoToolTip(&s_RestartButton, &RestartButton, m_NeedRestartUpdate ? Localize("DDNet Client needs to be restarted to complete update!") : Localize("You must restart the game for all settings to take effect."));
	}

	static CButtonContainer s_aTabButtons[SETTINGS_LENGTH];
	const int CategoryFirst = SettingsCategoryFirst(Category);
	const int CategoryCount = SettingsCategoryCount(Category);
	const int LastPage = std::min(CategoryFirst + CategoryCount, (int)SETTINGS_LENGTH);
	for(int i = CategoryFirst; i < LastPage; i++)
	{
		CUIRect Item, Rest;
		RailBody.HSplitTop(24.0f, &Item, &Rest);
		Rest.HSplitTop(2.0f, nullptr, &Rest);
		RailBody = Rest;

		if(Ui()->DoFeXButton(&s_aTabButtons[i], Item, apIcons[i], apTabs[i], ActivePage == i, false, false, 9.5f))
			SetSettingsPage(i);
	}

	// Drawn after the rail so a click in the same frame already shows the new
	// category under the title.
	ActivePage = std::clamp(g_Config.m_UiSettingsPage, 0, SETTINGS_LENGTH - 1);

	SLabelProperties CrumbProps;
	CrumbProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.5f));
	Ui()->DoLabel(&RailCrumb, apTabs[ActivePage], 9.5f, TEXTALIGN_ML, CrumbProps);

	static CButtonContainer s_BackButton;
	if(Ui()->DoFeXButton(&s_BackButton, BackButton, FontIcon::CHEVRON_LEFT, Localize("Back"), false, false, false, 9.5f))
	{
		if(Client()->State() == IClient::STATE_OFFLINE)
			SetShowStart(true);
		else
			m_GamePage = PAGE_GAME;
	}

	// The settings page itself.
	CUIRect Page;
	ContentPanel.Margin(8.0f, &Page);

	if(ActivePage == SETTINGS_LANGUAGE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_LANGUAGE);
		RenderLanguageSettings(Page);
	}
	else if(ActivePage == SETTINGS_GENERAL)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GENERAL);
		RenderSettingsGeneral(Page);
	}
	else if(ActivePage == SETTINGS_PLAYER)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_PLAYER);
		RenderSettingsPlayer(Page);
	}
	else if(ActivePage == SETTINGS_TEE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_TEE);
		if(Client()->IsSixup())
			RenderSettingsTee7(Page);
		else
			RenderSettingsTee(Page);
	}
	else if(ActivePage == SETTINGS_APPEARANCE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_APPEARANCE);
		RenderSettingsAppearance(Page);
	}
	else if(ActivePage == SETTINGS_CONTROLS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CONTROLS);
		m_MenusSettingsControls.Render(Page);
	}
	else if(ActivePage == SETTINGS_GRAPHICS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GRAPHICS);
		RenderSettingsGraphics(Page);
	}
	else if(ActivePage == SETTINGS_SOUND)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_SOUND);
		RenderSettingsSound(Page);
	}
	else if(ActivePage == SETTINGS_DDNET)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_DDNET);
		RenderSettingsDDNet(Page);
	}
	else if(ActivePage == SETTINGS_ASSETS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_ASSETS);
		RenderSettingsAssets(Page);
	}
	else if(ActivePage == SETTINGS_TCLIENT)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_LANGUAGE);
		RenderSettingsTClient(Page);
	}
	else if(ActivePage == SETTINGS_PROFILES)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GENERAL);
		RenderSettingsTClientProfiles(Page);
	}
	else if(ActivePage == SETTINGS_CONFIGS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_PLAYER);
		RenderSettingsTClientConfigs(Page);
	}
	else if(ActivePage == SETTINGS_FEX)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		RenderSettingsFeX(Page);
	}
	else if(ActivePage == SETTINGS_CREDITS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CREDITS);
		RenderSettingsCredits(Page);
	}
	else
	{
		dbg_assert_failed("ui_settings_page invalid");
	}
}

bool CMenus::RenderHslaScrollbars(CUIRect *pRect, unsigned int *pColor, bool Alpha, float DarkestLight)
{
	const unsigned PrevPackedColor = *pColor;
	ColorHSLA Color(*pColor, Alpha);
	const ColorHSLA OriginalColor = Color;
	const char *apLabels[] = {Localize("Hue"), Localize("Sat."), Localize("Lht."), Localize("Alpha")};
	const float SizePerEntry = 20.0f;
	const float MarginPerEntry = 5.0f;
	const float PreviewMargin = 2.5f;
	const float PreviewHeight = 40.0f + 2 * PreviewMargin;
	const float OffY = (SizePerEntry + MarginPerEntry) * (3 + (Alpha ? 1 : 0)) - PreviewHeight;

	CUIRect Preview;
	pRect->VSplitLeft(PreviewHeight, &Preview, pRect);
	Preview.HSplitTop(OffY / 2.0f, nullptr, &Preview);
	Preview.HSplitTop(PreviewHeight, &Preview, nullptr);

	Preview.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);
	Preview.Margin(PreviewMargin, &Preview);
	Preview.Draw(color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight)), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);

	auto &&RenderHueRect = [&](CUIRect *pColorRect) {
		float CurXOff = pColorRect->x;
		const float SizeColor = pColorRect->w / 6;

		// red to yellow
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 0, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		// yellow to green
		CurXOff += SizeColor;
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// green to turquoise
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// turquoise to blue
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 1, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// blue to purple
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// purple to red
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}
	};

	auto &&RenderSaturationRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.s = 0.0f;
		RightColor.s = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderLightingRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.l = DarkestLight;
		RightColor.l = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderAlphaRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColorFull) {
		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(0.0f));
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(1.0f));

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	for(int i = 0; i < 3 + Alpha; i++)
	{
		CUIRect Button, Label;
		pRect->HSplitTop(SizePerEntry, &Button, pRect);
		pRect->HSplitTop(MarginPerEntry, nullptr, pRect);
		Button.VSplitLeft(140.0f, &Label, &Button);
		Label.VMargin(10.0f, &Label);

		Button.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 1.0f);

		CUIRect Rail;
		Button.Margin(2.0f, &Rail);

		char aBuf[32];

		// Hue
		if(i == 0)
			str_format(aBuf, sizeof(aBuf), "%s: %.1f° (%03d)", apLabels[i], Color[i] * 360.0f, round_to_int(Color[i] * 255.0f));
		// Lht
		else if(i == 2)
		{
			// handle internal light clamping, see `UnclampLighting`
			float Lht = DarkestLight + Color[i] * (1.0f - DarkestLight);
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Lht * 100.0f, round_to_int(Color[i] * 255.0f));
		}
		// Sat and Alpha
		else
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Color[i] * 100.0f, round_to_int(Color[i] * 255.0f));
		Ui()->DoLabel(&Label, aBuf, 12.0f, TEXTALIGN_ML);

		ColorRGBA HandleColor;
		Graphics()->TextureClear();
		Graphics()->TrianglesBegin();
		if(i == 0)
		{
			RenderHueRect(&Rail);
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f));
		}
		else if(i == 1)
		{
			RenderSaturationRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f));
		}
		else if(i == 2)
		{
			RenderLightingRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight));
		}
		else if(i == 3)
		{
			RenderAlphaRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight)));
			HandleColor = color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight));
		}
		Graphics()->TrianglesEnd();

		Color[i] = Ui()->DoScrollbarH(&((char *)pColor)[i], &Button, Color[i], &HandleColor);
	}

	if(OriginalColor != Color)
	{
		*pColor = Color.Pack(Alpha);
	}
	return PrevPackedColor != *pColor;
}
