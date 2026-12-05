#include "menus.h"

#include <base/str.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_theme.h>
#include <game/localization.h>
#include <game/version.h>

void CMenus::RenderSettingsFeX(CUIRect MainView)
{
	const SUiThemeStyle Theme = CUiTheme::Style();

	CUIRect Left, Right;
	MainView.VSplitMid(&Left, &Right, 26.0f);
	Left.VMargin(6.0f, &Left);
	Right.VMargin(6.0f, &Right);

	SLabelProperties TitleProps;
	TitleProps.SetColor(Theme.m_Text);
	SLabelProperties MutedProps;
	MutedProps.SetColor(Theme.m_TextMuted);
	SLabelProperties FaintProps;
	FaintProps.SetColor(Theme.m_TextFaint);

	CUIRect Label, Button;
	Left.HSplitTop(26.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("Interface"), 18.0f, TEXTALIGN_ML, TitleProps);
	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(16.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("One surface system for every FeX menu."), 9.0f, TEXTALIGN_ML, MutedProps);

	Left.HSplitTop(6.0f, nullptr, &Left);
	Left.HSplitTop(30.0f, &Button, &Left);
	{
		const float Gap = 6.0f;
		const float Width = (Button.w - 2.0f * Gap) / 3.0f;
		static CButtonContainer s_aThemeButtons[3];
		for(int i = 0; i < 3; ++i)
		{
			CUIRect ThemeButton;
			Button.VSplitLeft(Width, &ThemeButton, &Button);
			if(i < 2)
				Button.VSplitLeft(Gap, nullptr, &Button);
			if(Ui()->DoFeXButton(&s_aThemeButtons[i], ThemeButton, nullptr, Localize(CUiTheme::Name((EUiTheme)i)), (int)Theme.m_Theme == i, false, true, 9.0f))
				g_Config.m_UiTheme = i;
		}
	}

	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(24.0f, &Label, &Left);
	{
		char aDescription[256];
		str_copy(aDescription, Localize(CUiTheme::Description(Theme.m_Theme)));
		SLabelProperties Props = FaintProps;
		Props.m_MaxWidth = Label.w;
		Props.m_EllipsisAtEnd = true;
		Props.m_EnableWidthCheck = false;
		Ui()->DoLabel(&Label, aDescription, 8.5f, TEXTALIGN_ML, Props);
	}

	if(!Ui()->Graphics()->IsGlassSupported())
	{
		Left.HSplitTop(4.0f, nullptr, &Left);
		Left.HSplitTop(18.0f, &Label, &Left);
		SLabelProperties Props = FaintProps;
		Props.m_MaxWidth = Label.w;
		Props.m_EnableWidthCheck = false;
		Ui()->DoLabel(&Label, Localize("Glass needs OpenGL 3.3 without MSAA; flat panels are used."), 8.5f, TEXTALIGN_ML, Props);
	}

	Left.HSplitTop(9.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiGlassStrength, &g_Config.m_UiGlassStrength, &Button, Localize("Glass strength"), 0, 200, &CUi::ms_LinearScrollbarScale, 0, "%");
	Left.HSplitTop(2.0f, nullptr, &Left);
	Left.HSplitTop(13.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("Frosted glass is always capped at 50%."), 8.0f, TEXTALIGN_ML, FaintProps);

	Left.HSplitTop(5.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiGlassOpacityLiquid, &g_Config.m_UiGlassOpacityLiquid, &Button, Localize("Liquid opacity"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");
	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiGlassOpacityFrosted, &g_Config.m_UiGlassOpacityFrosted, &Button, Localize("Frosted opacity"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");
	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiGlassOpacitySolid, &g_Config.m_UiGlassOpacitySolid, &Button, Localize("Normal opacity"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");

	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiShine, &g_Config.m_UiShine, &Button, Localize("Light and button shine"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");

	// ------------------------------------------------------------- background
	Left.HSplitTop(10.0f, nullptr, &Left);
	Left.HSplitTop(13.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("MAIN MENU BACKGROUND"), 7.5f, TEXTALIGN_ML, FaintProps);
	Left.HSplitTop(4.0f, nullptr, &Left);

	static CButtonContainer s_aBackgroundButtons[5];
	const char *apBackgroundNames[5] = {Localize("Menu map"), Localize("Aurora"), Localize("Dusk"), Localize("Mint"), Localize("Accent")};
	for(int Row = 0; Row < 2; ++Row)
	{
		CUIRect Buttons;
		Left.HSplitTop(24.0f, &Buttons, &Left);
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
			if(Ui()->DoFeXButton(&s_aBackgroundButtons[First + i], Choice, nullptr, apBackgroundNames[First + i], g_Config.m_UiMenuBackground == First + i, false, true, 8.0f))
				g_Config.m_UiMenuBackground = First + i;
		}
		Left.HSplitTop(4.0f, nullptr, &Left);
	}

	Left.HSplitTop(18.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiMenuBackgroundDim, &g_Config.m_UiMenuBackgroundDim, &Button, Localize("Background dim"), 0, 80, &CUi::ms_LinearScrollbarScale, 0, "%");
	Left.HSplitTop(5.0f, nullptr, &Left);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_UiMenuTee, Localize("Show your tee"), &g_Config.m_UiMenuTee, &Left, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_UiMenuScene, Localize("Animated map camera"), &g_Config.m_UiMenuScene, &Left, 20.0f);

	Left.HSplitTop(6.0f, nullptr, &Left);
	Left.HSplitTop(26.0f, &Button, &Left);
	{
		CUIRect MapButton, EditButton;
		Button.VSplitMid(&MapButton, &EditButton, 8.0f);
		static CButtonContainer s_MapButton;
		if(Ui()->DoFeXButton(&s_MapButton, MapButton, FontIcon::IMAGE, Localize("Menu map"), false, false, false, 9.0f))
			g_Config.m_UiSettingsPage = SETTINGS_GENERAL;
		static CButtonContainer s_EditButton;
		if(Ui()->DoFeXButton(&s_EditButton, EditButton, FontIcon::PEN_TO_SQUARE, Localize("Edit menu"), false, false, false, 9.0f))
			GameClient()->m_Menus.SetShowStart(true);
	}

	// ------------------------------------------------------------------ motion
	Left.HSplitTop(10.0f, nullptr, &Left);
	Left.HSplitTop(13.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("MOTION"), 7.5f, TEXTALIGN_ML, FaintProps);
	Left.HSplitTop(4.0f, nullptr, &Left);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_FexUiAnimations, Localize("Enable spring animations"), &g_Config.m_FexUiAnimations, &Left, 20.0f);

	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(23.0f, &Button, &Left);
	{
		const char *apMotionNames[3] = {Localize("Off"), Localize("Reduced"), Localize("Full")};
		const float Width = (Button.w - 8.0f) / 3.0f;
		static CButtonContainer s_aMotionButtons[3];
		for(int i = 0; i < 3; ++i)
		{
			CUIRect Choice;
			Button.VSplitLeft(Width, &Choice, &Button);
			if(i < 2)
				Button.VSplitLeft(4.0f, nullptr, &Button);
			if(Ui()->DoFeXButton(&s_aMotionButtons[i], Choice, nullptr, apMotionNames[i], g_Config.m_FexUiMotion == i, false, true, 8.0f))
				g_Config.m_FexUiMotion = i;
		}
	}

	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_FexUiAnimSpeed, &g_Config.m_FexUiAnimSpeed, &Button, Localize("Motion speed"), 50, 200, &CUi::ms_LinearScrollbarScale, 0, "%");
	Left.HSplitTop(4.0f, nullptr, &Left);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_FexUiAnimDebug, Localize("Show animation debug"), &g_Config.m_FexUiAnimDebug, &Left, 20.0f);

	// ------------------------------------------------------------------- about
	Right.HSplitTop(26.0f, &Label, &Right);
	Ui()->DoLabel(&Label, Localize("About FeX"), 18.0f, TEXTALIGN_ML, TitleProps);
	Right.HSplitTop(4.0f, nullptr, &Right);
	Right.HSplitTop(26.0f, &Label, &Right);
	{
		char aVersion[64];
		str_format(aVersion, sizeof(aVersion), "%s %s", CLIENT_NAME, CLIENT_RELEASE_VERSION);
		Ui()->DoLabel(&Label, aVersion, 16.0f, TEXTALIGN_ML, TitleProps);
	}
	Right.HSplitTop(4.0f, nullptr, &Right);
	Right.HSplitTop(18.0f, &Label, &Right);
	{
		char aBase[128];
		str_format(aBase, sizeof(aBase), Localize("TClient 10.9.0 interface fork on DDNet %s"), GAME_RELEASE_VERSION);
		Ui()->DoLabel(&Label, aBase, 9.0f, TEXTALIGN_ML, MutedProps);
	}

	Right.HSplitTop(12.0f, nullptr, &Right);
	const char *apFeatures[] = {
		Localize("Liquid, frosted and normal surfaces share one theme module."),
		Localize("Five menu backgrounds, a tint and a dim slider are built in."),
		Localize("The PLAY action always opens the server browser."),
		Localize("Spring motion is interruptible and works at any frame rate."),
		Localize("FeX pages stay separate from the TClient settings."),
	};
	for(const char *pFeature : apFeatures)
	{
		CUIRect Icon, Text;
		Right.HSplitTop(20.0f, &Text, &Right);
		Text.VSplitLeft(18.0f, &Icon, &Text);
		Ui()->RenderFeXFontIcon(Icon, FontIcon::CIRCLE, 5.0f, Theme.m_Accent);
		Ui()->DoLabel(&Text, pFeature, 9.5f, TEXTALIGN_ML, MutedProps);
	}

	Right.HSplitTop(8.0f, nullptr, &Right);
	static CButtonContainer s_BackgroundColorResetId;
	DoLine_ColorPicker(&s_BackgroundColorResetId, 20.0f, 8.5f, 2.0f, &Right, Localize("Accent background colour"), &g_Config.m_UiMenuBackgroundColor, ColorRGBA(0.36f, 0.55f, 1.0f, 1.0f), false, nullptr, false);

	Right.HSplitTop(10.0f, nullptr, &Right);
	Right.HSplitTop(26.0f, &Button, &Right);
	{
		CUIRect Upstream, Website;
		Button.VSplitMid(&Upstream, &Website, 8.0f);
		static CButtonContainer s_UpstreamButton;
		if(Ui()->DoFeXButton(&s_UpstreamButton, Upstream, FontIcon::ARROW_UP_RIGHT_FROM_SQUARE, Localize("Upstream TClient"), false, false, false, 9.0f))
			Client()->ViewLink("https://github.com/TaterClient/TClient");
		static CButtonContainer s_WebsiteButton;
		if(Ui()->DoFeXButton(&s_WebsiteButton, Website, FontIcon::EARTH_AMERICAS, Localize("DDNet website"), false, false, false, 9.0f))
			Client()->ViewLink("https://ddnet.org/");
	}

	Right.HSplitTop(12.0f, nullptr, &Right);
	Right.HSplitTop(20.0f, &Label, &Right);
	Ui()->DoLabel(&Label, Localize("Profiles, configs and the war list live under the TClient tab."), 8.5f, TEXTALIGN_ML, FaintProps);
	Right.HSplitTop(12.0f, nullptr, &Right);
	Right.HSplitTop(14.0f, &Label, &Right);
	Ui()->DoLabel(&Label, Localize("Edit the main menu to customize its cards and background."), 8.5f, TEXTALIGN_ML, FaintProps);
}
