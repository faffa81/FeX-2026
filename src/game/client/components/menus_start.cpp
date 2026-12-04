/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include <base/color.h>
#include <base/net.h>

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/serverbrowser.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_theme.h>
#include <game/client/ui_widgets.h>
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
	constexpr float CARD_GAP = 10.0f;
	constexpr int WIDGET_CLOCK = 1 << 0;
	constexpr int WIDGET_QUICK_PLAY = 1 << 1;
	constexpr int WIDGET_BROWSE = 1 << 2;
	constexpr int WIDGET_NEWS = 1 << 3;

	SLabelProperties LabelProps(ColorRGBA Color)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		return Props;
	}

	ColorRGBA AccentColor()
	{
		return color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true)).WithAlpha(1.0f);
	}

	const char *Icon(const char *pIcon)
	{
		return g_Config.m_ClShowStartMenuImages ? pIcon : nullptr;
	}

	void FormatAddress(const CServerInfo *pInfo, char *pBuffer, int BufferSize)
	{
		pBuffer[0] = '\0';
		if(pInfo != nullptr && pInfo->m_NumAddresses > 0)
			net_addr_str(&pInfo->m_aAddresses[0], pBuffer, BufferSize, true);
	}

	CUIRect TakeTop(CUIRect *pRect, float Height, float Gap = CARD_GAP)
	{
		CUIRect Result;
		const float Cut = std::clamp(Height, 0.0f, std::max(pRect->h, 0.0f));
		pRect->HSplitTop(Cut, &Result, pRect);
		pRect->HSplitTop(std::clamp(Gap, 0.0f, std::max(pRect->h, 0.0f)), nullptr, pRect);
		return Result;
	}
} // namespace

void CMenusStart::SelectServer(const CServerInfo *pInfo)
{
	if(pInfo == nullptr || pInfo->m_NumAddresses <= 0 || pInfo->m_aMap[0] == '\0')
		return;

	char aAddress[128];
	FormatAddress(pInfo, aAddress, sizeof(aAddress));
	if(aAddress[0] == '\0')
		return;

	if(m_HasServerSelection && str_comp(m_aSelectedAddress, aAddress) == 0 &&
		str_comp(m_aSelectedMap, pInfo->m_aMap) == 0 && m_SelectedMapCrc == pInfo->m_MapCrc)
	{
		// Coming back to the dashboard after settings clears the scene. The same
		// selection should start its preview again, not stay empty forever.
		m_SelectedMapSize = pInfo->m_MapSize;
		GameClient()->m_MenuBackground.RequestServerMap(m_aSelectedMap, m_SelectedMapCrc, m_SelectedMapSize);
		return;
	}

	str_copy(m_aSelectedAddress, aAddress, sizeof(m_aSelectedAddress));
	str_copy(m_aSelectedMap, pInfo->m_aMap, sizeof(m_aSelectedMap));
	m_SelectedMapCrc = pInfo->m_MapCrc;
	m_SelectedMapSize = pInfo->m_MapSize;
	m_HasServerSelection = true;

	// The map scene debounces this request, so moving across rows does not load
	// every map that passes under the cursor.
	GameClient()->m_MenuBackground.RequestServerMap(m_aSelectedMap, m_SelectedMapCrc, m_SelectedMapSize);
}

bool CMenusStart::DoPlayerCard(CButtonContainer *pId, const CUIRect &Rect)
{
	if(Rect.w < 8.0f || Rect.h < 8.0f)
		return false;

	const bool Hovered = Ui()->HotItem() == pId;
	Rect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Hovered ? 0.075f : 0.045f), IGraphics::CORNER_ALL, 10.0f);
	Ui()->RenderFeXButtonShine(Rect, 10.0f, pId, Hovered);

	CUIRect Inner;
	Rect.Margin(7.0f, &Inner);
	CUIRect Avatar, Texts;
	Inner.VSplitLeft(Inner.h, &Avatar, &Texts);
	Texts.VSplitLeft(8.0f, nullptr, &Texts);

	Avatar.Draw(AccentColor().WithAlpha(0.22f), IGraphics::CORNER_ALL, 8.0f);
	Avatar.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f), IGraphics::CORNER_ALL, 8.0f);
	Ui()->RenderFeXFontIcon(Avatar, FontIcon::USER, std::min(Avatar.h * 0.5f, 16.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f));

	CUIRect Name, Subtitle;
	Texts.HSplitMid(&Name, &Subtitle, 0.0f);

	const char *pName = g_Config.m_PlayerName[0] != '\0' ? g_Config.m_PlayerName : Localize("Player");
	const char *pSubtitle = g_Config.m_PlayerClan[0] != '\0' ? g_Config.m_PlayerClan : Localize("Edit profile");

	SLabelProperties NameProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
	NameProps.m_MaxWidth = Name.w;
	NameProps.m_EllipsisAtEnd = true;
	NameProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Name, pName, 10.0f, TEXTALIGN_ML, NameProps);

	SLabelProperties ClanProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.52f));
	ClanProps.m_MaxWidth = Subtitle.w;
	ClanProps.m_EllipsisAtEnd = true;
	ClanProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Subtitle, pSubtitle, 8.0f, TEXTALIGN_ML, ClanProps);

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoNavItem(CButtonContainer *pId, CUIRect *pRect, const char *pIcon, const char *pText, bool Active, bool Small)
{
	const float Height = Small ? 23.0f : 29.0f;
	const float Gap = Small ? 2.0f : 3.0f;

	CUIRect Item, Rest;
	pRect->HSplitTop(Height, &Item, &Rest);
	Rest.HSplitTop(Gap, nullptr, &Rest);
	*pRect = Rest;

	const bool Hovered = Ui()->HotItem() == pId;
	if(Hovered || Active)
		Item.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Hovered ? 0.065f : 0.035f), IGraphics::CORNER_ALL, 7.0f);
	Ui()->RenderFeXButtonShine(Item, 7.0f, pId, Hovered);
	if(Active)
	{
		CUIRect Bar;
		Bar.x = Item.x + 1.0f;
		Bar.y = Item.y + 4.0f;
		Bar.w = 2.0f;
		Bar.h = Item.h - 8.0f;
		Bar.Draw(AccentColor(), IGraphics::CORNER_ALL, 1.0f);
	}

	CUIRect IconRect, Label;
	Item.VSplitLeft(26.0f, &IconRect, &Label);
	IconRect.VSplitLeft(9.0f, nullptr, &IconRect);
	const ColorRGBA Color = Active ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f) : Hovered ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.54f);
	if(pIcon != nullptr)
		Ui()->RenderFeXFontIcon(IconRect, pIcon, Small ? 10.5f : 11.5f, Color);
	SLabelProperties Props = LabelProps(Color);
	Props.m_MaxWidth = Label.w;
	Props.m_EllipsisAtEnd = true;
	Props.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Label, pText, Small ? 8.5f : 9.5f, TEXTALIGN_ML, Props);

	return Ui()->DoButtonLogic(pId, 0, &Item, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoQuickPlayRow(CButtonContainer *pId, const CUIRect &Rect, const CServerInfo *pInfo, bool Selected, bool &Hovered)
{
	Hovered = false;
	if(Rect.w < 20.0f || Rect.h < 12.0f)
		return false;

	const SUiThemeStyle Theme = CUiTheme::Style();
	Hovered = Ui()->HotItem() == pId;
	const float Rounding = std::min(8.0f, Rect.h * 0.34f);
	const ColorRGBA LabelColor = Ui()->RenderFeXButtonSurface(Rect, Rounding, pId, Hovered, Selected, false);
	if(Selected)
	{
		CUIRect Bar;
		Bar.x = Rect.x + 1.0f;
		Bar.y = Rect.y + 4.0f;
		Bar.w = 2.0f;
		Bar.h = Rect.h - 8.0f;
		Bar.Draw(Theme.m_Accent, IGraphics::CORNER_ALL, 1.0f);
	}

	CUIRect Inner;
	Rect.Margin(6.0f, &Inner);
	CUIRect Icon, Body, Meta;
	Inner.VSplitLeft(std::min(Inner.h, 18.0f), &Icon, &Body);
	Body.VSplitLeft(4.0f, nullptr, &Body);
	Body.VSplitRight(std::min(54.0f, Body.w * 0.30f), &Body, &Meta);

	Ui()->RenderFeXFontIcon(Icon, FontIcon::NETWORK_WIRED, std::min(Inner.h * 0.86f, 11.0f), Hovered || Selected ? LabelColor : Theme.m_TextMuted);

	CUIRect Name, Map;
	Body.HSplitMid(&Name, &Map, 0.0f);

	SLabelProperties NameProps = LabelProps(LabelColor);
	NameProps.m_MaxWidth = Name.w;
	NameProps.m_EllipsisAtEnd = true;
	NameProps.m_EnableWidthCheck = false;

	SLabelProperties MapProps = LabelProps(Theme.m_TextFaint);
	MapProps.m_MaxWidth = Map.w;
	MapProps.m_EllipsisAtEnd = true;
	MapProps.m_EnableWidthCheck = false;

	if(pInfo != nullptr)
	{
		Ui()->DoLabel(&Name, pInfo->m_aName, 9.0f, TEXTALIGN_ML, NameProps);
		Ui()->DoLabel(&Map, pInfo->m_aMap, 7.5f, TEXTALIGN_ML, MapProps);

		char aPlayers[32];
		str_format(aPlayers, sizeof(aPlayers), "%d/%d", ServerBrowser()->Players(*pInfo), ServerBrowser()->Max(*pInfo));
		Ui()->DoLabel(&Meta, aPlayers, 8.0f, TEXTALIGN_MR, LabelProps(Theme.m_TextMuted));
	}
	else
	{
		Ui()->DoLabel(&Name, Localize("Finding servers…"), 9.0f, TEXTALIGN_ML, NameProps);
		Ui()->DoLabel(&Map, Localize("Quick play fills in when the server list arrives"), 7.5f, TEXTALIGN_ML, MapProps);
	}

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoLogo(CButtonContainer *pId, const CUIRect &HeaderRect)
{
	const float Dt = std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f);
	const bool Hovered = Ui()->HotItem() == pId;
	m_LogoHover += ((Hovered ? 1.0f : 0.0f) - m_LogoHover) * (1.0f - std::exp(-Dt * 16.0f));

	CUIRect Logo = HeaderRect;
	Logo.w = std::min(240.0f, HeaderRect.w * 0.55f);
	Logo.h = std::min(44.0f, HeaderRect.h);

	const float Scale = 1.0f + m_LogoHover * 0.045f;
	const float MarkSize = std::min(32.0f, Logo.h - 4.0f) * Scale;
	const float CenterY = Logo.y + Logo.h * 0.5f;
	CUIRect Mark;
	Mark.x = Logo.x;
	Mark.y = CenterY - MarkSize * 0.5f;
	Mark.w = MarkSize;
	Mark.h = MarkSize;

	// A soft accent halo on hover, then the wordmark. No banner texture: the
	// FeX name and version are the identity now.
	if(m_LogoHover > 0.01f)
		Mark.Draw(AccentColor().WithAlpha(0.10f * m_LogoHover), IGraphics::CORNER_ALL, 12.0f);
	Mark.Draw(AccentColor().WithAlpha(0.20f + 0.10f * m_LogoHover), IGraphics::CORNER_ALL, 10.0f);
	Mark.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f), IGraphics::CORNER_ALL, 10.0f);
	Ui()->DoLabel(&Mark, "F", 17.0f + m_LogoHover * 1.5f, TEXTALIGN_MC, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f)));

	CUIRect Wordmark, Version;
	Wordmark.x = Mark.x + Mark.w + 9.0f;
	Wordmark.y = Logo.y + 3.0f;
	Wordmark.w = Logo.w - Mark.w - 9.0f;
	Wordmark.h = 25.0f;
	Version = Wordmark;
	Version.y += 23.0f;
	Version.h = 10.0f;

	Ui()->RenderFeXButtonShine(Logo, 10.0f, pId, Hovered);
	Ui()->DoLabel(&Wordmark, "FeX", 21.0f + m_LogoHover * 1.2f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f)));
	Ui()->DoLabel(&Version, CLIENT_RELEASE_VERSION, 8.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f)));

	return Ui()->DoButtonLogic(pId, 0, &Logo, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoEditToggle(const void *pId, const CUIRect &Rect, const char *pLabel, bool &Value)
{
	if(Rect.w < 20.0f || Rect.h < 8.0f)
		return false;

	const bool Hovered = Ui()->HotItem() == pId;
	Ui()->RenderFeXButtonShine(Rect, 6.0f, pId, Hovered);
	CUIRect Text = Rect;
	CUIRect Track;
	Text.VSplitRight(30.0f, &Text, &Track);
	Track.w = 24.0f;
	Track.h = 13.0f;
	Track.x = Rect.x + Rect.w - Track.w;
	Track.y = Rect.y + (Rect.h - Track.h) * 0.5f;

	Track.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Hovered ? 0.15f : 0.09f), IGraphics::CORNER_ALL, 7.0f);
	if(Value)
		Track.Draw(AccentColor().WithAlpha(0.82f), IGraphics::CORNER_ALL, 7.0f);

	CUIRect Knob;
	Knob.w = 9.0f;
	Knob.h = 9.0f;
	Knob.x = Value ? Track.x + Track.w - Knob.w - 2.0f : Track.x + 2.0f;
	Knob.y = Track.y + 2.0f;
	Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f), IGraphics::CORNER_ALL, 4.0f);

	Ui()->DoLabel(&Text, pLabel, 9.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f)));
	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

void CMenusStart::RenderMenuEditor(CUIRect Rect)
{
	Ui()->RenderFeXCard(Rect);
	CUIRect Inner;
	Rect.Margin(13.0f, &Inner);

	CUIRect Title, Subtitle, Rows, Footer;
	Inner.HSplitTop(18.0f, &Title, &Inner);
	Ui()->DoLabel(&Title, Localize("Edit main menu"), 12.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.94f)));

	Inner.HSplitTop(4.0f, nullptr, &Inner);
	Inner.HSplitTop(16.0f, &Subtitle, &Inner);
	SLabelProperties SubProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f));
	SubProps.m_MaxWidth = Subtitle.w;
	SubProps.m_EllipsisAtEnd = true;
	SubProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Subtitle, Localize("Choose the widgets you want around the map."), 8.0f, TEXTALIGN_ML, SubProps);

	Inner.HSplitTop(8.0f, nullptr, &Inner);
	Inner.HSplitBottom(36.0f, &Rows, &Footer);

	static CButtonContainer s_aToggles[4];
	bool Clock = (g_Config.m_UiMenuWidgets & WIDGET_CLOCK) != 0;
	bool Quick = (g_Config.m_UiMenuWidgets & WIDGET_QUICK_PLAY) != 0;
	bool Browse = (g_Config.m_UiMenuWidgets & WIDGET_BROWSE) != 0;
	bool News = (g_Config.m_UiMenuWidgets & WIDGET_NEWS) != 0;

	CUIRect Toggle;
	Rows.HSplitTop(24.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[0], Toggle, Localize("Clock widget"), Clock))
		g_Config.m_UiMenuWidgets ^= WIDGET_CLOCK;
	Rows.HSplitTop(4.0f, nullptr, &Rows);
	Rows.HSplitTop(24.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[1], Toggle, Localize("Quick play"), Quick))
		g_Config.m_UiMenuWidgets ^= WIDGET_QUICK_PLAY;
	Rows.HSplitTop(4.0f, nullptr, &Rows);
	Rows.HSplitTop(24.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[2], Toggle, Localize("Browse servers"), Browse))
		g_Config.m_UiMenuWidgets ^= WIDGET_BROWSE;
	Rows.HSplitTop(4.0f, nullptr, &Rows);
	Rows.HSplitTop(24.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[3], Toggle, Localize("News"), News))
		g_Config.m_UiMenuWidgets ^= WIDGET_NEWS;

	Rows.HSplitTop(10.0f, nullptr, &Rows);
	CUIRect ThemeLabel, ThemeButtons;
	Rows.HSplitTop(12.0f, &ThemeLabel, &Rows);
	Ui()->DoLabel(&ThemeLabel, Localize("CLOCK SURFACE"), 7.5f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f)));
	Rows.HSplitTop(3.0f, nullptr, &Rows);
	Rows.HSplitTop(22.0f, &ThemeButtons, &Rows);

	static CButtonContainer s_aThemeButtons[4];
	const char *apThemeLabels[4] = {Localize("Auto"), Localize("Liquid"), Localize("Frost"), Localize("Solid")};
	const float ThemeWidth = (ThemeButtons.w - 3.0f * 4.0f) / 4.0f;
	for(int i = 0; i < 4; ++i)
	{
		CUIRect Button;
		ThemeButtons.VSplitLeft(ThemeWidth, &Button, &ThemeButtons);
		if(i != 3)
			ThemeButtons.VSplitLeft(4.0f, nullptr, &ThemeButtons);
		if(Ui()->DoFeXButton(&s_aThemeButtons[i], Button, nullptr, apThemeLabels[i], g_Config.m_UiWidgetClockTheme == i, false, true, 7.5f))
			g_Config.m_UiWidgetClockTheme = i;
	}

	CUIRect Reset, Done;
	Footer.VSplitMid(&Reset, &Done, 8.0f);
	static CButtonContainer s_ResetButton;
	static CButtonContainer s_DoneButton;
	if(Ui()->DoFeXButton(&s_ResetButton, Reset, nullptr, Localize("Reset layout"), false, false, true, 8.5f))
	{
		g_Config.m_UiMenuWidgets = 15;
		g_Config.m_UiWidgetClockTheme = 0;
	}
	if(Ui()->DoFeXButton(&s_DoneButton, Done, nullptr, Localize("Done"), true, false, true, 8.5f))
		m_EditMenu = false;
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);

	// The dashboard is the first screen, so warm the internet list here.
	static bool s_RequestedQuickPlay = false;
	if(!s_RequestedQuickPlay)
	{
		Client()->RequestDDNetInfo();
		ServerBrowser()->Refresh(IServerBrowser::TYPE_INTERNET);
		s_RequestedQuickPlay = true;
	}

	const ColorRGBA TextPrimary(1.0f, 1.0f, 1.0f, 0.95f);
	const ColorRGBA TextMuted(1.0f, 1.0f, 1.0f, 0.55f);
	const ColorRGBA TextFaint(1.0f, 1.0f, 1.0f, 0.38f);

	const bool HotkeyPlay = CheckHotKey(KEY_P) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER);
	const bool HotkeyDemos = CheckHotKey(KEY_D);
	const bool HotkeyEditor = CheckHotKey(KEY_E);
	const bool HotkeyServer = CheckHotKey(KEY_R);
	const bool HotkeySettings = CheckHotKey(KEY_S);
	const bool HotkeyNews = CheckHotKey(KEY_N);
	const bool HotkeyQuit = CheckHotKey(KEY_Q);

	bool PlayAction = HotkeyPlay;
	bool DemosAction = HotkeyDemos;
	bool EditorAction = HotkeyEditor;
	bool ServerAction = HotkeyServer;
	bool SettingsAction = HotkeySettings;
	bool NewsAction = HotkeyNews;
	bool QuitAction = HotkeyQuit;
	bool FeXAction = false;
	bool PlayerSettingsAction = false;
	bool InternetAction = false;
	bool LanAction = false;
	bool FavoritesAction = false;

	int NewPage = -1;
	const bool EditorUnsaved = GameClient()->Editor()->HasUnsavedData();

	CUIRect View;
	MainView.Margin(std::clamp(MainView.w * 0.02f, 12.0f, 22.0f), &View);

	CUIRect Header, Body;
	View.HSplitTop(44.0f, &Header, &Body);
	Body.HSplitTop(12.0f, nullptr, &Body);

	// Header: FeX wordmark and version on the left, quiet utilities on the right.
	{
		CUIRect Utilities, EditButton, ConsoleButton;
		Header.VSplitRight(std::min(140.0f, Header.w * 0.40f), &Header, &Utilities);
		Utilities.VSplitRight(32.0f, &Utilities, &ConsoleButton);
		Utilities.VSplitRight(6.0f, &Utilities, nullptr);
		Utilities.VSplitRight(96.0f, &Utilities, &EditButton);

		static CButtonContainer s_LogoButton;
		if(DoLogo(&s_LogoButton, Header))
			FeXAction = true;

		static CButtonContainer s_EditButton;
		if(Ui()->DoFeXButton(&s_EditButton, EditButton, FontIcon::PEN_TO_SQUARE, m_EditMenu ? Localize("Done") : Localize("Edit menu"), m_EditMenu, false, false, 8.5f))
			m_EditMenu = !m_EditMenu;

		static CButtonContainer s_ConsoleButton;
		if(Ui()->DoFeXButton(&s_ConsoleButton, ConsoleButton, FontIcon::TERMINAL, nullptr, false, false, true, 11.0f))
			GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}

	// Left rail: no enclosing card, just quiet rows on the clear map. This is the
	// minimal side treatment the dashboard needs.
	CUIRect Rail, Content;
	Body.VSplitLeft(std::clamp(Body.w * 0.16f, 148.0f, 178.0f), &Rail, &Content);
	Content.VSplitLeft(16.0f, nullptr, &Content);

	CUIRect PlayerCard;
	Rail.HSplitTop(44.0f, &PlayerCard, &Rail);
	Rail.HSplitTop(12.0f, nullptr, &Rail);

	CUIRect QuitButton, RailMain;
	Rail.HSplitBottom(28.0f, &RailMain, &QuitButton);
	RailMain.HSplitBottom(7.0f, &RailMain, nullptr);

	static CButtonContainer s_PlayerButton;
	if(DoPlayerCard(&s_PlayerButton, PlayerCard))
		PlayerSettingsAction = true;

	static CButtonContainer s_PlayNav;
	if(DoNavItem(&s_PlayNav, &RailMain, FontIcon::PLAY, Localize("Play", "Start menu"), true))
		PlayAction = true;

	static CButtonContainer s_DemosNav;
	if(DoNavItem(&s_DemosNav, &RailMain, FontIcon::CLAPPERBOARD, Localize("Demos")))
		DemosAction = true;

	static CButtonContainer s_EditorNav;
	if(DoNavItem(&s_EditorNav, &RailMain, FontIcon::PEN_TO_SQUARE, Localize("Editor"), EditorUnsaved))
		EditorAction = true;

	const bool LocalServerRunning = GameClient()->m_LocalServer.IsServerRunning();
	static CButtonContainer s_ServerNav;
	if(DoNavItem(&s_ServerNav, &RailMain, FontIcon::NETWORK_WIRED, LocalServerRunning ? Localize("Stop server") : Localize("Run server"), LocalServerRunning))
		ServerAction = true;

	static CButtonContainer s_SettingsNav;
	if(DoNavItem(&s_SettingsNav, &RailMain, FontIcon::GEAR, Localize("Settings")))
		SettingsAction = true;

	RailMain.HSplitTop(8.0f, nullptr, &RailMain);
	CUIRect Divider;
	RailMain.HSplitTop(1.0f, &Divider, &RailMain);
	Divider.VMargin(2.0f, &Divider);
	Divider.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.09f), IGraphics::CORNER_NONE, 0.0f);
	RailMain.HSplitTop(8.0f, nullptr, &RailMain);

	const bool UnreadNews = g_Config.m_UiUnreadNews != 0;
	static CButtonContainer s_FeXNav;
	if(DoNavItem(&s_FeXNav, &RailMain, FontIcon::HEART, Localize("FeX"), false, true))
		FeXAction = true;

	static CButtonContainer s_NewsNav;
	if(DoNavItem(&s_NewsNav, &RailMain, FontIcon::NEWSPAPER, Localize("News"), UnreadNews, true))
		NewsAction = true;

	static CButtonContainer s_WebsiteNav;
	if(DoNavItem(&s_WebsiteNav, &RailMain, FontIcon::EARTH_AMERICAS, Localize("Website"), false, true))
		Client()->ViewLink(Localize("https://ddnet.org/"));

	static CButtonContainer s_TutorialNav;
	if(DoNavItem(&s_TutorialNav, &RailMain, FontIcon::CIRCLE_PLAY, Localize("Tutorial"), false, true))
		GameClient()->m_Menus.JoinTutorial();

	static CButtonContainer s_LearnNav;
	if(DoNavItem(&s_LearnNav, &RailMain, FontIcon::BOOKMARK, Localize("Learn"), false, true))
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));

	static CButtonContainer s_DiscordNav;
	if(DoNavItem(&s_DiscordNav, &RailMain, FontIcon::COMMENT, Localize("Join Discord"), false, true))
		Client()->ViewLink("https://discord.gg/gH4Qhgjtah");

	static CButtonContainer s_QuitButton;
	if(Ui()->DoFeXButton(&s_QuitButton, QuitButton, Icon(FontIcon::POWER_OFF), Localize("Quit"), false, false, false, 9.0f))
		QuitAction = true;

	// Right rail: state and controls live here, the center stays map-only.
	CUIRect RightRail, Center;
	Content.VSplitRight(std::clamp(Content.w * 0.33f, 276.0f, 330.0f), &Center, &RightRail);
	Center.VSplitRight(14.0f, &Center, nullptr);

	// Quick play list is collected before the sidebar so the selected server is
	// known while the play card is drawn.
	const CServerInfo *apQuickServers[3] = {};
	int NumQuickServers = 0;
	for(int i = 0; i < ServerBrowser()->NumSortedServers() && NumQuickServers < 3; ++i)
	{
		const CServerInfo *pInfo = ServerBrowser()->SortedGet(i);
		if(pInfo != nullptr)
			apQuickServers[NumQuickServers++] = pInfo;
	}

	const CServerInfo *pSelected = nullptr;
	for(int i = 0; i < NumQuickServers; ++i)
	{
		char aAddress[128];
		FormatAddress(apQuickServers[i], aAddress, sizeof(aAddress));
		if(m_HasServerSelection && str_comp(aAddress, m_aSelectedAddress) == 0)
		{
			pSelected = apQuickServers[i];
			// Re-select every frame: this restarts an empty preview after settings
			// and refreshes the map name if the server changed its map in place.
			SelectServer(pSelected);
			break;
		}
	}
	if(pSelected == nullptr && NumQuickServers > 0)
	{
		SelectServer(apQuickServers[0]);
		pSelected = apQuickServers[0];
	}

	CUIRect Cursor = RightRail;
	if(g_Config.m_UiMenuWidgets & WIDGET_CLOCK)
	{
		CUIRect Clock = TakeTop(&Cursor, 96.0f);
		CUiWidgets::Clock(Ui(), Clock, g_Config.m_UiWidgetClockTheme);
	}

	if(m_EditMenu)
	{
		RenderMenuEditor(Cursor);
	}
	else
	{
		// Play card.
		CUIRect PlayCard = TakeTop(&Cursor, 110.0f);
		Ui()->RenderFeXCard(PlayCard, 13.0f);
		CUIRect PlayInner;
		PlayCard.Margin(12.0f, &PlayInner);
		CUIRect PlayTitle, PlayMeta, PlayButton;
		PlayInner.HSplitTop(19.0f, &PlayTitle, &PlayInner);
		PlayInner.HSplitTop(3.0f, nullptr, &PlayInner);
		PlayInner.HSplitTop(25.0f, &PlayMeta, &PlayInner);
		PlayInner.HSplitBottom(38.0f, &PlayInner, &PlayButton);
		Ui()->DoLabel(&PlayTitle, Localize("Ready to play?"), 14.0f, TEXTALIGN_ML, LabelProps(TextPrimary));

		const char *pSelectedName = pSelected != nullptr ? pSelected->m_aName : (m_HasServerSelection ? m_aSelectedAddress : Localize("Pick a server from the list"));
		const char *pSelectedMap = pSelected != nullptr ? pSelected->m_aMap : (m_aSelectedMap[0] != '\0' ? m_aSelectedMap : Localize("The map preview appears here"));
		SLabelProperties SelectedNameProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		SelectedNameProps.m_MaxWidth = PlayMeta.w;
		SelectedNameProps.m_EllipsisAtEnd = true;
		SelectedNameProps.m_EnableWidthCheck = false;
		Ui()->DoLabel(&PlayMeta, pSelectedName, 9.0f, TEXTALIGN_ML, SelectedNameProps);
		CUIRect MapLine;
		PlayMeta.HSplitBottom(10.0f, nullptr, &MapLine);
		SLabelProperties SelectedMapProps = LabelProps(TextFaint);
		SelectedMapProps.m_MaxWidth = MapLine.w;
		SelectedMapProps.m_EllipsisAtEnd = true;
		SelectedMapProps.m_EnableWidthCheck = false;
		Ui()->DoLabel(&MapLine, pSelectedMap, 7.5f, TEXTALIGN_ML, SelectedMapProps);

		static CButtonContainer s_PlayButton;
		if(Ui()->DoFeXButton(&s_PlayButton, PlayButton, FontIcon::PLAY, Localize("PLAY"), false, true, true, 17.0f))
			PlayAction = true;

		// Browse card.
		if(g_Config.m_UiMenuWidgets & WIDGET_BROWSE)
		{
			CUIRect BrowseCard = TakeTop(&Cursor, 76.0f);
			Ui()->RenderFeXCard(BrowseCard, 13.0f);
			CUIRect BrowseInner;
			BrowseCard.Margin(11.0f, &BrowseInner);
			CUIRect BrowseTitle, BrowseRow;
			BrowseInner.HSplitTop(15.0f, &BrowseTitle, &BrowseRow);
			BrowseRow.HSplitTop(5.0f, nullptr, &BrowseRow);
			Ui()->DoLabel(&BrowseTitle, Localize("Browse"), 8.0f, TEXTALIGN_ML, LabelProps(TextMuted));

			CUIRect aBrowseTiles[3];
			CUIRect BrowseColumn = BrowseRow;
			for(CUIRect &Tile : aBrowseTiles)
			{
				BrowseColumn.VSplitLeft((BrowseRow.w - 8.0f) / 3.0f, &Tile, &BrowseColumn);
				BrowseColumn.VSplitLeft(4.0f, nullptr, &BrowseColumn);
			}

			static CButtonContainer s_InternetTile;
			if(Ui()->DoFeXButton(&s_InternetTile, aBrowseTiles[0], FontIcon::EARTH_AMERICAS, nullptr, false, false, true, 10.0f))
				InternetAction = true;
			static CButtonContainer s_LanTile;
			if(Ui()->DoFeXButton(&s_LanTile, aBrowseTiles[1], FontIcon::NETWORK_WIRED, nullptr, false, false, true, 10.0f))
				LanAction = true;
			static CButtonContainer s_FavoritesTile;
			if(Ui()->DoFeXButton(&s_FavoritesTile, aBrowseTiles[2], FontIcon::STAR, nullptr, false, false, true, 10.0f))
				FavoritesAction = true;
		}

		// Quick play card.
		if(g_Config.m_UiMenuWidgets & WIDGET_QUICK_PLAY)
		{
			CUIRect QuickCard = TakeTop(&Cursor, std::max(0.0f, std::min(132.0f, Cursor.h - 54.0f)));
			Ui()->RenderFeXCard(QuickCard, 13.0f);
			CUIRect QuickInner;
			QuickCard.Margin(11.0f, &QuickInner);
			CUIRect QuickTitle, QuickList;
			QuickInner.HSplitTop(16.0f, &QuickTitle, &QuickList);
			QuickList.HSplitTop(5.0f, nullptr, &QuickList);
			Ui()->DoLabel(&QuickTitle, Localize("Quick play"), 8.0f, TEXTALIGN_ML, LabelProps(TextMuted));

			const float QuickRowHeight = std::max(0.0f, (QuickList.h - 2.0f * 4.0f) / 3.0f);
			static CButtonContainer s_aQuickButtons[3];
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Row;
				QuickList.HSplitTop(QuickRowHeight, &Row, &QuickList);
				QuickList.HSplitTop(4.0f, nullptr, &QuickList);
				if(apQuickServers[i] == nullptr)
					continue;
				bool RowHovered = false;
				const bool Selected = pSelected == apQuickServers[i];
				const bool Pressed = DoQuickPlayRow(&s_aQuickButtons[i], Row, apQuickServers[i], Selected, RowHovered);
				if(RowHovered)
					SelectServer(apQuickServers[i]);
				if(Pressed)
				{
					SelectServer(apQuickServers[i]);
					char aAddress[128];
					FormatAddress(apQuickServers[i], aAddress, sizeof(aAddress));
					if(aAddress[0] != '\0')
						GameClient()->m_Menus.ConnectToServer(aAddress);
				}
			}
		}

		// News / community strip.
		if(g_Config.m_UiMenuWidgets & WIDGET_NEWS)
		{
			CUIRect NewsCard = TakeTop(&Cursor, std::clamp(Cursor.h, 0.0f, 48.0f));
			Ui()->RenderFeXCard(NewsCard, 13.0f);
			CUIRect NewsInner;
			NewsCard.Margin(11.0f, &NewsInner);
			CUIRect NewsText, NewsButton;
			NewsInner.VSplitRight(82.0f, &NewsText, &NewsButton);
			NewsText.VSplitRight(8.0f, &NewsText, nullptr);
			CUIRect NewsTitle, NewsSub;
			NewsText.HSplitMid(&NewsTitle, &NewsSub, 0.0f);
			char aNewsTitle[128];
			str_format(aNewsTitle, sizeof(aNewsTitle), Localize("FeX %s is out"), CLIENT_RELEASE_VERSION);
			Ui()->DoLabel(&NewsTitle, aNewsTitle, 9.0f, TEXTALIGN_ML, LabelProps(TextPrimary));
			Ui()->DoLabel(&NewsSub, Localize("Client and community news."), 7.5f, TEXTALIGN_ML, LabelProps(TextFaint));

			NewsButton.HMargin(8.0f, &NewsButton);
			static CButtonContainer s_ReadNewsButton;
			if(Ui()->DoFeXButton(&s_ReadNewsButton, NewsButton, nullptr, Localize("Read"), UnreadNews, false, true, 8.0f))
				NewsAction = true;
		}
	}

	// Center: deliberately empty except for a small map caption at the bottom.
	// The 3D scene is the content; cards stay on the sides.
	CUIRect Status, MapSpace;
	Center.HSplitBottom(26.0f, &MapSpace, &Status);

	CUIRect MapCaption, MapVersion;
	Status.VSplitRight(100.0f, &MapCaption, &MapVersion);
	CUIRect MapDot;
	MapCaption.VSplitLeft(5.0f, &MapDot, &MapCaption);
	MapDot.HMargin(11.0f, &MapDot);
	MapDot.Draw(m_HasServerSelection ? AccentColor().WithAlpha(0.9f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.25f), IGraphics::CORNER_ALL, 2.0f);
	MapCaption.VSplitLeft(7.0f, nullptr, &MapCaption);

	char aMapCaption[256];
	const bool MapActive = GameClient()->m_MenuBackground.IsServerMapActive();
	const bool MapFailed = GameClient()->m_MenuBackground.IsServerMapFailed();
	if(MapFailed)
	{
		if(pSelected != nullptr)
			str_format(aMapCaption, sizeof(aMapCaption), Localize("PREVIEW FAILED  ·  %s  ·  Click to retry"), pSelected->m_aMap);
		else
			str_copy(aMapCaption, Localize("Preview failed  ·  Click to retry"));
	}
	else if(pSelected != nullptr)
		str_format(aMapCaption, sizeof(aMapCaption), MapActive ? Localize("LIVE PREVIEW  ·  %s") : Localize("PREVIEW  ·  %s"), pSelected->m_aMap);
	else if(m_aSelectedMap[0] != '\0')
		str_format(aMapCaption, sizeof(aMapCaption), Localize("PREVIEW  ·  %s"), m_aSelectedMap);
	else
		str_copy(aMapCaption, Localize("Select a quick play server to preview its map"));

	if(MapFailed)
	{
		static CButtonContainer s_RetryMapButton;
		if(Ui()->DoButtonLogic(&s_RetryMapButton, 0, &MapCaption, BUTTONFLAG_LEFT) != 0)
		{
			GameClient()->m_MenuBackground.RetryServerMap();
			if(pSelected != nullptr)
				GameClient()->m_MenuBackground.RequestServerMap(pSelected->m_aMap, pSelected->m_MapCrc, pSelected->m_MapSize);
		}
	}

	Ui()->DoLabel(&MapCaption, aMapCaption, 7.5f, TEXTALIGN_ML, LabelProps(MapFailed ? ColorRGBA(1.0f, 0.68f, 0.62f, 0.82f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.50f)));
	char aMapVersion[64];
	str_format(aMapVersion, sizeof(aMapVersion), "FeX  ·  DDNet %s", GAME_RELEASE_VERSION);
	Ui()->DoLabel(&MapVersion, aMapVersion, 7.5f, TEXTALIGN_MR, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.32f)));

	// Apply actions once, so hotkeys and buttons cannot run an action twice.
	if(PlayAction)
	{
		if(m_HasServerSelection && m_aSelectedAddress[0] != '\0')
			GameClient()->m_Menus.ConnectToServer(m_aSelectedAddress);
		else
			NewPage = g_Config.m_UiPage >= CMenus::PAGE_INTERNET && g_Config.m_UiPage <= CMenus::PAGE_FAVORITE_COMMUNITY_5 ? g_Config.m_UiPage : CMenus::PAGE_INTERNET;
	}
	if(DemosAction)
		NewPage = CMenus::PAGE_DEMOS;
	if(SettingsAction)
		NewPage = CMenus::PAGE_SETTINGS;
	if(NewsAction)
		NewPage = CMenus::PAGE_NEWS;
	if(FeXAction)
	{
		g_Config.m_UiSettingsPage = CMenus::SETTINGS_FEX;
		NewPage = CMenus::PAGE_SETTINGS;
	}
	if(InternetAction)
		NewPage = CMenus::PAGE_INTERNET;
	if(LanAction)
		NewPage = CMenus::PAGE_LAN;
	if(FavoritesAction)
		NewPage = CMenus::PAGE_FAVORITES;
	if(PlayerSettingsAction)
	{
		g_Config.m_UiSettingsPage = CMenus::SETTINGS_PLAYER;
		NewPage = CMenus::PAGE_SETTINGS;
	}
	if(EditorAction)
	{
		g_Config.m_ClEditor = 1;
		Input()->MouseModeRelative();
	}
	if(ServerAction)
	{
		if(LocalServerRunning)
			GameClient()->m_LocalServer.KillServer();
		else
			GameClient()->m_LocalServer.RunServer({});
	}

	bool UsedEscape = false;
	if(QuitAction || (UsedEscape = Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE)))
	{
		if(UsedEscape || GameClient()->Editor()->HasUnsavedData() || (GameClient()->CurrentRaceTime() / 60 >= g_Config.m_ClConfirmQuitTime && g_Config.m_ClConfirmQuitTime >= 0))
			GameClient()->m_Menus.ShowQuitPopup();
		else
			Client()->Quit();
	}

	if(NewPage != -1)
	{
		GameClient()->m_Menus.SetShowStart(false);
		GameClient()->m_Menus.SetMenuPage(NewPage);
	}
}

bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() &&
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
