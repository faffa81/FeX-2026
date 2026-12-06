// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <game/client/components/menus.h>

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/lineinput.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_scrollregion.h>
#include <game/client/ui_theme.h>

#include <game/client/components/fex/passwords.h>
#include <game/client/components/fex/quickactions.h>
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
				SetSettingsPage(SETTINGS_FEX_PASSWORDS);
			if(Ui()->DoFeXButton(&s_aEditorButtons[1], Actions, FontIcon::LIST_UL, Localize("Quick actions"), false, false, true, 8.5f))
				SetSettingsPage(SETTINGS_FEX_QUICKACTIONS);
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

	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		Right.HSplitTop(3.0f, nullptr, &Right);
		static CButtonContainer s_VersionWatermarkToggle;
		if(s_ScrollRegion.AddRect(Row))
		{
			if(DoFeXToggle(Ui(), &s_VersionWatermarkToggle, Row, Localize("Show version and build"), &g_Config.m_FexVersionWatermark))
				g_Config.m_FexVersionWatermark = g_Config.m_FexVersionWatermark ? 0 : 1;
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
		Right.HSplitTop(24.0f, &Row, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_aCursorStyleButtons[3];
			const char *apNames[3] = {Localize("Off"), Localize("Dot"), Localize("Halo")};
			const float Gap = 4.0f;
			const float Width = (Row.w - Gap * 2.0f) / 3.0f;
			for(int i = 0; i < 3; i++)
			{
				CUIRect Choice;
				Row.VSplitLeft(Width, &Choice, &Row);
				if(i < 2)
					Row.VSplitLeft(Gap, nullptr, &Row);
				if(Ui()->DoFeXButton(&s_aCursorStyleButtons[i], Choice, nullptr, apNames[i], g_Config.m_FexCursor == i, false, true, 8.5f))
					g_Config.m_FexCursor = i;
			}
		}
	}

	{
		CUIRect Row;
		Right.HSplitTop(20.0f, &Row, &Right);
		Right.HSplitTop(4.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Row))
			Ui()->DoScrollbarOption(&g_Config.m_FexCursorSize, &g_Config.m_FexCursorSize, &Row, Localize("Cursor size"), 8, 64, &CUi::ms_LinearScrollbarScale, 0, "px");
	}

	{
		CUIRect Preview;
		Right.HSplitTop(56.0f, &Preview, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		if(s_ScrollRegion.AddRect(Preview))
		{
			Preview.Draw(ColorRGBA(0.05f, 0.04f, 0.05f, 0.92f), IGraphics::CORNER_ALL, 8.0f);
			const vec2 Center = Preview.Center();
			const float Time = (float)((double)time_get() / (double)time_freq());
			const float Radius = std::clamp(g_Config.m_FexCursorSize * 0.5f, 6.0f, 26.0f);
			const ColorRGBA Outer = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_FexCursorOuterColor, true)).WithMultipliedAlpha(g_Config.m_FexCursorOuterAlpha / 100.0f);
			const ColorRGBA Inner = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_FexCursorInnerColor, true)).WithMultipliedAlpha(g_Config.m_FexCursorInnerAlpha / 100.0f);
			if(g_Config.m_FexCursor == 2)
			{
				CUIRect RingRect = {Center.x - Radius, Center.y - Radius, Radius * 2.0f, Radius * 2.0f};
				RingRect.Draw(Outer, IGraphics::CORNER_ALL, Radius);
				CUIRect Hole = {Center.x - Radius + 1.6f, Center.y - Radius + 1.6f, (Radius - 1.6f) * 2.0f, (Radius - 1.6f) * 2.0f};
				Hole.Draw(ColorRGBA(0.05f, 0.04f, 0.05f, 1.0f), IGraphics::CORNER_ALL, std::max(1.0f, Radius - 1.6f));
				const float Dot = std::max(3.0f, Radius * 0.22f);
				CUIRect DotRect = {Center.x - Dot, Center.y - Dot, Dot * 2.0f, Dot * 2.0f};
				DotRect.Draw(Inner, IGraphics::CORNER_ALL, Dot);
			}
			else if(g_Config.m_FexCursor == 1)
			{
				const ColorRGBA DotColor = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_FexCursorColor, true));
				CUIRect RingRect = {Center.x - Radius, Center.y - Radius, Radius * 2.0f, Radius * 2.0f};
				RingRect.Draw(DotColor, IGraphics::CORNER_ALL, Radius);
				CUIRect Hole = {Center.x - Radius + 1.6f, Center.y - Radius + 1.6f, (Radius - 1.6f) * 2.0f, (Radius - 1.6f) * 2.0f};
				Hole.Draw(ColorRGBA(0.05f, 0.04f, 0.05f, 1.0f), IGraphics::CORNER_ALL, std::max(1.0f, Radius - 1.6f));
				const float Dot = std::max(2.0f, Radius * 0.22f);
				CUIRect DotRect = {Center.x - Dot, Center.y - Dot, Dot * 2.0f, Dot * 2.0f};
				DotRect.Draw(DotColor, IGraphics::CORNER_ALL, Dot);
			}
			else
			{
				Ui()->DoLabel(&Preview, Localize("Cursor is off"), 8.0f, TEXTALIGN_MC, FeXLabelProps(Theme.m_TextFaint));
			}
		}
	}

	if(g_Config.m_FexCursor == 2)
	{
		FeXSection(Ui(), &Right, Theme, Localize("HALO COLOURS"), s_ScrollRegion);

		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			if(s_ScrollRegion.AddRect(Row))
			{
				static CButtonContainer s_OuterReset;
				DoLine_ColorPicker(&s_OuterReset, 18.0f, 9.0f, 4.0f, &Row, Localize("Outer ring colour"), &g_Config.m_FexCursorOuterColor, ColorRGBA(1.0f, 1.0f, 1.0f), false, nullptr, true);
			}
		}
		{
			CUIRect Row;
			Right.HSplitTop(20.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
				Ui()->DoScrollbarOption(&g_Config.m_FexCursorOuterAlpha, &g_Config.m_FexCursorOuterAlpha, &Row, Localize("Outer ring opacity"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");
		}
		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
			{
				static CButtonContainer s_OuterRainbow;
				if(DoFeXToggle(Ui(), &s_OuterRainbow, Row, Localize("Rainbow outer ring"), &g_Config.m_FexCursorOuterRainbow))
					g_Config.m_FexCursorOuterRainbow = g_Config.m_FexCursorOuterRainbow ? 0 : 1;
			}
		}
		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			if(s_ScrollRegion.AddRect(Row))
			{
				static CButtonContainer s_InnerReset;
				DoLine_ColorPicker(&s_InnerReset, 18.0f, 9.0f, 4.0f, &Row, Localize("Inner dot colour"), &g_Config.m_FexCursorInnerColor, ColorRGBA(1.0f, 1.0f, 1.0f), false, nullptr, true);
			}
		}
		{
			CUIRect Row;
			Right.HSplitTop(20.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
				Ui()->DoScrollbarOption(&g_Config.m_FexCursorInnerAlpha, &g_Config.m_FexCursorInnerAlpha, &Row, Localize("Inner dot opacity"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");
		}
		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
			{
				static CButtonContainer s_InnerRainbow;
				if(DoFeXToggle(Ui(), &s_InnerRainbow, Row, Localize("Rainbow inner dot"), &g_Config.m_FexCursorInnerRainbow))
					g_Config.m_FexCursorInnerRainbow = g_Config.m_FexCursorInnerRainbow ? 0 : 1;
			}
		}
		{
			CUIRect Row;
			Right.HSplitTop(20.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
				Ui()->DoScrollbarOption(&g_Config.m_FexCursorRainbowSpeed, &g_Config.m_FexCursorRainbowSpeed, &Row, Localize("Rainbow speed"), 0, 300, &CUi::ms_LinearScrollbarScale, 0, "%");
		}
		{
			CUIRect Row;
			Right.HSplitTop(20.0f, &Row, &Right);
			Right.HSplitTop(3.0f, nullptr, &Right);
			if(s_ScrollRegion.AddRect(Row))
				Ui()->DoScrollbarOption(&g_Config.m_FexCursorGlow, &g_Config.m_FexCursorGlow, &Row, Localize("Halo glow"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");
		}
	}
	else if(g_Config.m_FexCursor == 1)
	{
		CUIRect Row;
		Right.HSplitTop(22.0f, &Row, &Right);
		if(s_ScrollRegion.AddRect(Row))
		{
			static CButtonContainer s_DotReset;
			DoLine_ColorPicker(&s_DotReset, 18.0f, 9.0f, 4.0f, &Row, Localize("Cursor colour"), &g_Config.m_FexCursorColor, ColorRGBA(1.0f, 1.0f, 1.0f), false, nullptr, true);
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
	str_format(aVersion, sizeof(aVersion), "%s %s", CLIENT_NAME, FEX_VERSION_FULL);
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

namespace
{
	/** Shared glass shell for the two full-width FeX editors. */
	void FeXEditorPage(CUi *pUi, CUIRect MainView, const char *pTitle, const char *pSubtitle, CUIRect *pBody)
	{
		MainView.Draw(ColorRGBA(0.02f, 0.01f, 0.02f, 0.45f), IGraphics::CORNER_ALL, 12.0f);
		pUi->RenderFeXGlass(MainView, 12.0f, EUiGlassSurface::PANEL);
		CUIRect Tint = MainView;
		Tint.HSplitTop(MainView.h * 0.35f, &Tint, nullptr);
		Tint.Draw(ColorRGBA(0.91f, 0.16f, 0.22f, 0.10f), IGraphics::CORNER_T, 12.0f);

		CUIRect Content = MainView;
		Content.Margin(14.0f, &Content);
		CUIRect Header, Body;
		Content.HSplitTop(26.0f, &Header, &Body);
		Body.HSplitTop(8.0f, nullptr, &Body);

		CUIRect Title, Subtitle;
		Header.HSplitTop(14.0f, &Title, &Subtitle);
		SLabelProperties TitleProps;
		TitleProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
		TitleProps.m_EnableWidthCheck = false;
		pUi->DoLabel(&Title, pTitle, 14.0f, TEXTALIGN_ML, TitleProps);
		SLabelProperties SubProps;
		SubProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f));
		SubProps.m_MaxWidth = Subtitle.w;
		SubProps.m_EnableWidthCheck = false;
		SubProps.m_EllipsisAtEnd = true;
		pUi->DoLabel(&Subtitle, pSubtitle, 7.5f, TEXTALIGN_ML, SubProps);
		*pBody = Body;
	}

	bool FeXEditorButton(CUi *pUi, CButtonContainer *pId, CUIRect Rect, const char *pText, bool Accent)
	{
		const bool Hot = pUi->HotItem() == pId;
		const ColorRGBA Fill = Accent ? ColorRGBA(0.91f, 0.16f, 0.22f, Hot ? 0.90f : 0.70f) : ColorRGBA(1.0f, 1.0f, 1.0f, Hot ? 0.14f : 0.07f);
		Rect.Draw(Fill, IGraphics::CORNER_ALL, 5.0f);
		SLabelProperties Props;
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.92f));
		Props.m_EnableWidthCheck = false;
		pUi->DoLabel(&Rect, pText, 8.0f, TEXTALIGN_MC, Props);
		return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
	}

	CScrollRegionParams FeXEditorScrollParams()
	{
		CScrollRegionParams Params;
		Params.m_ScrollUnit = 44.0f;
		Params.m_DirectInput = true;
		Params.m_RailBgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
		Params.m_RailColorTop = ColorRGBA(0.95f, 0.16f, 0.22f, 0.90f);
		Params.m_RailColorBottom = ColorRGBA(0.55f, 0.06f, 0.12f, 0.55f);
		Params.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f);
		Params.m_SliderColorHover = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		Params.m_SliderColorGrabbed = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		return Params;
	}
} // namespace

void CMenus::RenderSettingsFeXPasswords(CUIRect MainView)
{
	static CLineInputBuffered<CPasswords::MAX_LABEL> s_Label;
	static CLineInputBuffered<CPasswords::MAX_NAME> s_Name;
	static CLineInputBuffered<CPasswords::MAX_PASSWORD> s_Password;
	static CScrollRegion s_Scroll;
	static int s_Selected = 0;
	static int s_EditIndex = -1;
	static char s_aError[192] = "";
	static CButtonContainer s_aRows[CPasswords::MAX_ENTRIES];
	static CButtonContainer s_aLogin, s_aRegister, s_aLoginOnly, s_aRemove, s_aCopy, s_aGenerate, s_aAdd;

	CUIRect Body;
	FeXEditorPage(Ui(), MainView, Localize("Saved logins"), Localize("Per-server register and login credentials, stored on this computer only."), &Body);

	CUIRect Form = Body;
	Body.h = std::max(60.0f, Body.h - 96.0f);
	Form.y = Body.y + Body.h + 10.0f;
	Form.h = 86.0f;

	const std::vector<CPasswords::SEntry> &vEntries = GameClient()->m_Passwords.Entries();
	s_Selected = std::clamp(s_Selected, 0, std::max(0, (int)vEntries.size() - 1));

	CUIRect List, Detail;
	Body.VSplitLeft(Body.w * 0.42f, &List, &Detail);
	Detail.VSplitLeft(12.0f, nullptr, &Detail);

	// ---------------------------------------------------------------- the list
	{
		List.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.18f), IGraphics::CORNER_ALL, 8.0f);
		CUIRect Rows = List;
		Rows.Margin(5.0f, &Rows);
		CScrollRegionParams ScrollParams = FeXEditorScrollParams();
		s_Scroll.Begin(&Rows, &ScrollParams);
		Rows.h = std::max(Rows.h, (float)vEntries.size() * 24.0f);

		for(int i = 0; i < (int)vEntries.size() && i < CPasswords::MAX_ENTRIES; i++)
		{
			CUIRect Row;
			Rows.HSplitTop(22.0f, &Row, &Rows);
			Rows.HSplitTop(2.0f, nullptr, &Rows);
			if(!s_Scroll.AddRect(Row))
				continue;
			if(i == s_Selected)
				Row.Draw(ColorRGBA(0.91f, 0.16f, 0.22f, 0.24f), IGraphics::CORNER_ALL, 4.0f);
			SLabelProperties Props;
			Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, i == s_Selected ? 0.98f : 0.70f));
			Props.m_MaxWidth = Row.w - 8.0f;
			Props.m_EnableWidthCheck = false;
			Props.m_EllipsisAtEnd = true;
			CUIRect Label = Row;
			Label.x += 6.0f;
			Label.w -= 10.0f;
			char aRowLabel[CPasswords::MAX_SERVER + 16];
			if(vEntries[i].m_aLabel[0])
				str_copy(aRowLabel, vEntries[i].m_aLabel);
			else
				str_format(aRowLabel, sizeof(aRowLabel), Localize("%s (auto)"), vEntries[i].m_aServer);
			Ui()->DoLabel(&Label, aRowLabel, 8.5f, TEXTALIGN_ML, Props);
			if(Ui()->DoButtonLogic(&s_aRows[i], 0, &Row, BUTTONFLAG_LEFT))
			{
				s_Selected = i;
				s_EditIndex = i;
				s_Label.Set(vEntries[i].m_aLabel);
				s_Name.Set(vEntries[i].m_aName);
				s_Password.Set(vEntries[i].m_aPassword);
			}
		}
		if(vEntries.empty())
		{
			CUIRect Empty;
			Rows.HSplitTop(40.0f, &Empty, &Rows);
			Ui()->DoLabel(&Empty, Localize("No saved logins yet. Add the first one below."), 8.0f, TEXTALIGN_TL, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f), Empty.w));
		}
		s_Scroll.End();
	}

	// -------------------------------------------------------------- the detail
	{
		if(vEntries.empty())
		{
			CUIRect Hint;
			Detail.HSplitTop(48.0f, &Hint, &Detail);
			Ui()->DoLabel(&Hint, Localize("Pick a login from the list, or add one with the form below."), 8.5f, TEXTALIGN_TL, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f), Hint.w));
		}
		else
		{
			const CPasswords::SEntry &Entry = vEntries[s_Selected];
			CUIRect Name, Label, Pass, Row1, Row2;
			Detail.HSplitTop(18.0f, &Name, &Detail);
			Detail.HSplitTop(14.0f, &Label, &Detail);
			Detail.HSplitTop(16.0f, &Pass, &Detail);
			Detail.HSplitTop(10.0f, nullptr, &Detail);
			Detail.HSplitTop(22.0f, &Row1, &Detail);
			Detail.HSplitTop(6.0f, nullptr, &Detail);
			Detail.HSplitTop(22.0f, &Row2, &Detail);

			char aBuf[CPasswords::MAX_NAME + CPasswords::MAX_PASSWORD + CPasswords::MAX_SERVER + 48];
			if(Entry.m_aLabel[0])
				str_format(aBuf, sizeof(aBuf), "%s  (%s)", Entry.m_aName, Entry.m_aLabel);
			else
				str_format(aBuf, sizeof(aBuf), "%s  (%s)", Entry.m_aName, Entry.m_aServer);
			SLabelProperties Props;
			Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
			Props.m_MaxWidth = Name.w;
			Props.m_EnableWidthCheck = false;
			Props.m_EllipsisAtEnd = true;
			Ui()->DoLabel(&Name, aBuf, 10.0f, TEXTALIGN_ML, Props);
			Ui()->DoLabel(&Label, Entry.m_aLabel[0] ? Localize("Saved for this account. Pick a button to send it.") : Localize("Auto-login entry for this server: it signs in when you join again."), 7.0f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f), Label.w));
			str_format(aBuf, sizeof(aBuf), Localize("password: %s"), Entry.m_aPassword);
			Ui()->DoLabel(&Pass, aBuf, 8.5f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.68f), Pass.w));

			CUIRect Login, Register, LoginOnly;
			Row1.VSplitLeft(96.0f, &Login, &Row1);
			Row1.VSplitLeft(6.0f, nullptr, &Row1);
			Row1.VSplitLeft(96.0f, &Register, &Row1);
			Row1.VSplitLeft(6.0f, nullptr, &Row1);
			Row1.VSplitLeft(110.0f, &LoginOnly, &Row1);
			if(FeXEditorButton(Ui(), &s_aLogin, Login, Localize("Send /login"), true))
				GameClient()->m_Passwords.Send(s_Selected, CPasswords::MODE_LOGIN);
			if(FeXEditorButton(Ui(), &s_aRegister, Register, Localize("Send /register"), false))
				GameClient()->m_Passwords.Send(s_Selected, CPasswords::MODE_REGISTER);
			if(FeXEditorButton(Ui(), &s_aLoginOnly, LoginOnly, Localize("Password only"), false))
				GameClient()->m_Passwords.Send(s_Selected, CPasswords::MODE_LOGIN_ONLY);

			CUIRect Copy, Remove;
			Row2.VSplitLeft(96.0f, &Copy, &Row2);
			Row2.VSplitLeft(6.0f, nullptr, &Row2);
			Row2.VSplitLeft(96.0f, &Remove, &Row2);
			if(FeXEditorButton(Ui(), &s_aCopy, Copy, Localize("Copy password"), false))
				Input()->SetClipboardText(Entry.m_aPassword);
			if(FeXEditorButton(Ui(), &s_aRemove, Remove, Localize("Remove"), false))
			{
				GameClient()->m_Passwords.Remove(s_Selected);
				s_EditIndex = -1;
				s_Label.Clear();
				s_Name.Clear();
				s_Password.Clear();
			}
		}
	}

	// --------------------------------------------------------------- new entry
	{
		CUIRect Fields, Actions;
		Form.HSplitTop(26.0f, &Fields, &Form);
		Form.HSplitTop(6.0f, nullptr, &Form);
		Form.HSplitTop(22.0f, &Actions, &Form);

		const float FieldWidth = (Fields.w - 12.0f) / 3.0f;
		CUIRect LabelCol, NameCol, PassCol;
		Fields.VSplitLeft(FieldWidth, &LabelCol, &Fields);
		Fields.VSplitLeft(6.0f, nullptr, &Fields);
		Fields.VSplitLeft(FieldWidth, &NameCol, &Fields);
		Fields.VSplitLeft(6.0f, nullptr, &Fields);
		Fields.VSplitLeft(FieldWidth, &PassCol, &Fields);

		auto Column = [&](CUIRect Col, const char *pCaption, CLineInput *pInput) {
			CUIRect Caption, Edit;
			Col.HSplitTop(9.0f, &Caption, &Edit);
			SLabelProperties Props;
			Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f));
			Props.m_EnableWidthCheck = false;
			Ui()->DoLabel(&Caption, pCaption, 6.5f, TEXTALIGN_ML, Props);
			Ui()->DoEditBox(pInput, &Edit, 8.0f);
		};
		Column(LabelCol, Localize("LABEL (OPTIONAL)"), &s_Label);
		Column(NameCol, Localize("PLAYER NAME"), &s_Name);
		Column(PassCol, Localize("PASSWORD"), &s_Password);

		CUIRect Add, Generate, Note;
		Actions.VSplitLeft(70.0f, &Add, &Actions);
		Actions.VSplitLeft(6.0f, nullptr, &Actions);
		Actions.VSplitLeft(90.0f, &Generate, &Actions);
		Actions.VSplitLeft(10.0f, nullptr, &Note);
		Note = Actions;

		const bool Saving = s_EditIndex >= 0 && s_EditIndex < (int)GameClient()->m_Passwords.Entries().size();
		if(FeXEditorButton(Ui(), &s_aAdd, Add, Saving ? Localize("Save changes") : Localize("Add login"), true))
		{
			const char *pServer = Saving && s_EditIndex < (int)GameClient()->m_Passwords.Entries().size() ? GameClient()->m_Passwords.Entries()[s_EditIndex].m_aServer : nullptr;
			const bool Saved = Saving ? GameClient()->m_Passwords.Update(s_EditIndex, s_Label.GetString(), s_Name.GetString(), s_Password.GetString(), pServer) : GameClient()->m_Passwords.Add(s_Label.GetString(), s_Name.GetString(), s_Password.GetString());
			if(Saved)
			{
				s_aError[0] = '\0';
				s_Selected = Saving ? s_EditIndex : (int)GameClient()->m_Passwords.Entries().size() - 1;
				s_EditIndex = -1;
				s_Label.Clear();
				s_Name.Clear();
				s_Password.Clear();
			}
			else
				str_copy(s_aError, Localize("Could not save: fill in the name and password, use a unique label, and join the server first if the label is empty."));
		}
		if(FeXEditorButton(Ui(), &s_aGenerate, Generate, Localize("Generate"), false))
		{
			char aSuggested[CPasswords::MAX_PASSWORD];
			CPasswords::SuggestPassword(aSuggested, sizeof(aSuggested));
			s_Password.Set(aSuggested);
		}
		if(s_aError[0])
			Ui()->DoLabel(&Note, s_aError, 7.0f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 0.65f, 0.65f, 0.85f), Note.w));
		else if(Saving)
		{
			char aNote[192];
			str_format(aNote, sizeof(aNote), Localize("Editing %s. Pick another row or save below."), s_Label.GetString()[0] ? s_Label.GetString() : Localize("an auto-login entry"));
			Ui()->DoLabel(&Note, aNote, 7.0f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f), Note.w));
		}
		else
			Ui()->DoLabel(&Note, Localize("Leave the label empty to remember this server and log in automatically next time."), 7.0f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.35f), Note.w));
	}
}

void CMenus::RenderSettingsFeXQuickActions(CUIRect MainView)
{
	static CLineInputBuffered<CQuickActions::MAX_LABEL> s_Label;
	static CLineInputBuffered<CQuickActions::MAX_STEP> s_Line;
	static int s_Selected = -1;
	static int s_EditIndex = -1;
	static int s_When = 0;
	static int s_Cooldown = 250;
	static char s_aStatus[192] = "";
	static bool s_StatusError = false;
	static bool s_Initialized = false;
	static CButtonContainer s_aAdd, s_aApply, s_aRemove, s_aRun, s_aNew, s_aImport;
	static CButtonContainer s_aCooldownMinus, s_aCooldownPlus, s_aWhen;

	CUIRect Body;
	FeXEditorPage(Ui(), MainView, Localize("Quick actions"), Localize("A bind wheel for console sequences. Pick a slot, edit it, and right-click another slot to swap them."), &Body);

	const std::vector<CQuickActions::SAction> &vActions = GameClient()->m_QuickActions.Actions();
	if(s_Selected >= (int)vActions.size())
		s_Selected = (int)vActions.size() - 1;
	if(s_EditIndex >= (int)vActions.size())
		s_EditIndex = -1;

	auto SetStatus = [&](const char *pText, bool Error) {
		str_copy(s_aStatus, pText);
		s_StatusError = Error;
	};
	auto Load = [&](int Index) {
		if(Index < 0 || Index >= (int)vActions.size())
			return;
		s_Selected = Index;
		s_EditIndex = Index;
		s_Label.Set(vActions[Index].m_aLabel);
		s_Line.Set(vActions[Index].m_vSteps.empty() ? "" : vActions[Index].m_vSteps[0].m_aLine);
		s_When = vActions[Index].m_When;
		s_Cooldown = vActions[Index].m_CooldownMs;
		s_aStatus[0] = '\0';
		s_StatusError = false;
	};
	auto ClearForm = [&]() {
		s_Selected = -1;
		s_EditIndex = -1;
		s_Label.Clear();
		s_Line.Clear();
		s_When = 0;
		s_Cooldown = g_Config.m_FexQaCooldownMs;
		s_aStatus[0] = '\0';
		s_StatusError = false;
	};

	if(!s_Initialized)
	{
		s_Initialized = true;
		if(vActions.empty())
			ClearForm();
		else
			Load(0);
	}

	CUIRect Left, Right;
	Body.VSplitLeft(Body.w * 0.52f, &Left, &Right);
	Right.VSplitLeft(12.0f, nullptr, &Right);

	Left.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.18f), IGraphics::CORNER_ALL, 8.0f);
	Left.Margin(10.0f, &Left);

	CUIRect Caption, Edit;
	Left.HSplitTop(9.0f, &Caption, &Left);
	Ui()->DoLabel(&Caption, Localize("LABEL"), 6.5f, TEXTALIGN_ML, FeXLabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f)));
	Left.HSplitTop(20.0f, &Edit, &Left);
	Ui()->DoEditBox(&s_Label, &Edit, 8.0f);
	Left.HSplitTop(6.0f, nullptr, &Left);

	Left.HSplitTop(9.0f, &Caption, &Left);
	Ui()->DoLabel(&Caption, Localize("CONSOLE LINE"), 6.5f, TEXTALIGN_ML, FeXLabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f)));
	Left.HSplitTop(20.0f, &Edit, &Left);
	Ui()->DoEditBox(&s_Line, &Edit, 8.0f);
	Left.HSplitTop(6.0f, nullptr, &Left);

	CUIRect Meta, Minus, Value, Plus, WhenRect;
	Left.HSplitTop(20.0f, &Meta, &Left);
	Left.HSplitTop(6.0f, nullptr, &Left);
	Meta.VSplitLeft(22.0f, &Minus, &Meta);
	Meta.VSplitLeft(4.0f, nullptr, &Meta);
	Meta.VSplitLeft(86.0f, &Value, &Meta);
	Meta.VSplitLeft(4.0f, nullptr, &Meta);
	Meta.VSplitLeft(22.0f, &Plus, &Meta);
	Meta.VSplitLeft(10.0f, nullptr, &Meta);
	WhenRect = Meta;
	if(FeXEditorButton(Ui(), &s_aCooldownMinus, Minus, "-", false))
		s_Cooldown = std::clamp(s_Cooldown - 50, 0, 5000);
	if(FeXEditorButton(Ui(), &s_aCooldownPlus, Plus, "+", false))
		s_Cooldown = std::clamp(s_Cooldown + 50, 0, 5000);
	char aCooldown[48];
	str_format(aCooldown, sizeof(aCooldown), Localize("Cooldown %d ms"), s_Cooldown);
	Ui()->DoLabel(&Value, aCooldown, 7.5f, TEXTALIGN_MC, FeXLabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.70f)));

	const int WhenIndex = s_When == CQuickActions::WHEN_INGAME ? 1 : s_When == CQuickActions::WHEN_TEAM ? 2 : s_When == CQuickActions::WHEN_SPECTATE ? 3 : 0;
	const char *apWhen[4] = {Localize("Always"), Localize("In game"), Localize("Team"), Localize("Spectate")};
	char aWhen[48];
	str_format(aWhen, sizeof(aWhen), "%s: %s", Localize("When"), apWhen[WhenIndex]);
	if(FeXEditorButton(Ui(), &s_aWhen, WhenRect, aWhen, WhenIndex != 0))
		s_When = WhenIndex == 0 ? CQuickActions::WHEN_INGAME : WhenIndex == 1 ? CQuickActions::WHEN_TEAM : WhenIndex == 2 ? CQuickActions::WHEN_SPECTATE : 0;

	CUIRect Buttons, Add, Apply, Remove, Run;
	Left.HSplitTop(22.0f, &Buttons, &Left);
	Left.HSplitTop(6.0f, nullptr, &Left);
	Buttons.VSplitLeft(58.0f, &Add, &Buttons);
	Buttons.VSplitLeft(5.0f, nullptr, &Buttons);
	Apply = Add;
	if(s_EditIndex >= 0)
	{
		Buttons.VSplitLeft(58.0f, &Apply, &Buttons);
		Buttons.VSplitLeft(5.0f, nullptr, &Buttons);
	}
	Buttons.VSplitLeft(64.0f, &Remove, &Buttons);
	Buttons.VSplitLeft(5.0f, nullptr, &Buttons);
	Run = Buttons;

	if(FeXEditorButton(Ui(), &s_aAdd, Add, Localize("Add"), true))
	{
		if(GameClient()->m_QuickActions.AddAction(s_Label.GetString(), s_Line.GetString()))
		{
			Load((int)vActions.size() - 1);
			SetStatus(Localize("Action added."), false);
		}
		else
			SetStatus(Localize("Could not add: fill in a label and a console line, and use a label that is not taken."), true);
	}
	if(s_EditIndex >= 0 && FeXEditorButton(Ui(), &s_aApply, Apply, Localize("Save"), false))
	{
		if(GameClient()->m_QuickActions.UpdateAction(s_EditIndex, s_Label.GetString(), s_Line.GetString(), s_Cooldown, s_When))
			SetStatus(Localize("Changes saved."), false);
		else
			SetStatus(Localize("Could not save: fill in a label and a console line, and use a label that is not taken."), true);
	}
	if(s_Selected >= 0 && FeXEditorButton(Ui(), &s_aRemove, Remove, Localize("Remove"), false))
	{
		const int Removed = s_Selected;
		GameClient()->m_QuickActions.RemoveAction(Removed);
		if(vActions.empty())
			ClearForm();
		else
			Load(std::min(Removed, (int)vActions.size() - 1));
		SetStatus(Localize("Action removed."), false);
	}
	if(s_Selected >= 0 && FeXEditorButton(Ui(), &s_aRun, Run, Localize("Run"), false))
		GameClient()->m_QuickActions.RunAction(s_Selected, false);

	CUIRect Second, NewButton, Import;
	Left.HSplitTop(22.0f, &Second, &Left);
	Left.HSplitTop(6.0f, nullptr, &Left);
	Second.VSplitLeft(58.0f, &NewButton, &Second);
	Second.VSplitLeft(5.0f, nullptr, &Second);
	Import = Second;
	if(FeXEditorButton(Ui(), &s_aNew, NewButton, Localize("New"), false))
	{
		ClearForm();
		SetStatus(Localize("New action. Fill in the fields and press Add."), false);
	}
	if(FeXEditorButton(Ui(), &s_aImport, Import, Localize("Import bind wheel"), false))
	{
		const int Before = (int)vActions.size();
		GameClient()->m_QuickActions.ImportBindwheel();
		const int Imported = (int)vActions.size() - Before;
		if(Imported > 0)
			Load((int)vActions.size() - 1);
		if(Imported > 0)
		{
			char aImported[64];
			str_format(aImported, sizeof(aImported), Localize("Imported %d bind wheel actions."), Imported);
			SetStatus(aImported, false);
		}
		else
			SetStatus(Localize("No new bind wheel entries to import."), false);
	}

	CUIRect Status;
	Left.HSplitTop(18.0f, &Status, &Left);
	if(s_aStatus[0])
	{
		SLabelProperties Props = FeXWrappedProps(s_StatusError ? ColorRGBA(1.0f, 0.55f, 0.55f, 0.90f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f), Status.w);
		Ui()->DoLabel(&Status, s_aStatus, 7.0f, TEXTALIGN_ML, Props);
	}

	Left.HSplitTop(4.0f, nullptr, &Left);
	if(s_Selected >= 0 && s_Selected < (int)vActions.size())
	{
		const CQuickActions::SAction &Action = vActions[s_Selected];
		CUIRect Title;
		Left.HSplitTop(12.0f, &Title, &Left);
		char aTitle[96];
		str_format(aTitle, sizeof(aTitle), Localize("STEPS (%d)"), (int)Action.m_vSteps.size());
		Ui()->DoLabel(&Title, aTitle, 6.5f, TEXTALIGN_ML, FeXLabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f)));

		const int MaxRows = std::max(0, (int)(Left.h / 14.0f));
		for(int i = 0; i < (int)Action.m_vSteps.size() && i < 5 && i < MaxRows; i++)
		{
			CUIRect Line;
			Left.HSplitTop(13.0f, &Line, &Left);
			char aLine[CQuickActions::MAX_STEP + 32];
			if(Action.m_vSteps[i].m_aToggle[0])
				str_format(aLine, sizeof(aLine), "%d. [if %s] %s", i + 1, Action.m_vSteps[i].m_aToggle, Action.m_vSteps[i].m_aLine);
			else
				str_format(aLine, sizeof(aLine), "%d. %s%s", i + 1, Action.m_vSteps[i].m_Hold ? "[hold] " : "", Action.m_vSteps[i].m_aLine);
			Ui()->DoLabel(&Line, aLine, 7.2f, TEXTALIGN_ML, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.60f), Line.w));
		}
		if((int)Action.m_vSteps.size() > std::min(5, MaxRows))
		{
			CUIRect More;
			Left.HSplitTop(12.0f, &More, &Left);
			char aMore[64];
			str_format(aMore, sizeof(aMore), Localize("... and %d more. Extra steps are kept when saving."), (int)Action.m_vSteps.size() - std::min(5, MaxRows));
			Ui()->DoLabel(&More, aMore, 6.5f, TEXTALIGN_ML, FeXLabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.35f)));
		}
	}
	else
	{
		CUIRect Hint;
		Left.HSplitTop(34.0f, &Hint, &Left);
		Ui()->DoLabel(&Hint, Localize("Select a slot on the wheel to edit it, or press New to add an action."), 7.5f, TEXTALIGN_TL, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f), Hint.w));
	}

	Right.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.18f), IGraphics::CORNER_ALL, 8.0f);
	Right.Margin(10.0f, &Right);
	CUIRect WheelArea, WheelHint;
	Right.HSplitBottom(24.0f, &WheelArea, &WheelHint);
	const float Radius = std::max(30.0f, std::min(WheelArea.w, WheelArea.h) / 2.0f - 10.0f);
	const vec2 Center = WheelArea.Center();
	const int Count = (int)vActions.size();
	const float Theta = 2.0f * pi / std::max(1, Count);

	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.35f);
	Graphics()->DrawCircle(Center.x, Center.y, Radius, 64);
	Graphics()->SetColor(0.91f, 0.16f, 0.22f, 0.10f);
	Graphics()->DrawCircle(Center.x, Center.y, Radius * 0.30f, 64);
	Graphics()->QuadsEnd();

	int Hover = -1;
	const vec2 Mouse = Ui()->MousePos();
	const float MouseDistance = distance(Center, Mouse);
	if(Count > 0 && MouseDistance < Radius && MouseDistance > Radius * 0.25f)
	{
		float MouseAngle = angle(Mouse - Center) + pi / 2.0f;
		if(MouseAngle < 0.0f)
			MouseAngle += 2.0f * pi;
		Hover = std::clamp((int)(MouseAngle / Theta + 0.5f), 0, Count - 1);
		if(Ui()->MouseButtonClicked(0))
			Load(Hover);
		else if(Ui()->MouseButtonClicked(1) && s_Selected >= 0 && Hover != s_Selected)
		{
			if(GameClient()->m_QuickActions.SwapActions(s_Selected, Hover))
			{
				Load(Hover);
				SetStatus(Localize("Slots swapped."), false);
			}
		}
		else if(Ui()->MouseButtonClicked(2))
			Load(Hover);
	}
	else if(MouseDistance <= Radius * 0.25f && Ui()->MouseButtonClicked(0))
		ClearForm();

	for(int i = 0; i < Count; i++)
	{
		const float Angle = -pi / 2.0f + i * Theta;
		const vec2 Pos = Center + direction(Angle) * Radius * 0.70f;
		const float LabelWidth = std::clamp(Radius * 0.60f, 70.0f, 124.0f);
		CUIRect Label = {Pos.x - LabelWidth / 2.0f, Pos.y - 10.0f, LabelWidth, 20.0f};
		const bool Selected = i == s_Selected;
		const bool Hovered = i == Hover;
		TextRender()->TextColor(Selected ? ColorRGBA(1.0f, 0.42f, 0.46f, 1.0f) : Hovered ? ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		Ui()->DoLabel(&Label, vActions[i].m_aLabel, Selected ? 9.5f : Hovered ? 9.0f : 8.0f, TEXTALIGN_MC);
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	CUIRect CenterLabel = {Center.x - 72.0f, Center.y - 20.0f, 144.0f, 40.0f};
	char aCenter[128];
	if(Count == 0)
		str_copy(aCenter, Localize("No actions"));
	else if(s_Selected >= 0 && s_Selected < Count)
		str_format(aCenter, sizeof(aCenter), "%s\n%d steps", vActions[s_Selected].m_aLabel, (int)vActions[s_Selected].m_vSteps.size());
	else
		str_copy(aCenter, Localize("Pick a slot"));
	Ui()->DoLabel(&CenterLabel, aCenter, 8.0f, TEXTALIGN_MC, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.75f), CenterLabel.w));

	Ui()->DoLabel(&WheelHint, Localize("Left click selects · right click swaps · middle click selects"), 7.0f, TEXTALIGN_MC, FeXWrappedProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f), WheelHint.w));
}
