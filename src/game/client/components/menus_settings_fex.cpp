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

	// ---------------------------------------------------------------- interface
	CUIRect Label, Button;
	Left.HSplitTop(26.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("Interface"), 18.0f, TEXTALIGN_ML, TitleProps);
	Left.HSplitTop(4.0f, nullptr, &Left);

	Left.HSplitTop(16.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("Pick the surface every FeX menu is drawn with."), 9.0f, TEXTALIGN_ML, MutedProps);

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

	Left.HSplitTop(10.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiGlassStrength, &g_Config.m_UiGlassStrength, &Button, Localize("Glass strength"), 0, 200, &CUi::ms_LinearScrollbarScale, 0, "%");

	Left.HSplitTop(4.0f, nullptr, &Left);
	Left.HSplitTop(20.0f, &Button, &Left);
	Ui()->DoScrollbarOption(&g_Config.m_UiShine, &g_Config.m_UiShine, &Button, Localize("Light and button shine"), 0, 100, &CUi::ms_LinearScrollbarScale, 0, "%");

	Left.HSplitTop(12.0f, nullptr, &Left);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_UiMenuScene, Localize("Animated map scene"), &g_Config.m_UiMenuScene, &Left, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_UiMenuTee, Localize("Show your tee in the scene"), &g_Config.m_UiMenuTee, &Left, 20.0f);
	DoButton_CheckBoxAutoVMarginAndSet(&g_Config.m_UiMenuPreview, Localize("Load the selected server map"), &g_Config.m_UiMenuPreview, &Left, 20.0f);

	Left.HSplitTop(6.0f, nullptr, &Left);
	Left.HSplitTop(14.0f, &Label, &Left);
	SLabelProperties NoteProps = FaintProps;
	NoteProps.m_MaxWidth = Label.w;
	NoteProps.m_EllipsisAtEnd = true;
	NoteProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Label, Localize("The selected server map is loaded after a short delay and checked against its CRC."), 8.5f, TEXTALIGN_ML, NoteProps);

	Left.HSplitTop(6.0f, nullptr, &Left);
	Left.HSplitTop(28.0f, &Button, &Left);
	{
		CUIRect MapButton, TeeButton, EditButton;
		Button.VSplitLeft(Button.w * 0.35f, &MapButton, &Button);
		Button.VSplitLeft(6.0f, nullptr, &Button);
		Button.VSplitLeft(Button.w * 0.34f, &TeeButton, &Button);
		Button.VSplitLeft(6.0f, nullptr, &Button);
		EditButton = Button;
		static CButtonContainer s_MapButton;
		if(Ui()->DoFeXButton(&s_MapButton, MapButton, FontIcon::IMAGE, Localize("Menu map"), false, false, false, 9.0f))
			g_Config.m_UiSettingsPage = SETTINGS_GENERAL;
		static CButtonContainer s_TeeButton;
		if(Ui()->DoFeXButton(&s_TeeButton, TeeButton, FontIcon::USER, Localize("Player tee"), false, false, false, 9.0f))
			g_Config.m_UiSettingsPage = SETTINGS_PLAYER;
		static CButtonContainer s_EditButton;
		if(Ui()->DoFeXButton(&s_EditButton, EditButton, FontIcon::PEN_TO_SQUARE, Localize("Edit menu"), false, false, false, 9.0f))
			GameClient()->m_Menus.SetShowStart(true);
	}

	Left.HSplitTop(8.0f, nullptr, &Left);
	Left.HSplitTop(14.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("Scene off restores the classic camera orbit."), 8.5f, TEXTALIGN_ML, FaintProps);
	Left.HSplitTop(14.0f, &Label, &Left);
	Ui()->DoLabel(&Label, Localize("The map and day/night theme come from Menu map & theme."), 8.5f, TEXTALIGN_ML, FaintProps);

	// -------------------------------------------------------------------- about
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
		Localize("The dashboard and the settings shell use the same widgets."),
		Localize("The menu previews the selected server's actual map."),
		Localize("A shared widget layer provides the clock and editable layout."),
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

	Right.HSplitTop(12.0f, nullptr, &Right);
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
	Ui()->DoLabel(&Label, Localize("Edit the main menu to choose widgets and the clock surface."), 8.5f, TEXTALIGN_ML, FaintProps);
}
