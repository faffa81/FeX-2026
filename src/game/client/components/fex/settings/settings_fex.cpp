// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <game/client/components/menus.h>

#include <base/str.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_scrollregion.h>
#include <game/client/ui_theme.h>
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>
#include <cmath>

namespace
{
	SLabelProperties FeXLabelProps(ColorRGBA Color)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		return Props;
	}

	SLabelProperties FeXWrappedProps(ColorRGBA Color, float MaxWidth)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		Props.m_MaxWidth = MaxWidth;
		Props.m_EllipsisAtEnd = true;
		Props.m_EnableWidthCheck = false;
		return Props;
	}

	CScrollRegionParams FeXScrollParams()
	{
		CScrollRegionParams Params;
		Params.m_ScrollUnit = 44.0f;
		Params.m_ScrollbarMargin = 3.0f;
		Params.m_SliderMinSize = 26.0f;
		Params.m_RailBgColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f);
		Params.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f);
		Params.m_SliderColorHover = ColorRGBA(1.0f, 1.0f, 1.0f, 0.70f);
		Params.m_SliderColorGrabbed = ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f);
		return Params;
	}

	/** Page heading that scrolls with the content. */
	void FeXHeading(CUi *pUi, CUIRect *pRect, const SUiThemeStyle &Theme, const char *pTitle, const char *pSubtitle, CScrollRegion &ScrollRegion)
	{
		CUIRect Header, Title, Subtitle;
		pRect->HSplitTop(26.0f, &Header, pRect);
		Header.HSplitTop(26.0f, &Title, &Subtitle);
		pRect->HSplitTop(18.0f, &Subtitle, pRect);
		pRect->HSplitTop(14.0f, nullptr, pRect);

		CUIRect Block = Header;
		Block.h += 18.0f;
		if(ScrollRegion.AddRect(Block))
		{
			pUi->DoLabel(&Title, pTitle, 19.0f, TEXTALIGN_ML, FeXLabelProps(Theme.m_Text));
			pUi->DoLabel(&Subtitle, pSubtitle, 9.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextMuted, Subtitle.w));
		}
	}

	void FeXSection(CUi *pUi, CUIRect *pRect, const SUiThemeStyle &Theme, const char *pText, CScrollRegion &ScrollRegion)
	{
		CUIRect Label;
		pRect->HSplitTop(15.0f, &Label, pRect);
		pRect->HSplitTop(5.0f, nullptr, pRect);
		if(ScrollRegion.AddRect(Label))
			pUi->DoLabel(&Label, pText, 7.5f, TEXTALIGN_ML, FeXLabelProps(Theme.m_TextFaint));
	}

	/** Small FeX toggle row with an animated knob. */
	bool DoFeXToggle(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, int *pValue)
	{
		if(Rect.w < 40.0f || Rect.h < 8.0f)
			return false;

		CAnimator &Animator = CAnimations::Animator(pId);
		Animator.Select(*pValue != 0);
		const bool Hovered = pUi->HotItem() == pId;
		Animator.Hover(Hovered);
		const bool Instant = CAnimations::ReducedMotion() || CAnimations::Off();
		const float Hover = Instant ? (Hovered ? 1.0f : 0.0f) : Animator.HoverValue();
		const float Selected = Instant ? (*pValue != 0 ? 1.0f : 0.0f) : Animator.SelectValue();
		const SUiThemeStyle Theme = CUiTheme::Style();

		Rect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.025f + 0.03f * Hover + 0.02f * Selected), IGraphics::CORNER_ALL, 7.0f);

		CUIRect Text = Rect;
		CUIRect Track;
		Text.VSplitRight(36.0f, &Text, &Track);
		Track.w = 28.0f;
		Track.h = 15.0f;
		Track.x = Rect.x + Rect.w - Track.w - 4.0f;
		Track.y = Rect.y + (Rect.h - Track.h) * 0.5f;

		pUi->RenderFeXToggle(Track, Selected, Hover);

		pUi->DoLabel(&Text, pLabel, 9.0f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.78f), Text.w));
		return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
	}

} // namespace

void CMenus::RenderSettingsFeX(CUIRect MainView)
{
	// The two FeX editors are full-width pages of their own, so a row in this
	// page opens one and the header row is replaced by a back button.
	static int s_Editor = 0;
	if(s_Editor != 0)
	{
		CUIRect Back;
		MainView.HSplitTop(22.0f, &Back, &MainView);
		MainView.HSplitTop(6.0f, nullptr, &MainView);
		static CButtonContainer s_aBackButtons[2];
		CButtonContainer &BackButton = s_aBackButtons[s_Editor - 1];
		Back.w = 90.0f;
		Back.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Ui()->HotItem() == &BackButton ? 0.12f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		Ui()->DoLabel(&Back, Localize("< Back"), 9.0f, TEXTALIGN_MC);
		if(Ui()->DoButtonLogic(&BackButton, 0, &Back, BUTTONFLAG_LEFT))
			s_Editor = 0;

		if(s_Editor == 1)
			RenderSettingsTClientPasswords(MainView);
		else
			RenderSettingsTClientQuickActions(MainView);
		return;
	}

	const SUiThemeStyle Theme = CUiTheme::Style();

	static CScrollRegion s_ScrollRegion;
	CScrollRegionParams ScrollParams = FeXScrollParams();
	s_ScrollRegion.Begin(&MainView, &ScrollParams);

	CUIRect Content = MainView;
	FeXHeading(Ui(), &Content, Theme, Localize("FeX"), Localize("Menu layout and motion, tuned for this client."), s_ScrollRegion);

	// The FeX menu: one row for the ClickGUI and the links this client ships
	// with, so both GUIs offer the same destinations.
	{
		CUIRect Row;
		Content.HSplitTop(24.0f, &Row, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		static CButtonContainer s_aMenuButtons[4];
		const char *apLabels[4] = {Localize("ClickGUI"), Localize("Discord"), Localize("GitHub"), Localize("Changelog")};
		const char *apIcons[4] = {FontIcon::LAYER_GROUP, FontIcon::COMMENT, FontIcon::ARROW_UP_RIGHT_FROM_SQUARE, FontIcon::NEWSPAPER};
		const float Gap = 4.0f;
		const float Width = (Row.w - Gap * 3.0f) / 4.0f;
		for(int i = 0; i < 4; i++)
		{
			CUIRect Button;
			Row.VSplitLeft(Width, &Button, &Row);
			if(i < 3)
				Row.VSplitLeft(Gap, nullptr, &Row);
			if(!s_ScrollRegion.AddRect(Button))
				continue;
			if(Ui()->DoFeXButton(&s_aMenuButtons[i], Button, apIcons[i], apLabels[i], false, true, true, 8.5f))
			{
				if(i == 0)
					m_ClickGui.Toggle();
				else if(i == 1)
					Client()->ViewLink("https://discord.gg/gH4Qhgjtah");
				else if(i == 2)
					Client()->ViewLink("https://github.com/faffa81/FeX-2026");
				else
					Client()->ViewLink("https://faffa81.github.io/FeXSite/changelog");
			}
		}
	}

	// Dedicated FeX editors for the two components that used to sit in the
	// TClient settings only.
	{
		CUIRect Row;
		Content.HSplitTop(24.0f, &Row, &Content);
		Content.HSplitTop(8.0f, nullptr, &Content);
		static CButtonContainer s_aEditorButtons[2];
		if(s_ScrollRegion.AddRect(Row))
		{
			CUIRect Logins, Actions;
			Row.VSplitMid(&Logins, &Actions, 6.0f);
			if(Ui()->DoFeXButton(&s_aEditorButtons[0], Logins, FontIcon::KEY, Localize("Saved logins"), false, false, true, 8.5f))
				s_Editor = 1;
			if(Ui()->DoFeXButton(&s_aEditorButtons[1], Actions, FontIcon::LIST_UL, Localize("Quick actions"), false, false, true, 8.5f))
				s_Editor = 2;
		}
	}

	CUIRect Left, Right;
	Content.VSplitMid(&Left, &Right, 26.0f);
	Left.VMargin(4.0f, &Left);
	Right.VMargin(4.0f, &Right);

	// ------------------------------------------------------------------ left
	FeXSection(Ui(), &Left, Theme, Localize("MAIN MENU"), s_ScrollRegion);

	static CButtonContainer s_aBackgroundButtons[5];
	const char *apBackgroundNames[5] = {Localize("Menu map"), Localize("Aurora"), Localize("Dusk"), Localize("Mint"), Localize("Accent")};
	for(int Row = 0; Row < 2; ++Row)
	{
		CUIRect Buttons;
		Left.HSplitTop(24.0f, &Buttons, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(!s_ScrollRegion.AddRect(Buttons))
			continue;

		const int Count = Row == 0 ? 3 : 2;
		const int First = Row == 0 ? 0 : 3;
		const float Gap = 4.0f;
		const float Width = (Buttons.w - Gap * (Count - 1)) / Count;
		for(int i = 0; i < Count; ++i)
		{
			CUIRect Choice;
			Buttons.VSplitLeft(Width, &Choice, &Buttons);
			if(i < Count - 1)
				Buttons.VSplitLeft(Gap, nullptr, &Buttons);
			if(Ui()->DoFeXButton(&s_aBackgroundButtons[First + i], Choice, nullptr, apBackgroundNames[First + i], g_Config.m_UiMenuBackground == First + i, false, true, 8.5f))
				g_Config.m_UiMenuBackground = First + i;
		}
	}

	{
		CUIRect Row;
		Left.HSplitTop(20.0f, &Row, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
			Ui()->DoScrollbarOption(&g_Config.m_UiMenuBackgroundDim, &g_Config.m_UiMenuBackgroundDim, &Row, Localize("Background dim"), 0, 80, &CUi::ms_LinearScrollbarScale, 0, "%");
	}

	static CButtonContainer s_aToggleIds[4];
	{
		CUIRect Row;
		Left.HSplitTop(22.0f, &Row, &Left);
		Left.HSplitTop(3.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
		{
			if(DoFeXToggle(Ui(), &s_aToggleIds[1], Row, Localize("Animated map camera"), &g_Config.m_UiMenuScene))
				g_Config.m_UiMenuScene = g_Config.m_UiMenuScene ? 0 : 1;
		}
	}

	Left.HSplitTop(6.0f, nullptr, &Left);
	FeXSection(Ui(), &Left, Theme, Localize("LANGUAGE"), s_ScrollRegion);

	// FeX is translated into English and German for now. The buttons set the
	// same language file as the general language page, so the switch is live.
	{
		CUIRect Row;
		Left.HSplitTop(24.0f, &Row, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_aLanguageButtons[2];
			const char *apLanguageNames[2] = {"English", "Deutsch"};
			const char *apLanguageFiles[2] = {"", "languages/german.txt"};
			const float Gap = 4.0f;
			const float Width = (Row.w - Gap) / 2.0f;
			for(int i = 0; i < 2; ++i)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 1)
					Row.VSplitLeft(Gap, nullptr, &Row);
				const bool Active = i == 0 ? g_Config.m_ClLanguagefile[0] == '\0' : str_comp(g_Config.m_ClLanguagefile, apLanguageFiles[i]) == 0;
				if(Ui()->DoFeXButton(&s_aLanguageButtons[i], Choice, nullptr, apLanguageNames[i], Active, false, true, 8.5f))
				{
					str_copy(g_Config.m_ClLanguagefile, apLanguageFiles[i]);
					GameClient()->OnLanguageChange();
				}
			}
		}
	}

	{
		CUIRect Hint;
		Left.HSplitTop(20.0f, &Hint, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Hint))
			Ui()->DoLabel(&Hint, Localize("FeX is translated into English and German for now."), 8.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Hint.w));
	}

	Left.HSplitTop(6.0f, nullptr, &Left);
	FeXSection(Ui(), &Left, Theme, Localize("FAST INPUT"), s_ScrollRegion);

	{
		CUIRect Row;
		Left.HSplitTop(22.0f, &Row, &Left);
		Left.HSplitTop(3.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_FastInputToggle;
			if(DoFeXToggle(Ui(), &s_FastInputToggle, Row, Localize("FeX fast input"), &g_Config.m_FexFastInput))
			{
				g_Config.m_FexFastInput = g_Config.m_FexFastInput ? 0 : 1;
				// Only one prediction may own the lead, so the TClient one yields.
				if(g_Config.m_FexFastInput)
					g_Config.m_TcFastInput = 0;
			}
		}
	}

	{
		CUIRect Row;
		Left.HSplitTop(22.0f, &Row, &Left);
		Left.HSplitTop(3.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row) && g_Config.m_FexFastInput)
		{
			static CButtonContainer s_FastInputOthersToggle;
			if(DoFeXToggle(Ui(), &s_FastInputOthersToggle, Row, Localize("Apply to others"), &g_Config.m_FexFastInputOthers))
				g_Config.m_FexFastInputOthers = g_Config.m_FexFastInputOthers ? 0 : 1;
		}
	}

	{
		CUIRect Row, Label, Slider;
		Left.HSplitTop(22.0f, &Row, &Left);
		Left.HSplitTop(3.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
		{
			Row.VSplitLeft(Row.w * 0.55f, &Label, &Slider);
			char aBuf[96];
			str_format(aBuf, sizeof(aBuf), "%s: %.2f", Localize("Lead in ticks"), g_Config.m_FexFastInputTicks / 100.0f);
			Ui()->DoLabel(&Label, aBuf, 9.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_Text, Label.w));
			static CButtonContainer s_LeadSlider;
			const float Value = std::clamp(Ui()->DoScrollbarH(&s_LeadSlider, &Slider, (g_Config.m_FexFastInputTicks - 100) / 400.0f), 0.0f, 1.0f);
			g_Config.m_FexFastInputTicks = std::clamp(100 + (int)std::lround(Value * 400.0f / 5.0f) * 5, 100, 500);
		}
	}

	Left.HSplitTop(6.0f, nullptr, &Left);
	CUIRect MenuButtons, MapButton, EditButton;
	Left.HSplitTop(26.0f, &MenuButtons, &Left);
	Left.HSplitTop(8.0f, nullptr, &Left);
	MenuButtons.VSplitMid(&MapButton, &EditButton, 8.0f);
	static CButtonContainer s_MapButton;
	static CButtonContainer s_EditMenuButton;
	if(s_ScrollRegion.AddRect(MenuButtons))
	{
		if(Ui()->DoFeXButton(&s_MapButton, MapButton, FontIcon::IMAGE, Localize("Menu map"), false, false, false, 9.0f))
			SetSettingsPage(SETTINGS_GENERAL);
		if(Ui()->DoFeXButton(&s_EditMenuButton, EditButton, FontIcon::PEN_TO_SQUARE, Localize("Edit menu"), false, false, false, 9.0f))
			GameClient()->m_Menus.SetShowStart(true);
	}

	// ----------------------------------------------------------------- right
	FeXSection(Ui(), &Right, Theme, Localize("MOTION"), s_ScrollRegion);

	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			if(DoFeXToggle(Ui(), &s_aToggleIds[2], Row, Localize("Enable spring animations"), &g_Config.m_FexUiAnimations))
				g_Config.m_FexUiAnimations = g_Config.m_FexUiAnimations ? 0 : 1;
		}
	}

	{
		CUIRect Row;
		Right.HSplitTop(24.0f, &Row, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			const char *apMotionNames[3] = {Localize("Off"), Localize("Reduced"), Localize("Full")};
			const float Width = (Row.w - 8.0f) / 3.0f;
			static CButtonContainer s_aMotionButtons[3];
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 2)
					Row.VSplitLeft(4.0f, nullptr, &Row);
				if(Ui()->DoFeXButton(&s_aMotionButtons[i], Choice, nullptr, apMotionNames[i], g_Config.m_FexUiMotion == i, false, true, 8.5f))
					g_Config.m_FexUiMotion = i;
			}
		}
	}

	{
		CUIRect Row;
		Right.HSplitTop(20.0f, &Row, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
			Ui()->DoScrollbarOption(&g_Config.m_FexUiAnimSpeed, &g_Config.m_FexUiAnimSpeed, &Row, Localize("Motion speed"), 50, 200, &CUi::ms_LinearScrollbarScale, 0, "%");
	}

	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			if(DoFeXToggle(Ui(), &s_aToggleIds[3], Row, Localize("Show animation debug"), &g_Config.m_FexUiAnimDebug))
				g_Config.m_FexUiAnimDebug = g_Config.m_FexUiAnimDebug ? 0 : 1;
		}
	}

	Right.HSplitTop(8.0f, nullptr, &Right);
	FeXSection(Ui(), &Right, Theme, Localize("SHORTCUTS"), s_ScrollRegion);

	{
		CUIRect Row;
		Right.HSplitTop(28.0f, &Row, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		static CButtonContainer s_ClickGuiButton;
		if(s_ScrollRegion.AddRect(Row))
		{
			if(Ui()->DoFeXButton(&s_ClickGuiButton, Row, FontIcon::LAYER_GROUP, Localize("Open the ClickGUI (Right shift)"), false, true, true, 9.0f))
				m_ClickGui.Toggle();
		}
	}

	{
		CUIRect Row, Browser, Discord;
		Right.HSplitTop(26.0f, &Row, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		Row.VSplitMid(&Browser, &Discord, 8.0f);
		static CButtonContainer s_BrowserButton;
		static CButtonContainer s_DiscordButton;
		if(s_ScrollRegion.AddRect(Row))
		{
			if(Ui()->DoFeXButton(&s_BrowserButton, Browser, FontIcon::NETWORK_WIRED, Localize("Server browser"), false, false, false, 8.5f))
			{
				GameClient()->m_Menus.SetShowStart(false);
				GameClient()->m_Menus.SetMenuPage(PAGE_INTERNET);
			}
			if(Ui()->DoFeXButton(&s_DiscordButton, Discord, FontIcon::COMMENT, Localize("Discord"), false, false, false, 8.5f))
				Client()->ViewLink("https://discord.gg/gH4Qhgjtah");
		}
	}

	s_ScrollRegion.End();
}

void CMenus::RenderSettingsFeXTheme(CUIRect MainView)
{
	const SUiThemeStyle Theme = CUiTheme::Style();

	static CScrollRegion s_ScrollRegion;
	CScrollRegionParams ScrollParams = FeXScrollParams();
	s_ScrollRegion.Begin(&MainView, &ScrollParams);

	CUIRect Content = MainView;
	FeXHeading(Ui(), &Content, Theme, Localize("Theme"), Localize("Surfaces, glass and the shape of every control."), s_ScrollRegion);

	CUIRect Left, Right;
	Content.VSplitMid(&Left, &Right, 26.0f);
	Left.VMargin(4.0f, &Left);
	Right.VMargin(4.0f, &Right);

	// ------------------------------------------------------------------ left
	FeXSection(Ui(), &Left, Theme, Localize("SURFACE"), s_ScrollRegion);

	{
		CUIRect Row;
		Left.HSplitTop(28.0f, &Row, &Left);
		Left.HSplitTop(5.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
		{
			const float Gap = 6.0f;
			const float Width = (Row.w - 2.0f * Gap) / 3.0f;
			static CButtonContainer s_aThemeButtons[3];
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 2)
					Row.VSplitLeft(Gap, nullptr, &Row);
				if(Ui()->DoFeXButton(&s_aThemeButtons[i], Choice, nullptr, Localize(CUiTheme::Name((EUiTheme)i)), (int)Theme.m_Theme == i, false, true, 8.5f))
					g_Config.m_UiTheme = i;
			}
		}
	}

	{
		CUIRect Description;
		Left.HSplitTop(28.0f, &Description, &Left);
		Left.HSplitTop(5.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Description))
			Ui()->DoLabel(&Description, Localize(CUiTheme::Description(Theme.m_Theme)), 8.5f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Description.w));
	}

	if(!Ui()->Graphics()->IsGlassSupported())
	{
		CUIRect Warning;
		Left.HSplitTop(16.0f, &Warning, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Warning))
			Ui()->DoLabel(&Warning, Localize("Glass needs OpenGL 3.3 without MSAA; flat panels are used."), 8.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Warning.w));
	}

	{
		CUIRect Row;
		Left.HSplitTop(20.0f, &Row, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
			Ui()->DoScrollbarOption(&g_Config.m_UiGlassStrength, &g_Config.m_UiGlassStrength, &Row, Localize("Glass strength"), 0, 200, &CUi::ms_LinearScrollbarScale, 0, "%");
	}

	const struct
	{
		int *m_pValue;
		const char *m_pLabel;
		int m_Max;
	} s_aOpacityOptions[] = {
		{&g_Config.m_UiGlassOpacityLiquid, Localize("Liquid opacity"), 100},
		{&g_Config.m_UiGlassOpacityFrosted, Localize("Frosted opacity"), 100},
		{&g_Config.m_UiGlassOpacitySolid, Localize("Normal opacity"), 100},
		{&g_Config.m_UiShine, Localize("Light and button shine"), 100},
	};
	for(const auto &Option : s_aOpacityOptions)
	{
		CUIRect Row;
		Left.HSplitTop(20.0f, &Row, &Left);
		Left.HSplitTop(4.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Row))
			Ui()->DoScrollbarOption(Option.m_pValue, Option.m_pValue, &Row, Option.m_pLabel, 0, Option.m_Max, &CUi::ms_LinearScrollbarScale, 0, "%");
	}

	Left.HSplitTop(4.0f, nullptr, &Left);
	{
		CUIRect Row;
		Left.HSplitTop(26.0f, &Row, &Left);
		static CButtonContainer s_ResetThemeButton;
		if(s_ScrollRegion.AddRect(Row))
		{
			if(Ui()->DoFeXButton(&s_ResetThemeButton, Row, FontIcon::ARROWS_ROTATE, Localize("Reset surface settings"), false, false, true, 8.5f))
			{
				g_Config.m_UiTheme = 0;
				g_Config.m_UiGlassStrength = 80;
				g_Config.m_UiGlassOpacityLiquid = 100;
				g_Config.m_UiGlassOpacityFrosted = 100;
				g_Config.m_UiGlassOpacitySolid = 100;
				g_Config.m_UiShine = 65;
			}
		}
	}

	// ----------------------------------------------------------------- right
	FeXSection(Ui(), &Right, Theme, Localize("BUTTON STYLE"), s_ScrollRegion);

	{
		CUIRect Row;
		Right.HSplitTop(28.0f, &Row, &Right);
		Right.HSplitTop(5.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			const float Gap = 6.0f;
			const float Width = (Row.w - 2.0f * Gap) / 3.0f;
			static CButtonContainer s_aStyleButtons[3];
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 2)
					Row.VSplitLeft(Gap, nullptr, &Row);
				if(Ui()->DoFeXButton(&s_aStyleButtons[i], Choice, nullptr, Localize(CUiTheme::ButtonStyleName((EUiButtonStyle)i)), g_Config.m_UiButtonStyle == i, false, true, 8.5f))
					g_Config.m_UiButtonStyle = i;
			}
		}
	}

	{
		CUIRect Description;
		Right.HSplitTop(28.0f, &Description, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Description))
			Ui()->DoLabel(&Description, Localize(CUiTheme::ButtonStyleDescription(Theme.m_ButtonStyle)), 8.5f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Description.w));
	}

	FeXSection(Ui(), &Right, Theme, Localize("PREVIEW"), s_ScrollRegion);

	static CButtonContainer s_aPreviewButtons[3];
	{
		CUIRect Primary;
		Right.HSplitTop(34.0f, &Primary, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Primary))
			Ui()->DoFeXButton(&s_aPreviewButtons[0], Primary, FontIcon::PLAY, Localize("PLAY"), false, true, true, 13.0f);
	}
	{
		CUIRect Normal;
		Right.HSplitTop(26.0f, &Normal, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Normal))
			Ui()->DoFeXButton(&s_aPreviewButtons[1], Normal, FontIcon::PEN_TO_SQUARE, Localize("Edit menu"), false, false, false, 9.0f);
	}
	{
		CUIRect Active;
		Right.HSplitTop(26.0f, &Active, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Active))
			Ui()->DoFeXButton(&s_aPreviewButtons[2], Active, nullptr, Localize("Selected"), true, false, true, 9.0f);
	}

	{
		CUIRect Hint;
		Right.HSplitTop(24.0f, &Hint, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Hint))
			Ui()->DoLabel(&Hint, Localize("The style applies to every FeX control, including the main menu and this settings shell."), 8.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Hint.w));
	}

	Right.HSplitTop(8.0f, nullptr, &Right);
	FeXSection(Ui(), &Right, Theme, Localize("CLICKGUI"), s_ScrollRegion);

	{
		CUIRect Row;
		Right.HSplitTop(28.0f, &Row, &Right);
		Right.HSplitTop(5.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			const char *apGlassNames[3] = {Localize("Liquid"), Localize("Frosted"), Localize("Solid")};
			const float Gap = 6.0f;
			const float Width = (Row.w - 2.0f * Gap) / 3.0f;
			static CButtonContainer s_aClickGuiGlassButtons[3];
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 2)
					Row.VSplitLeft(Gap, nullptr, &Row);
				if(Ui()->DoFeXButton(&s_aClickGuiGlassButtons[i], Choice, nullptr, apGlassNames[i], g_Config.m_FexClickGuiGlass == i, false, true, 8.5f))
					g_Config.m_FexClickGuiGlass = i;
			}
		}
	}

	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_ClickGuiDynamicsId;
			if(DoFeXToggle(Ui(), &s_ClickGuiDynamicsId, Row, Localize("Animated red gradient"), &g_Config.m_FexClickGuiDynamics))
				g_Config.m_FexClickGuiDynamics = g_Config.m_FexClickGuiDynamics ? 0 : 1;
		}
	}

	Right.HSplitTop(8.0f, nullptr, &Right);
	FeXSection(Ui(), &Right, Theme, Localize("CURSOR"), s_ScrollRegion);

	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_CursorStyleId;
			if(DoFeXToggle(Ui(), &s_CursorStyleId, Row, Localize("FeX cursor (dot with a ring)"), &g_Config.m_FexCursor))
				g_Config.m_FexCursor = g_Config.m_FexCursor ? 0 : 1;
		}
	}

	{
		CUIRect Row, Label, Slider;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			Row.VSplitLeft(Row.w * 0.45f, &Label, &Slider);
			Ui()->DoLabel(&Label, Localize("Cursor size"), 9.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_Text, Label.w));
			static CButtonContainer s_CursorSizeId;
			const float Value = Ui()->DoScrollbarH(&s_CursorSizeId, &Slider, (g_Config.m_FexCursorSize - 8) / 56.0f);
			g_Config.m_FexCursorSize = std::clamp(8 + (int)std::lround(Value * 56.0f), 8, 64);
		}
	}

	{
		CUIRect Row;
		Right.HSplitTop(24.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			static const unsigned s_aCursorColors[] = {0xFFFFFFFF, 0xFF3B30FF, 0xFF9500FF, 0x34C759FF, 0x32ADE6FF, 0xAF52DEFF};
			static CButtonContainer s_aCursorColorButtons[6];
			constexpr int NumColors = (int)(sizeof(s_aCursorColors) / sizeof(s_aCursorColors[0]));
			const float Gap = 6.0f;
			const float Width = (Row.w - Gap * (NumColors - 1)) / NumColors;
			CUIRect Remaining = Row;
			for(int i = 0; i < NumColors; i++)
			{
				CUIRect Swatch;
				Remaining.VSplitLeft(Width, &Swatch, &Remaining);
				if(i < NumColors - 1)
					Remaining.VSplitLeft(Gap, nullptr, &Remaining);
				Swatch.VMargin(2.0f, &Swatch);
				if(g_Config.m_FexCursorColor == s_aCursorColors[i])
				{
					CUIRect Outline = Swatch;
					Outline.x -= 2.0f;
					Outline.y -= 2.0f;
					Outline.w += 4.0f;
					Outline.h += 4.0f;
					Outline.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f), IGraphics::CORNER_ALL, 6.0f);
				}
				Swatch.Draw(color_cast<ColorRGBA>(ColorHSLA(s_aCursorColors[i], true)), IGraphics::CORNER_ALL, 4.0f);
				if(Ui()->DoButtonLogic(&s_aCursorColorButtons[i], 0, &Swatch, BUTTONFLAG_LEFT))
					g_Config.m_FexCursorColor = s_aCursorColors[i];
			}
		}
	}

	s_ScrollRegion.End();
}

void CMenus::RenderSettingsFeXInfo(CUIRect MainView)
{
	const SUiThemeStyle Theme = CUiTheme::Style();

	static CScrollRegion s_ScrollRegion;
	CScrollRegionParams ScrollParams = FeXScrollParams();
	s_ScrollRegion.Begin(&MainView, &ScrollParams);

	CUIRect Content = MainView;
	FeXHeading(Ui(), &Content, Theme, Localize("Info"), Localize("Version, links and what makes this client different."), s_ScrollRegion);

	CUIRect Left, Right;
	Content.VSplitMid(&Left, &Right, 26.0f);
	Left.VMargin(4.0f, &Left);
	Right.VMargin(4.0f, &Right);

	// ------------------------------------------------------------------ left
	FeXSection(Ui(), &Left, Theme, Localize("ABOUT FEX"), s_ScrollRegion);

	char aVersion[96];
	str_format(aVersion, sizeof(aVersion), "%s %s", CLIENT_NAME, CLIENT_RELEASE_VERSION);
	{
		CUIRect Title;
		Left.HSplitTop(34.0f, &Title, &Left);
		if(s_ScrollRegion.AddRect(Title))
			Ui()->DoLabel(&Title, aVersion, 24.0f, TEXTALIGN_ML, FeXLabelProps(Theme.m_Text));
	}

	{
		CUIRect Base;
		Left.HSplitTop(18.0f, &Base, &Left);
		Left.HSplitTop(6.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Base))
		{
			char aBase[160];
			str_format(aBase, sizeof(aBase), Localize("A TClient 10.9.0 fork on DDNet %s."), GAME_RELEASE_VERSION);
			Ui()->DoLabel(&Base, aBase, 9.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextMuted, Base.w));
		}
	}

	{
		CUIRect Lines;
		Left.HSplitTop(42.0f, &Lines, &Left);
		Left.HSplitTop(8.0f, nullptr, &Left);
		if(s_ScrollRegion.AddRect(Lines))
		{
			CUIRect First, Second;
			Lines.HSplitMid(&First, &Second, 2.0f);
			Ui()->DoLabel(&First, Localize("FeX keeps the DDNet game feel and replaces the menu shell with its own glass dashboard."), 8.5f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, First.w));
			Ui()->DoLabel(&Second, Localize("The source, releases and issue tracker live on GitHub."), 8.5f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Second.w));
		}
	}

	static CButtonContainer s_GitHubButton;
	static CButtonContainer s_DiscordButton;
	static CButtonContainer s_WebsiteButton;
	CUIRect LinkRow;
	Left.HSplitTop(68.0f, &LinkRow, &Left);
	Left.HSplitTop(8.0f, nullptr, &Left);
	if(s_ScrollRegion.AddRect(LinkRow))
	{
		CUIRect GitHub, Discord, Website;
		LinkRow.HSplitTop(26.0f, &GitHub, &LinkRow);
		LinkRow.HSplitTop(5.0f, nullptr, &LinkRow);
		LinkRow.HSplitTop(26.0f, &Discord, &Website);
		Discord.VSplitMid(&Discord, &Website, 8.0f);

		if(Ui()->DoFeXButton(&s_GitHubButton, GitHub, FontIcon::ARROW_UP_RIGHT_FROM_SQUARE, Localize("GitHub repository"), false, true, false, 9.0f))
			Client()->ViewLink("https://github.com/faffa81/FeX-2026");
		if(Ui()->DoFeXButton(&s_DiscordButton, Discord, FontIcon::COMMENT, Localize("Discord"), false, false, false, 9.0f))
			Client()->ViewLink("https://discord.gg/gH4Qhgjtah");
		if(Ui()->DoFeXButton(&s_WebsiteButton, Website, FontIcon::EARTH_AMERICAS, Localize("DDNet website"), false, false, false, 9.0f))
			Client()->ViewLink("https://ddnet.org/");
	}

	static CButtonContainer s_CreditsButton;
	CUIRect Credits;
	Left.HSplitTop(26.0f, &Credits, &Left);
	if(s_ScrollRegion.AddRect(Credits))
	{
		if(Ui()->DoFeXButton(&s_CreditsButton, Credits, FontIcon::BOOKMARK, Localize("Credits and contributors"), false, false, true, 8.5f))
			SetSettingsPage(SETTINGS_CREDITS);
	}

	// ----------------------------------------------------------------- right
	FeXSection(Ui(), &Right, Theme, Localize("WHAT YOU GET"), s_ScrollRegion);

	const char *apFeatures[] = {
		Localize("Liquid, frosted and normal surfaces share one theme module."),
		Localize("Five menu backgrounds, a dim slider and per-widget surfaces."),
		Localize("Spring motion that is interruptible and frame-rate independent."),
		Localize("Status colours follow your accent, not a fixed palette."),
		Localize("FeX pages stay separate from the TClient settings."),
	};
	for(const char *pFeature : apFeatures)
	{
		CUIRect Row, Icon, Text;
		Right.HSplitTop(28.0f, &Row, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(!s_ScrollRegion.AddRect(Row))
			continue;
		Icon.x = Row.x;
		Icon.y = Row.y + 5.0f;
		Icon.w = 16.0f;
		Icon.h = 16.0f;
		Text.x = Row.x + 18.0f;
		Text.y = Row.y;
		Text.w = Row.w - 18.0f;
		Text.h = Row.h;
		Ui()->RenderFeXFontIcon(Icon, FontIcon::CIRCLE, 6.0f, Theme.m_Accent);
		Ui()->DoLabel(&Text, pFeature, 9.0f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextMuted, Text.w));
	}

	Right.HSplitTop(8.0f, nullptr, &Right);
	FeXSection(Ui(), &Right, Theme, Localize("UPDATES"), s_ScrollRegion);
	{
		CUIRect Note;
		Right.HSplitTop(40.0f, &Note, &Right);
		Right.HSplitTop(8.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Note))
			Ui()->DoLabel(&Note, Localize("FeX releases are not published yet. Check the repository for the latest build instructions and changelog."), 8.5f, TEXTALIGN_ML, FeXWrappedProps(Theme.m_TextFaint, Note.w));
	}

	static CButtonContainer s_ReleasesButton;
	CUIRect Releases;
	Right.HSplitTop(26.0f, &Releases, &Right);
	if(s_ScrollRegion.AddRect(Releases))
	{
		if(Ui()->DoFeXButton(&s_ReleasesButton, Releases, FontIcon::NEWSPAPER, Localize("Open the changelog"), false, false, true, 8.5f))
			Client()->ViewLink("https://faffa81.github.io/FeXSite/changelog");
	}

	s_ScrollRegion.End();
}
