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
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>

namespace
{
	constexpr float CARD_GAP = 12.0f;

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

	// The start menu images setting also controls the dashboard icons, so users who
	// never wanted images on the start menu do not get them back.
	const char *Icon(const char *pIcon)
	{
		return g_Config.m_ClShowStartMenuImages ? pIcon : nullptr;
	}
} // namespace

bool CMenusStart::DoPlayerCard(CButtonContainer *pId, const CUIRect &Rect)
{
	if(Rect.w < 8.0f || Rect.h < 8.0f)
		return false;

	const bool Hovered = Ui()->HotItem() == pId;
	const ColorRGBA Accent = AccentColor();

	Rect.Draw(Accent.WithAlpha(Hovered ? 0.55f : 0.40f), IGraphics::CORNER_ALL, 10.0f);

	CUIRect Inner;
	Rect.Margin(1.0f, &Inner);
	Inner.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), IGraphics::CORNER_ALL, 9.0f);
	Inner.Margin(8.0f, &Inner);

	CUIRect Avatar, Texts;
	Inner.VSplitLeft(Inner.h, &Avatar, &Texts);
	Texts.VSplitLeft(8.0f, nullptr, &Texts);

	Avatar.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.14f), IGraphics::CORNER_ALL, 8.0f);
	Ui()->RenderFeXFontIcon(Avatar, FontIcon::USER, std::min(Avatar.h * 0.55f, 18.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f));

	CUIRect Name, Subtitle;
	Texts.HSplitMid(&Name, &Subtitle, 0.0f);

	const char *pName = g_Config.m_PlayerName[0] != '\0' ? g_Config.m_PlayerName : Localize("Player");
	const char *pSubtitle = g_Config.m_PlayerClan[0] != '\0' ? g_Config.m_PlayerClan : Localize("Edit profile");

	SLabelProperties NameProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
	NameProps.m_MaxWidth = Name.w;
	NameProps.m_EllipsisAtEnd = true;
	// Without this the label shrinks down to the 5 px minimum before it
	// ellipsizes, which makes long names unreadable instead of truncated.
	NameProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Name, pName, 11.0f, TEXTALIGN_ML, NameProps);

	SLabelProperties ClanProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f));
	ClanProps.m_MaxWidth = Subtitle.w;
	ClanProps.m_EllipsisAtEnd = true;
	ClanProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Subtitle, pSubtitle, 8.5f, TEXTALIGN_ML, ClanProps);

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoQuickPlayRow(CButtonContainer *pId, const CUIRect &Rect, const CServerInfo *pInfo, bool &Hovered)
{
	Hovered = false;
	if(Rect.w < 20.0f || Rect.h < 12.0f)
		return false;

	const SUiThemeStyle Theme = CUiTheme::Style();
	Hovered = Ui()->HotItem() == pId;
	const float Rounding = std::min(8.0f, Rect.h * 0.35f);

	if(Hovered)
		Ui()->RenderFeXGlass(Rect, Rounding, EUiGlassSurface::BUTTON, false);
	else
		Rect.Draw(Theme.m_ButtonFill, IGraphics::CORNER_ALL, Rounding);
	Ui()->RenderFeXButtonShine(Rect, Rounding, pId, Hovered);

	CUIRect Inner;
	Rect.Margin(6.0f, &Inner);

	CUIRect Icon, Body, Meta;
	Inner.VSplitLeft(std::min(Inner.h, 20.0f), &Icon, &Body);
	Body.VSplitLeft(4.0f, nullptr, &Body);
	Body.VSplitRight(std::min(62.0f, Body.w * 0.32f), &Body, &Meta);

	Ui()->RenderFeXFontIcon(Icon, FontIcon::NETWORK_WIRED, std::min(Inner.h * 0.9f, 12.0f), Hovered ? Theme.m_Text : Theme.m_TextMuted);

	CUIRect Name, Map;
	Body.HSplitMid(&Name, &Map, 0.0f);

	SLabelProperties NameProps = LabelProps(Hovered ? Theme.m_Text : ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f));
	NameProps.m_MaxWidth = Name.w;
	NameProps.m_EllipsisAtEnd = true;
	NameProps.m_EnableWidthCheck = false;

	SLabelProperties MapProps = LabelProps(Theme.m_TextFaint);
	MapProps.m_MaxWidth = Map.w;
	MapProps.m_EllipsisAtEnd = true;
	MapProps.m_EnableWidthCheck = false;

	if(pInfo != nullptr)
	{
		Ui()->DoLabel(&Name, pInfo->m_aName, 9.5f, TEXTALIGN_ML, NameProps);
		Ui()->DoLabel(&Map, pInfo->m_aMap, 8.0f, TEXTALIGN_ML, MapProps);

		char aPlayers[32];
		str_format(aPlayers, sizeof(aPlayers), "%d/%d", ServerBrowser()->Players(*pInfo), ServerBrowser()->Max(*pInfo));
		Ui()->DoLabel(&Meta, aPlayers, 8.5f, TEXTALIGN_MR, LabelProps(Theme.m_TextMuted));
	}
	else
	{
		Ui()->DoLabel(&Name, Localize("Finding servers…"), 9.5f, TEXTALIGN_ML, NameProps);
		Ui()->DoLabel(&Map, Localize("Quick play fills in when the server list arrives"), 8.0f, TEXTALIGN_ML, MapProps);
	}

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoNavItem(CButtonContainer *pId, CUIRect *pRect, const char *pIcon, const char *pText, bool Active, bool Small)
{
	const float Height = Small ? 24.0f : 32.0f;
	const float Gap = Small ? 2.0f : 3.0f;

	CUIRect Item, Rest;
	pRect->HSplitTop(Height, &Item, &Rest);
	Rest.HSplitTop(Gap, nullptr, &Rest);
	*pRect = Rest;

	return Ui()->DoFeXButton(pId, Item, Icon(pIcon), pText, Active, false, false, Small ? 9.5f : 10.5f);
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);

	// The dashboard is the first screen, so warm the internet list here. Without
	// it quick play would stay empty until the browser was opened once.
	static bool s_RequestedQuickPlay = false;
	if(!s_RequestedQuickPlay)
	{
		// Same warm-up the internet tab does, including the community info that
		// the server browser headers use.
		Client()->RequestDDNetInfo();
		ServerBrowser()->Refresh(IServerBrowser::TYPE_INTERNET);
		s_RequestedQuickPlay = true;
	}

	const ColorRGBA TextPrimary(1.0f, 1.0f, 1.0f, 0.95f);
	const ColorRGBA TextMuted(1.0f, 1.0f, 1.0f, 0.55f);
	const ColorRGBA TextFaint(1.0f, 1.0f, 1.0f, 0.4f);

	// Hotkeys are evaluated once per frame so that a key can not trigger the
	// same action twice, e.g. starting and stopping the local server.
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
	MainView.Margin(std::clamp(MainView.w * 0.02f, 10.0f, 22.0f), &View);

	// Header: logo on the left, version and console on the right.
	CUIRect Header, Body;
	View.HSplitTop(46.0f, &Header, &Body);
	Body.HSplitTop(CARD_GAP, nullptr, &Body);

	{
		const float LogoHeight = std::min(40.0f, Header.h);
		const float LogoWidth = LogoHeight * (360.0f / 103.0f);
		const float LogoY = Header.y + (Header.h - LogoHeight) * 0.5f;

		Graphics()->TextureSet(g_pData->m_aImages[IMAGE_BANNER].m_Id);
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
		IGraphics::CQuadItem QuadItem(Header.x, LogoY, LogoWidth, LogoHeight);
		Graphics()->QuadsDrawTL(&QuadItem, 1);
		Graphics()->QuadsEnd();

		CUIRect Right = Header;
		Right.VSplitLeft(std::min(LogoWidth + CARD_GAP, Right.w * 0.5f), nullptr, &Right);

		CUIRect ConsoleButton, VersionLabel;
		Right.VSplitRight(std::min(30.0f, Right.w), &Right, &ConsoleButton);
		ConsoleButton.HMargin(9.0f, &ConsoleButton);
		Right.VSplitRight(std::min(CARD_GAP, Right.w), &Right, nullptr);
		Right.VSplitRight(std::min(220.0f, Right.w), &Right, &VersionLabel);
		VersionLabel.HMargin(11.0f, &VersionLabel);

		char aVersion[64];
		str_format(aVersion, sizeof(aVersion), "%s %s", CLIENT_NAME, CLIENT_RELEASE_VERSION);
		Ui()->DoLabel(&VersionLabel, aVersion, 11.0f, TEXTALIGN_MR, LabelProps(TextMuted));

		static CButtonContainer s_ConsoleButton;
		if(Ui()->DoFeXButton(&s_ConsoleButton, ConsoleButton, FontIcon::TERMINAL, nullptr, false, false, true, 12.0f))
			GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}

	// Left navigation rail.
	CUIRect RailPanel, Content;
	Body.VSplitLeft(std::clamp(Body.w * 0.19f, 138.0f, 186.0f), &RailPanel, &Content);
	Content.VSplitLeft(14.0f, nullptr, &Content);

	Ui()->RenderFeXCard(RailPanel);

	CUIRect Rail;
	RailPanel.Margin(10.0f, &Rail);

	CUIRect PlayerCard;
	Rail.HSplitTop(54.0f, &PlayerCard, &Rail);
	Rail.HSplitTop(10.0f, nullptr, &Rail);

	CUIRect QuitButton, RailMain;
	Rail.HSplitBottom(32.0f, &RailMain, &QuitButton);
	RailMain.HSplitBottom(8.0f, &RailMain, nullptr);

	static CButtonContainer s_PlayerButton;
	if(DoPlayerCard(&s_PlayerButton, PlayerCard))
		PlayerSettingsAction = true;

	// Primary navigation.
	static CButtonContainer s_PlayNav;
	if(DoNavItem(&s_PlayNav, &RailMain, FontIcon::PLAY, Localize("Play", "Start menu")))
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

	// Divider between navigation and community links.
	RailMain.HSplitTop(9.0f, nullptr, &RailMain);
	CUIRect Divider;
	RailMain.HSplitTop(1.0f, &Divider, &RailMain);
	Divider.VMargin(2.0f, &Divider);
	Divider.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f), IGraphics::CORNER_NONE, 0.0f);
	RailMain.HSplitTop(9.0f, nullptr, &RailMain);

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
	if(DoNavItem(&s_DiscordNav, &RailMain, FontIcon::COMMENT, Localize("Discord"), false, true))
		Client()->ViewLink(Localize("https://ddnet.org/discord"));

	static CButtonContainer s_QuitButton;
	if(Ui()->DoFeXButton(&s_QuitButton, QuitButton, Icon(FontIcon::POWER_OFF), Localize("Quit"), false, false, false, 10.0f))
		QuitAction = true;

	// Content: status line at the bottom, cards above it.
	CUIRect Status, Cards;
	Content.HSplitBottom(22.0f, &Cards, &Status);
	Cards.HSplitBottom(8.0f, &Cards, nullptr);

	CUIRect HeroCard;
	Cards.HSplitTop(170.0f, &HeroCard, &Cards);
	Cards.HSplitTop(CARD_GAP, nullptr, &Cards);

	CUIRect Middle;
	Cards.HSplitTop(144.0f, &Middle, &Cards);
	Cards.HSplitTop(CARD_GAP, nullptr, &Cards);

	const CUIRect NewsCard = Cards;

	// Hero card with the main call to action.
	Ui()->RenderFeXCard(HeroCard);

	CUIRect Hero;
	HeroCard.Margin(20.0f, &Hero);

	CUIRect HeroText, HeroCta;
	const float CtaWidth = std::min(std::clamp(Hero.w * 0.32f, 150.0f, 230.0f), Hero.w * 0.55f);
	Hero.VSplitRight(CtaWidth, &HeroText, &HeroCta);
	HeroText.VSplitRight(CARD_GAP * 1.5f, &HeroText, nullptr);

	CUIRect HeroTitle, HeroBody, HeroHint;
	HeroText.HSplitTop(32.0f, &HeroTitle, &HeroBody);
	HeroBody.HSplitBottom(16.0f, &HeroBody, &HeroHint);

	const float HeroTitleSize = HeroText.w < 220.0f ? 16.0f : 24.0f;
	Ui()->DoLabel(&HeroTitle, Localize("Ready to play?"), HeroTitleSize, TEXTALIGN_ML, LabelProps(TextPrimary));
	Ui()->DoLabel(&HeroBody, Localize("Pick a server or watch a demo."), 10.0f, TEXTALIGN_ML, LabelProps(TextMuted));
	Ui()->DoLabel(&HeroHint, Localize("Press Enter to play"), 8.5f, TEXTALIGN_ML, LabelProps(TextFaint));

	CUIRect PlayButton, TutorialButton;
	HeroCta.HSplitTop(HeroCta.h * 0.62f, &PlayButton, &TutorialButton);
	TutorialButton.HSplitTop(8.0f, nullptr, &TutorialButton);

	const float PlayFontSize = std::clamp(std::min(PlayButton.w, PlayButton.h) * 0.28f, 10.0f, 22.0f);
	static CButtonContainer s_PlayButton;
	if(Ui()->DoFeXButton(&s_PlayButton, PlayButton, nullptr, Localize("PLAY"), false, true, true, PlayFontSize))
		PlayAction = true;

	static CButtonContainer s_TutorialButton;
	if(Ui()->DoFeXButton(&s_TutorialButton, TutorialButton, Icon(FontIcon::CIRCLE_PLAY), Localize("Tutorial"), false, false, false, 10.5f))
		GameClient()->m_Menus.JoinTutorial();

	// Quick play card. The list is filled from the internet server browser and
	// hovering an entry eases the menu scene to that server, so the dashboard
	// previews a server before it is joined.
	CUIRect QuickCard, BrowseCard;
	Middle.VSplitLeft(Middle.w * 0.55f, &QuickCard, &BrowseCard);
	BrowseCard.VSplitLeft(CARD_GAP, nullptr, &BrowseCard);

	Ui()->RenderFeXCard(QuickCard);
	CUIRect Quick;
	QuickCard.Margin(14.0f, &Quick);

	CUIRect QuickTitle, QuickList;
	Quick.HSplitTop(16.0f, &QuickTitle, &QuickList);
	QuickList.HSplitTop(6.0f, nullptr, &QuickList);
	Ui()->DoLabel(&QuickTitle, Localize("Quick play"), 10.5f, TEXTALIGN_ML, LabelProps(TextMuted));

	const CServerInfo *apQuickServers[3] = {};
	int NumQuickServers = 0;
	for(int i = 0; i < ServerBrowser()->NumSortedServers() && NumQuickServers < 3; ++i)
	{
		const CServerInfo *pInfo = ServerBrowser()->SortedGet(i);
		if(pInfo != nullptr)
			apQuickServers[NumQuickServers++] = pInfo;
	}

	int HoveredQuickServer = -1;
	static CButtonContainer s_aQuickButtons[3];
	const float QuickRowHeight = std::max(0.0f, (QuickList.h - 2.0f * 4.0f) / 3.0f);
	for(int i = 0; i < 3; ++i)
	{
		CUIRect Row;
		QuickList.HSplitTop(QuickRowHeight, &Row, &QuickList);
		QuickList.HSplitTop(4.0f, nullptr, &QuickList);

		bool RowHovered = false;
		const bool Pressed = DoQuickPlayRow(&s_aQuickButtons[i], Row, apQuickServers[i], RowHovered);
		if(RowHovered && apQuickServers[i] != nullptr)
			HoveredQuickServer = i;
		if(Pressed && apQuickServers[i] != nullptr && apQuickServers[i]->m_NumAddresses > 0)
		{
			char aAddress[128];
			net_addr_str(&apQuickServers[i]->m_aAddresses[0], aAddress, sizeof(aAddress), true);
			GameClient()->m_Menus.ConnectToServer(aAddress);
		}
	}

	if(HoveredQuickServer >= 0)
	{
		const CServerInfo *pInfo = apQuickServers[HoveredQuickServer];
		GameClient()->m_MenuBackground.PreviewScene((int)(str_quickhash(pInfo->m_aMap) % 32), pInfo->m_aMap);
	}
	else
	{
		GameClient()->m_MenuBackground.EndPreview();
	}

	// Browse servers card. Shows the server browser entry points that the
	// navigation rail does not have, so the dashboard offers something new
	// instead of repeating the community links.
	Ui()->RenderFeXCard(BrowseCard);
	CUIRect Browse;
	BrowseCard.Margin(14.0f, &Browse);

	CUIRect BrowseTitle, BrowseRow;
	Browse.HSplitTop(16.0f, &BrowseTitle, &BrowseRow);
	BrowseRow.HSplitTop(8.0f, nullptr, &BrowseRow);
	Ui()->DoLabel(&BrowseTitle, Localize("Browse servers"), 10.5f, TEXTALIGN_ML, LabelProps(TextMuted));

	CUIRect aBrowseTiles[3];
	if(BrowseCard.w < 300.0f)
	{
		CUIRect Column = BrowseRow;
		for(CUIRect &Tile : aBrowseTiles)
		{
			Column.HSplitTop((BrowseRow.h - 2.0f * 4.0f) / 3.0f, &Tile, &Column);
			Column.HSplitTop(4.0f, nullptr, &Column);
		}
	}
	else
	{
		CUIRect BrowseLeft, BrowseRight;
		BrowseRow.VSplitMid(&BrowseLeft, &BrowseRight, 16.0f);
		aBrowseTiles[0] = BrowseLeft;
		BrowseRight.VSplitMid(&aBrowseTiles[1], &aBrowseTiles[2], 8.0f);
	}

	static CButtonContainer s_InternetTile;
	if(Ui()->DoFeXButton(&s_InternetTile, aBrowseTiles[0], Icon(FontIcon::EARTH_AMERICAS), Localize("Internet"), false, false, false, 9.5f))
		InternetAction = true;

	static CButtonContainer s_LanTile;
	if(Ui()->DoFeXButton(&s_LanTile, aBrowseTiles[1], Icon(FontIcon::NETWORK_WIRED), Localize("LAN"), false, false, false, 9.5f))
		LanAction = true;

	static CButtonContainer s_FavoritesTile;
	if(Ui()->DoFeXButton(&s_FavoritesTile, aBrowseTiles[2], Icon(FontIcon::STAR), Localize("Favorites"), false, false, false, 9.5f))
		FavoritesAction = true;

	// News strip.
	Ui()->RenderFeXCard(NewsCard);
	CUIRect News;
	NewsCard.Margin(14.0f, &News);

	CUIRect NewsText, NewsButtonRect;
	News.VSplitRight(std::min(150.0f, News.w * 0.45f), &NewsText, &NewsButtonRect);
	NewsText.VSplitRight(14.0f, &NewsText, nullptr);

	CUIRect NewsTitle, NewsSubtitle;
	NewsText.HSplitMid(&NewsTitle, &NewsSubtitle, 0.0f);

	char aNewsTitle[128];
	str_format(aNewsTitle, sizeof(aNewsTitle), Localize("TClient %s is out"), CLIENT_RELEASE_VERSION);
	Ui()->DoLabel(&NewsTitle, aNewsTitle, 13.0f, TEXTALIGN_ML, LabelProps(TextPrimary));
	Ui()->DoLabel(&NewsSubtitle, Localize("Read the latest client and community news."), 9.0f, TEXTALIGN_ML, LabelProps(TextMuted));

	NewsButtonRect.HMargin(std::max(0.0f, (NewsButtonRect.h - 36.0f) * 0.5f), &NewsButtonRect);
	static CButtonContainer s_ReadNewsButton;
	if(Ui()->DoFeXButton(&s_ReadNewsButton, NewsButtonRect, Icon(FontIcon::NEWSPAPER), Localize("Read news"), UnreadNews, false, false, 10.0f))
		NewsAction = true;

	// Status line: update state on the left, version on the right.
	CUIRect StatusText, StatusVersion;
	Status.VSplitRight(std::min(160.0f, Status.w * 0.4f), &StatusText, &StatusVersion);

#if defined(CONF_AUTOUPDATE)
	const IUpdater::EUpdaterState UpdaterState = Updater()->GetCurrentState();
	const bool NeedUpdate = GameClient()->m_TClient.NeedUpdate();
	const char *pUpdateButtonLabel = nullptr;
	bool UpdateButtonAccent = false;
	bool ShowProgress = false;
	float ProgressValue = 0.0f;
	char aUpdateText[128];
	ColorRGBA UpdateTextColor = TextFaint;

	if(UpdaterState == IUpdater::CLEAN && NeedUpdate)
	{
		str_format(aUpdateText, sizeof(aUpdateText), Localize("Client %s is available"), GameClient()->m_TClient.m_aVersionStr);
		UpdateTextColor = ColorRGBA(1.0f, 0.6f, 0.35f, 1.0f);
		pUpdateButtonLabel = Localize("Update");
		UpdateButtonAccent = true;
	}
	else if(UpdaterState == IUpdater::NEED_RESTART)
	{
		str_copy(aUpdateText, Localize("Update downloaded, restart to apply it"));
		UpdateTextColor = ColorRGBA(1.0f, 0.6f, 0.35f, 1.0f);
		pUpdateButtonLabel = Localize("Restart");
		UpdateButtonAccent = true;
	}
	else if(UpdaterState >= IUpdater::GETTING_MANIFEST && UpdaterState < IUpdater::NEED_RESTART)
	{
		char aCurrentFile[64];
		Updater()->GetCurrentFile(aCurrentFile, sizeof(aCurrentFile));
		str_format(aUpdateText, sizeof(aUpdateText), Localize("Downloading %s"), aCurrentFile);
		ShowProgress = true;
		ProgressValue = Updater()->GetCurrentPercent() / 100.0f;
	}
	else if(UpdaterState == IUpdater::FAIL)
	{
		str_copy(aUpdateText, Localize("Update failed, check the log"));
		UpdateTextColor = ColorRGBA(1.0f, 0.4f, 0.4f, 1.0f);
		pUpdateButtonLabel = Localize("Retry");
	}
	else if(!GameClient()->m_TClient.m_FetchedTClientInfo)
	{
		str_copy(aUpdateText, TCLocalize("(Fetching Update Info)"));
	}
	else
	{
		str_copy(aUpdateText, TCLocalize("(On Latest)"));
	}

	if(pUpdateButtonLabel != nullptr)
	{
		CUIRect UpdateButton;
		StatusText.VSplitRight(80.0f, &StatusText, &UpdateButton);
		UpdateButton.HMargin(1.0f, &UpdateButton);
		StatusText.VSplitRight(8.0f, &StatusText, nullptr);

		static CButtonContainer s_UpdateButton;
		if(Ui()->DoFeXButton(&s_UpdateButton, UpdateButton, nullptr, pUpdateButtonLabel, false, UpdateButtonAccent, true, 9.0f))
		{
			if(UpdaterState == IUpdater::NEED_RESTART)
				Client()->Restart();
			else
				Updater()->InitiateUpdate();
		}
	}
	if(ShowProgress)
	{
		CUIRect ProgressBar;
		StatusText.VSplitRight(std::min(120.0f, StatusText.w * 0.45f), &StatusText, &ProgressBar);
		StatusText.VSplitRight(8.0f, &StatusText, nullptr);
		ProgressBar.HMargin(7.0f, &ProgressBar);
		Ui()->RenderProgressBar(ProgressBar, ProgressValue);
	}
	Ui()->DoLabel(&StatusText, aUpdateText, 9.0f, TEXTALIGN_ML, LabelProps(UpdateTextColor));
#endif

	char aBuild[64];
	str_format(aBuild, sizeof(aBuild), "DDNet %s", GAME_RELEASE_VERSION);
	Ui()->DoLabel(&StatusVersion, aBuild, 9.0f, TEXTALIGN_MR, LabelProps(TextFaint));

	// Apply the actions once, so a click or hotkey can never run an action twice.
	if(PlayAction)
		NewPage = g_Config.m_UiPage >= CMenus::PAGE_INTERNET && g_Config.m_UiPage <= CMenus::PAGE_FAVORITE_COMMUNITY_5 ? g_Config.m_UiPage : CMenus::PAGE_INTERNET;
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
		{
			GameClient()->m_Menus.ShowQuitPopup();
		}
		else
		{
			Client()->Quit();
		}
	}

	if(NewPage != -1)
	{
		GameClient()->m_Menus.SetShowStart(false);
		GameClient()->m_Menus.SetMenuPage(NewPage);
	}
}

bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() && // no modifier
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
