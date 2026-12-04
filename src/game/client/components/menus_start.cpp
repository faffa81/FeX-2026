/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include <algorithm>

#include <base/color.h>

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/localization.h>
#include <game/version.h>

namespace
{
constexpr float CARD_ROUNDING = 12.0f;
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
} // namespace

void CMenusStart::DrawCard(const CUIRect &Rect)
{
	// 1px light border with a slightly lighter surface, so the cards read as
	// panels on top of the glass surface of the menu
	Rect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f), IGraphics::CORNER_ALL, CARD_ROUNDING);
	CUIRect Inner;
	Rect.Margin(1.0f, &Inner);
	Inner.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f), IGraphics::CORNER_ALL, CARD_ROUNDING - 1.0f);
}

void CMenusStart::DrawFontIcon(const CUIRect &Rect, const char *pIcon, float Size, ColorRGBA Color)
{
	TextRender()->SetFontPreset(EFontPreset::ICON_FONT);
	TextRender()->SetRenderFlags(ETextRenderFlags::TEXT_RENDER_FLAG_ONLY_ADVANCE_WIDTH | ETextRenderFlags::TEXT_RENDER_FLAG_NO_X_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_Y_BEARING | ETextRenderFlags::TEXT_RENDER_FLAG_NO_PIXEL_ALIGNMENT | ETextRenderFlags::TEXT_RENDER_FLAG_NO_OVERSIZE);
	Ui()->DoLabel(&Rect, pIcon, Size, TEXTALIGN_MC, LabelProps(Color));
	TextRender()->SetRenderFlags(0);
	TextRender()->SetFontPreset(EFontPreset::DEFAULT_FONT);
}

bool CMenusStart::DoDashboardButton(CButtonContainer *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active, bool Accent, bool Centered, float FontSize)
{
	if(Rect.w < 8.0f || Rect.h < 8.0f)
		return false;

	const bool Hovered = Ui()->HotItem() == pId;
	const ColorRGBA AccentCol = AccentColor();
	const float Luma = 0.299f * AccentCol.r + 0.587f * AccentCol.g + 0.114f * AccentCol.b;

	ColorRGBA Fill;
	ColorRGBA Text;
	if(Accent)
	{
		Fill = AccentCol.WithAlpha(Hovered ? 1.0f : 0.85f);
		Text = Luma > 0.55f ? ColorRGBA(0.04f, 0.04f, 0.05f, 1.0f) : ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
	}
	else if(Active)
	{
		Fill = AccentCol.WithAlpha(Hovered ? 0.45f : 0.30f);
		Text = ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f);
	}
	else
	{
		Fill = ColorRGBA(0.0f, 0.0f, 0.0f, Hovered ? 0.34f : 0.22f);
		Text = ColorRGBA(1.0f, 1.0f, 1.0f, Hovered ? 0.95f : 0.75f);
	}

	Rect.Draw(Fill, IGraphics::CORNER_ALL, std::min(9.0f, Rect.h * 0.3f));

	if(pIcon != nullptr)
	{
		const float Padding = std::clamp(Rect.h * 0.22f, 5.0f, 12.0f);
		CUIRect Inner;
		Rect.Margin(Padding, &Inner);

		CUIRect IconRect, TextRect;
		Inner.VSplitLeft(std::min(Inner.h, 26.0f), &IconRect, &TextRect);
		TextRect.VSplitLeft(3.0f, nullptr, &TextRect);

		DrawFontIcon(IconRect, pIcon, std::min(Inner.h * 1.3f, Rect.h * 0.52f), Text);

		if(pText != nullptr)
			Ui()->DoLabel(&TextRect, pText, FontSize, TEXTALIGN_ML, LabelProps(Text));
	}
	else if(pText != nullptr)
	{
		CUIRect TextRect;
		Rect.HMargin(Rect.h * 0.12f, &TextRect);
		Ui()->DoLabel(&TextRect, pText, FontSize, Centered ? TEXTALIGN_MC : TEXTALIGN_ML, LabelProps(Text));
	}

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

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
	DrawFontIcon(Avatar, FontIcon::USER, std::min(Avatar.h * 0.55f, 18.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f));

	CUIRect Name, Subtitle;
	Texts.HSplitMid(&Name, &Subtitle, 0.0f);

	const char *pName = g_Config.m_PlayerName[0] != '\0' ? g_Config.m_PlayerName : Localize("Player");
	const char *pSubtitle = g_Config.m_PlayerClan[0] != '\0' ? g_Config.m_PlayerClan : Localize("Edit profile");

	Ui()->DoLabel(&Name, pName, 11.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f)));
	Ui()->DoLabel(&Subtitle, pSubtitle, 8.5f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f)));

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);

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
	bool PlayerSettingsAction = false;

	int NewPage = -1;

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
		if(DoDashboardButton(&s_ConsoleButton, ConsoleButton, FontIcon::TERMINAL, nullptr, false, false, true, 12.0f))
			GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}

	// Left navigation rail.
	CUIRect RailPanel, Content;
	Body.VSplitLeft(std::clamp(Body.w * 0.19f, 138.0f, 186.0f), &RailPanel, &Content);
	Content.VSplitLeft(14.0f, nullptr, &Content);

	DrawCard(RailPanel);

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
	CUIRect NavItem;
	RailMain.HSplitTop(32.0f, &NavItem, &RailMain);

	static CButtonContainer s_PlayNav;
	if(DoDashboardButton(&s_PlayNav, NavItem, FontIcon::PLAY, Localize("Play", "Start menu"), true, false, false, 10.5f))
		PlayAction = true;

	RailMain.HSplitTop(3.0f, nullptr, &RailMain);
	RailMain.HSplitTop(32.0f, &NavItem, &RailMain);
	static CButtonContainer s_DemosNav;
	if(DoDashboardButton(&s_DemosNav, NavItem, FontIcon::CLAPPERBOARD, Localize("Demos"), false, false, false, 10.5f))
		DemosAction = true;

	RailMain.HSplitTop(3.0f, nullptr, &RailMain);
	RailMain.HSplitTop(32.0f, &NavItem, &RailMain);
	static CButtonContainer s_EditorNav;
	if(DoDashboardButton(&s_EditorNav, NavItem, FontIcon::PEN_TO_SQUARE, Localize("Editor"), false, false, false, 10.5f))
		EditorAction = true;

	const bool LocalServerRunning = GameClient()->m_LocalServer.IsServerRunning();

	RailMain.HSplitTop(3.0f, nullptr, &RailMain);
	RailMain.HSplitTop(32.0f, &NavItem, &RailMain);
	static CButtonContainer s_ServerNav;
	if(DoDashboardButton(&s_ServerNav, NavItem, FontIcon::NETWORK_WIRED, LocalServerRunning ? Localize("Stop server") : Localize("Run server"), LocalServerRunning, false, false, 10.5f))
		ServerAction = true;

	RailMain.HSplitTop(3.0f, nullptr, &RailMain);
	RailMain.HSplitTop(32.0f, &NavItem, &RailMain);
	static CButtonContainer s_SettingsNav;
	if(DoDashboardButton(&s_SettingsNav, NavItem, FontIcon::GEAR, Localize("Settings"), false, false, false, 10.5f))
		SettingsAction = true;

	// Divider between navigation and community links.
	RailMain.HSplitTop(9.0f, nullptr, &RailMain);
	CUIRect Divider;
	RailMain.HSplitTop(1.0f, &Divider, &RailMain);
	Divider.VMargin(2.0f, &Divider);
	Divider.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f), IGraphics::CORNER_NONE, 0.0f);
	RailMain.HSplitTop(9.0f, nullptr, &RailMain);

	const bool UnreadNews = g_Config.m_UiUnreadNews != 0;

	RailMain.HSplitTop(24.0f, &NavItem, &RailMain);
	static CButtonContainer s_NewsNav;
	if(DoDashboardButton(&s_NewsNav, NavItem, FontIcon::NEWSPAPER, Localize("News"), UnreadNews, false, false, 9.5f))
		NewsAction = true;

	RailMain.HSplitTop(2.0f, nullptr, &RailMain);
	RailMain.HSplitTop(24.0f, &NavItem, &RailMain);
	static CButtonContainer s_WebsiteNav;
	if(DoDashboardButton(&s_WebsiteNav, NavItem, FontIcon::EARTH_AMERICAS, Localize("Website"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://ddnet.org/"));

	RailMain.HSplitTop(2.0f, nullptr, &RailMain);
	RailMain.HSplitTop(24.0f, &NavItem, &RailMain);
	static CButtonContainer s_TutorialNav;
	if(DoDashboardButton(&s_TutorialNav, NavItem, FontIcon::CIRCLE_PLAY, Localize("Tutorial"), false, false, false, 9.5f))
		GameClient()->m_Menus.JoinTutorial();

	RailMain.HSplitTop(2.0f, nullptr, &RailMain);
	RailMain.HSplitTop(24.0f, &NavItem, &RailMain);
	static CButtonContainer s_LearnNav;
	if(DoDashboardButton(&s_LearnNav, NavItem, FontIcon::BOOKMARK, Localize("Learn"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));

	RailMain.HSplitTop(2.0f, nullptr, &RailMain);
	RailMain.HSplitTop(24.0f, &NavItem, &RailMain);
	static CButtonContainer s_DiscordNav;
	if(DoDashboardButton(&s_DiscordNav, NavItem, FontIcon::COMMENT, Localize("Discord"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://ddnet.org/discord"));

	static CButtonContainer s_QuitButton;
	if(DoDashboardButton(&s_QuitButton, QuitButton, FontIcon::POWER_OFF, Localize("Quit"), false, false, false, 10.0f))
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
	DrawCard(HeroCard);

	CUIRect Hero;
	HeroCard.Margin(20.0f, &Hero);

	CUIRect HeroText, HeroCta;
	Hero.VSplitRight(std::clamp(Hero.w * 0.32f, 150.0f, 230.0f), &HeroText, &HeroCta);
	HeroText.VSplitRight(CARD_GAP * 1.5f, &HeroText, nullptr);

	CUIRect HeroTitle, HeroBody, HeroHint;
	HeroText.HSplitTop(32.0f, &HeroTitle, &HeroBody);
	HeroBody.HSplitBottom(16.0f, &HeroBody, &HeroHint);

	Ui()->DoLabel(&HeroTitle, Localize("Ready to play?"), 24.0f, TEXTALIGN_ML, LabelProps(TextPrimary));
	Ui()->DoLabel(&HeroBody, Localize("Pick a server or watch a demo."), 10.0f, TEXTALIGN_ML, LabelProps(TextMuted));
	Ui()->DoLabel(&HeroHint, Localize("Press Enter to play"), 8.5f, TEXTALIGN_ML, LabelProps(TextFaint));

	CUIRect PlayButton, TutorialButton;
	HeroCta.HSplitTop(HeroCta.h * 0.62f, &PlayButton, &TutorialButton);
	TutorialButton.HSplitTop(8.0f, nullptr, &TutorialButton);

	static CButtonContainer s_PlayButton;
	if(DoDashboardButton(&s_PlayButton, PlayButton, nullptr, Localize("PLAY"), false, true, true, 22.0f))
		PlayAction = true;

	static CButtonContainer s_TutorialButton;
	if(DoDashboardButton(&s_TutorialButton, TutorialButton, FontIcon::CIRCLE_PLAY, Localize("Tutorial"), false, false, false, 10.5f))
		GameClient()->m_Menus.JoinTutorial();

	// Quick access card.
	CUIRect QuickCard, CommunityCard;
	Middle.VSplitLeft(Middle.w * 0.55f, &QuickCard, &CommunityCard);
	CommunityCard.VSplitLeft(CARD_GAP, nullptr, &CommunityCard);

	DrawCard(QuickCard);
	CUIRect Quick;
	QuickCard.Margin(14.0f, &Quick);

	CUIRect QuickTitle, QuickGrid;
	Quick.HSplitTop(16.0f, &QuickTitle, &QuickGrid);
	QuickGrid.HSplitTop(8.0f, nullptr, &QuickGrid);
	Ui()->DoLabel(&QuickTitle, Localize("Quick access"), 10.5f, TEXTALIGN_ML, LabelProps(TextMuted));

	CUIRect QuickRowTop, QuickRowBottom, TileA, TileB;
	QuickGrid.HSplitMid(&QuickRowTop, &QuickRowBottom, 8.0f);
	QuickRowTop.VSplitMid(&TileA, &TileB, 8.0f);

	static CButtonContainer s_DemosTile;
	if(DoDashboardButton(&s_DemosTile, TileA, FontIcon::CLAPPERBOARD, Localize("Demos"), false, false, false, 9.5f))
		DemosAction = true;

	static CButtonContainer s_EditorTile;
	if(DoDashboardButton(&s_EditorTile, TileB, FontIcon::PEN_TO_SQUARE, Localize("Editor"), false, false, false, 9.5f))
		EditorAction = true;

	QuickRowBottom.VSplitMid(&TileA, &TileB, 8.0f);

	static CButtonContainer s_ServerTile;
	if(DoDashboardButton(&s_ServerTile, TileA, FontIcon::NETWORK_WIRED, LocalServerRunning ? Localize("Stop server") : Localize("Run server"), LocalServerRunning, false, false, 9.5f))
		ServerAction = true;

	static CButtonContainer s_SettingsTile;
	if(DoDashboardButton(&s_SettingsTile, TileB, FontIcon::GEAR, Localize("Settings"), false, false, false, 9.5f))
		SettingsAction = true;

	// Community card.
	DrawCard(CommunityCard);
	CUIRect Community;
	CommunityCard.Margin(14.0f, &Community);

	CUIRect CommunityTitle, CommunityGrid;
	Community.HSplitTop(16.0f, &CommunityTitle, &CommunityGrid);
	CommunityGrid.HSplitTop(8.0f, nullptr, &CommunityGrid);
	Ui()->DoLabel(&CommunityTitle, Localize("Community"), 10.5f, TEXTALIGN_ML, LabelProps(TextMuted));

	CUIRect CommunityRowTop, CommunityRowBottom, LinkA, LinkB;
	CommunityGrid.HSplitMid(&CommunityRowTop, &CommunityRowBottom, 8.0f);
	CommunityRowTop.VSplitMid(&LinkA, &LinkB, 8.0f);

	static CButtonContainer s_WebsiteLink;
	if(DoDashboardButton(&s_WebsiteLink, LinkA, FontIcon::EARTH_AMERICAS, Localize("Website"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://ddnet.org/"));

	static CButtonContainer s_TutorialLink;
	if(DoDashboardButton(&s_TutorialLink, LinkB, FontIcon::CIRCLE_PLAY, Localize("Tutorial"), false, false, false, 9.5f))
		GameClient()->m_Menus.JoinTutorial();

	CommunityRowBottom.VSplitMid(&LinkA, &LinkB, 8.0f);

	static CButtonContainer s_LearnLink;
	if(DoDashboardButton(&s_LearnLink, LinkA, FontIcon::BOOKMARK, Localize("Learn"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));

	static CButtonContainer s_DiscordLink;
	if(DoDashboardButton(&s_DiscordLink, LinkB, FontIcon::COMMENT, Localize("Discord"), false, false, false, 9.5f))
		Client()->ViewLink(Localize("https://ddnet.org/discord"));

	// News strip.
	DrawCard(NewsCard);
	CUIRect News;
	NewsCard.Margin(14.0f, &News);

	CUIRect NewsText, NewsButtonRect;
	News.VSplitRight(150.0f, &NewsText, &NewsButtonRect);
	NewsText.VSplitRight(14.0f, &NewsText, nullptr);

	CUIRect NewsTitle, NewsSubtitle;
	NewsText.HSplitMid(&NewsTitle, &NewsSubtitle, 0.0f);

	char aNewsTitle[128];
	str_format(aNewsTitle, sizeof(aNewsTitle), Localize("FeX %s is out"), CLIENT_RELEASE_VERSION);
	Ui()->DoLabel(&NewsTitle, aNewsTitle, 13.0f, TEXTALIGN_ML, LabelProps(TextPrimary));
	Ui()->DoLabel(&NewsSubtitle, Localize("Read the release notes and the latest community news."), 9.0f, TEXTALIGN_ML, LabelProps(TextMuted));

	NewsButtonRect.HMargin(std::max(0.0f, (NewsButtonRect.h - 36.0f) * 0.5f), &NewsButtonRect);
	static CButtonContainer s_ReadNewsButton;
	if(DoDashboardButton(&s_ReadNewsButton, NewsButtonRect, FontIcon::NEWSPAPER, Localize("Read news"), UnreadNews, false, false, 10.0f))
		NewsAction = true;

	// Status line: update state on the left, version on the right.
	CUIRect StatusText, StatusVersion;
	Status.VSplitRight(160.0f, &StatusText, &StatusVersion);

#if defined(CONF_AUTOUPDATE)
	const IUpdater::EUpdaterState UpdaterState = Updater()->GetCurrentState();
	const bool NeedUpdate = GameClient()->m_TClient.NeedUpdate();
	const char *pUpdateButtonLabel = nullptr;
	bool UpdateButtonAccent = false;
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
	}
	else if(UpdaterState == IUpdater::FAIL)
	{
		str_copy(aUpdateText, Localize("Update failed, check the log"));
		UpdateTextColor = ColorRGBA(1.0f, 0.4f, 0.4f, 1.0f);
		pUpdateButtonLabel = Localize("Retry");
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
		if(DoDashboardButton(&s_UpdateButton, UpdateButton, nullptr, pUpdateButtonLabel, false, UpdateButtonAccent, true, 9.0f))
		{
			if(UpdaterState == IUpdater::NEED_RESTART)
				Client()->Restart();
			else
				Updater()->InitiateUpdate();
		}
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
