// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "duel.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/client/ui_anim.h>
#include <game/localization.h>

#include <algorithm>

namespace
{
	// The same red the ClickGUI paints its panel with, so the 1v1 surface reads
	// as part of the client instead of a separate tool window.
	ColorRGBA Accent() { return ColorRGBA(0.91f, 0.16f, 0.22f, 1.0f); }
	ColorRGBA AccentDeep() { return ColorRGBA(0.52f, 0.04f, 0.10f, 1.0f); }

	void CenterRect(CUIRect &Rect, float Width, float Height)
	{
		Rect.x += (Rect.w - Width) * 0.5f;
		Rect.y += (Rect.h - Height) * 0.5f;
		Rect.w = Width;
		Rect.h = Height;
	}

	void DrawText(CUi *pUi, const CUIRect &Rect, const char *pText, float Size, int Align, float Alpha)
	{
		SLabelProperties Props;
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, Alpha));
		Props.m_MaxWidth = Rect.w;
		Props.m_EllipsisAtEnd = true;
		Props.m_EnableWidthCheck = false;
		pUi->DoLabel(&Rect, pText, Size, Align, Props);
	}
} // namespace

CDuel::CDuel()
{
	for(int Side = 0; Side < NUM_SIDES; Side++)
	{
		m_aScore[Side] = 0;
		m_aDown[Side] = false;
		m_aPresent[Side] = 0;
	}
	m_Armed = false;
	m_DownSince = -1.0;
	m_Winner = -1;
	m_PanelOpen = false;
	m_SelectedMember = 0;
}

char *CDuel::MemberName(int Member)
{
	switch(Member)
	{
	case 0: return g_Config.m_FexDuelOwnName;
	case 1: return g_Config.m_FexDuelMateName;
	case 2: return g_Config.m_FexDuelEnemyName;
	default: return g_Config.m_FexDuelEnemyMateName;
	}
}

size_t CDuel::MemberNameSize(int Member)
{
	switch(Member)
	{
	case 0: return sizeof(g_Config.m_FexDuelOwnName);
	case 1: return sizeof(g_Config.m_FexDuelMateName);
	case 2: return sizeof(g_Config.m_FexDuelEnemyName);
	default: return sizeof(g_Config.m_FexDuelEnemyMateName);
	}
}

const char *CDuel::MemberLabel(int Member)
{
	switch(Member)
	{
	case 0: return Localize("Your name");
	case 1: return Localize("Your teammate");
	case 2: return Localize("Enemy");
	default: return Localize("Enemy teammate");
	}
}

bool CDuel::IsRunning() const
{
	return g_Config.m_FexDuelEnable != 0;
}

void CDuel::Start()
{
	m_aScore[SIDE_OWN] = m_aScore[SIDE_ENEMY] = 0;
	m_Winner = -1;
	m_Armed = false;
	m_DownSince = -1.0;
	g_Config.m_FexDuelEnable = 1;
	Announce(Localize("1v1: the match started"));
}

void CDuel::Stop()
{
	g_Config.m_FexDuelEnable = 0;
	m_Armed = false;
	m_DownSince = -1.0;
	Announce(Localize("1v1: the match stopped"));
}

void CDuel::ResetScores()
{
	m_aScore[SIDE_OWN] = m_aScore[SIDE_ENEMY] = 0;
	m_Winner = -1;
	m_Armed = false;
	m_DownSince = -1.0;
	Announce(Localize("1v1: the score was reset"));
}

void CDuel::Announce(const char *pMessage) const
{
	GameClient()->Echo(pMessage);
}

int CDuel::FindClient(const char *pName) const
{
	if(pName[0] == '\0')
		return -1;
	for(int ClientId = 0; ClientId < MAX_CLIENTS; ClientId++)
	{
		const CGameClient::CClientData &Client = GameClient()->m_aClients[ClientId];
		if(Client.m_Active && !Client.m_Spec && str_comp_nocase(Client.m_aName, pName) == 0)
			return ClientId;
	}
	return -1;
}

bool CDuel::IsDown(int ClientId) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return true;
	const CGameClient::CClientData &Client = GameClient()->m_aClients[ClientId];
	if(!Client.m_Active || Client.m_Spec)
		return true;
	if(Client.m_FreezeEnd > 0 || Client.m_DeepFrozen)
		return true;
	return !GameClient()->m_Snap.m_aCharacters[ClientId].m_Active;
}

void CDuel::Resolve()
{
	for(int Side = 0; Side < NUM_SIDES; Side++)
	{
		int Present = 0, Down = 0, Team = -1;
		bool SameTeam = true;
		for(int Member = 0; Member < NUM_MEMBERS; Member++)
		{
			const int Slot = Side * NUM_MEMBERS + Member;
			int ClientId;
			if(MemberName(Slot)[0] != '\0')
				ClientId = FindClient(MemberName(Slot));
			else
				ClientId = Side == SIDE_OWN && Member == 0 ? GameClient()->m_Snap.m_LocalClientId : -1;
			if(ClientId < 0 || !GameClient()->m_aClients[ClientId].m_Active || GameClient()->m_aClients[ClientId].m_Spec)
				continue;

			Present++;
			if(IsDown(ClientId))
				Down++;

			const int ClientTeam = GameClient()->m_Teams.Team(ClientId);
			if(Team < 0)
				Team = ClientTeam;
			else if(Team != ClientTeam)
				SameTeam = false;
		}
		m_aPresent[Side] = Present;
		// A side is down for the round once every member present on the server
		// is frozen. With a teammate set, both also have to share a real team.
		m_aDown[Side] = Present > 0 && Down == Present && (Present < 2 || (SameTeam && Team > TEAM_FLOCK));
	}
}

void CDuel::OnUpdate()
{
	// The open/close spring runs in every state so a panel closed while the
	// connection dropped still plays its animation out.
	m_OpenAnim.SetTarget(m_PanelOpen ? 1.0f : 0.0f);
	m_OpenAnim.Update(std::clamp(Client()->FrameTimeAverage(), 0.001f, 0.1f));
	if(!CAnimations::Enabled() || CAnimations::Off() || CAnimations::ReducedMotion())
		m_OpenAnim.Snap(m_PanelOpen ? 1.0f : 0.0f);

	if(Client()->State() != IClient::STATE_ONLINE)
		return;

	Resolve();

	if(!IsRunning())
	{
		m_DownSince = -1.0;
		return;
	}

	const int Max = std::max(1, g_Config.m_FexDuelMaxScore);
	for(int Side = 0; Side < NUM_SIDES; Side++)
		m_aScore[Side] = std::min(m_aScore[Side], Max);
	if(m_Winner < 0 && (m_aScore[SIDE_OWN] >= Max || m_aScore[SIDE_ENEMY] >= Max))
	{
		m_Winner = m_aScore[SIDE_OWN] >= Max ? SIDE_OWN : SIDE_ENEMY;
		return;
	}

	if(m_Winner >= 0 || g_Config.m_FexDuelFreezeMode == 0)
	{
		m_DownSince = -1.0;
		return;
	}

	const bool OwnDown = m_aDown[SIDE_OWN];
	const bool EnemyDown = m_aDown[SIDE_ENEMY];
	if(!OwnDown && !EnemyDown)
	{
		// Both sides are back up, so the next freeze can score again.
		m_Armed = true;
		m_DownSince = -1.0;
		return;
	}
	if(!m_Armed || (OwnDown && EnemyDown))
	{
		m_DownSince = -1.0;
		return;
	}

	// The frozen side loses the round only after it stayed down for the whole
	// delay, so a spawn freeze or a short freeze does not hand out a point.
	const double Now = (double)time_get() / (double)time_freq();
	if(m_DownSince < 0.0)
	{
		m_DownSince = Now;
		return;
	}
	if(Now - m_DownSince < std::clamp(g_Config.m_FexDuelDelay, 0, 30))
		return;

	const int Winner = OwnDown ? SIDE_ENEMY : SIDE_OWN;
	m_DownSince = -1.0;
	m_Armed = false;
	// A side that is not on the server cannot win a round it did not play.
	if(m_aPresent[Winner] > 0)
		Award(Winner);
}

void CDuel::Award(int Side)
{
	if(Side < 0 || Side >= NUM_SIDES || m_Winner >= 0)
		return;

	const int Max = std::max(1, g_Config.m_FexDuelMaxScore);
	m_aScore[Side] = std::min(m_aScore[Side] + 1, Max);

	char aScore[64], aBuf[128];
	str_format(aScore, sizeof(aScore), "%d : %d", m_aScore[SIDE_OWN], m_aScore[SIDE_ENEMY]);
	str_format(aBuf, sizeof(aBuf), Localize("1v1: %s"), aScore);
	Announce(aBuf);

	if(m_aScore[Side] >= Max)
	{
		m_Winner = Side;
		Announce(Side == SIDE_OWN ? Localize("1v1: you won the match") : Localize("1v1: the enemy won the match"));
	}
}

void CDuel::CloseNameInput()
{
	CLineInput *pInput = CLineInput::GetActiveInput();
	for(int Member = 0; pInput != nullptr && Member < NUM_SLOTS; Member++)
	{
		if(pInput == &m_aNameInputs[Member])
		{
			pInput->Deactivate();
			break;
		}
	}
}

void CDuel::OpenPanel()
{
	if(m_PanelOpen)
		return;
	m_PanelOpen = true;
	if(Client()->State() == IClient::STATE_ONLINE && !GameClient()->m_Menus.IsActive())
	{
		// Opening it in game takes the mouse away from the aim, where it has no
		// visible position. Start in the middle so the cursor is always seen.
		const vec2 Mouse = Ui()->UpdatedMousePos();
		Ui()->OnCursorMove(Graphics()->WindowWidth() * 0.5f - Mouse.x, Graphics()->WindowHeight() * 0.5f - Mouse.y);
	}
}

void CDuel::TogglePanel()
{
	if(m_PanelOpen)
		ClosePanel();
	else
		OpenPanel();
}

void CDuel::ClosePanel()
{
	// A name field can still own the keyboard after the panel closes, which
	// would swallow chat and console input, so release it here.
	CloseNameInput();
	m_PanelOpen = false;
	m_OpenAnim.SetTarget(0.0f);
}

bool CDuel::IsPanelAnimating() const
{
	return !m_PanelOpen && m_OpenAnim.Value() > 0.002f;
}

bool CDuel::OnInput(const IInput::CEvent &Event)
{
	if(!m_PanelOpen)
		return false;

	// The panel owns the keyboard and the mouse while it is open, so a click on
	// a panel button never fires a weapon and typing never runs a bind.
	Ui()->OnInput(Event);
	if(!CLineInput::GetActiveInput() && (Event.m_Flags & IInput::FLAG_PRESS) && Event.m_Key == KEY_ESCAPE)
	{
		ClosePanel();
		return true;
	}
	return true;
}

void CDuel::OnConsoleInit()
{
	Console()->Register("fex_duel_panel", "", CFGFLAG_CLIENT, ConPanel, this, "Open or close the FeX 1v1 panel");
	Console()->Register("fex_duel_reset", "", CFGFLAG_CLIENT, ConReset, this, "Reset the FeX 1v1 score");
	Console()->Register("fex_duel_score", "i[side]", CFGFLAG_CLIENT, ConScore, this, "Give a FeX 1v1 point to 0 (you) or 1 (enemy)");
}

void CDuel::ConReset(IConsole::IResult *pResult, void *pUserData)
{
	static_cast<CDuel *>(pUserData)->ResetScores();
}

void CDuel::ConPanel(IConsole::IResult *pResult, void *pUserData)
{
	static_cast<CDuel *>(pUserData)->TogglePanel();
}

void CDuel::ConScore(IConsole::IResult *pResult, void *pUserData)
{
	static_cast<CDuel *>(pUserData)->Award(pResult->GetInteger(0));
}

void CDuel::OnStateChange(int NewState, int OldState)
{
	if(NewState == IClient::STATE_ONLINE)
		return;
	m_aScore[SIDE_OWN] = m_aScore[SIDE_ENEMY] = 0;
	m_Winner = -1;
	m_Armed = false;
	m_DownSince = -1.0;
	if(m_PanelOpen)
		CloseNameInput();
	m_PanelOpen = false;
}

void CDuel::OnRender()
{
	if(!g_Config.m_FexDuelHud || !IsRunning())
		return;
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;
	if(GameClient()->m_Menus.IsActive() || GameClient()->m_Menus.IsClickGuiOpen())
		return;
	if(GameClient()->m_Scoreboard.IsActive())
		return;

	RenderScore();
}

void CDuel::FormatScore(char *pBuf, size_t Size) const
{
	if(m_Winner >= 0)
		str_format(pBuf, Size, "%s", m_Winner == SIDE_OWN ? Localize("You won") : Localize("Enemy won"));
	else
		str_format(pBuf, Size, "%d : %d", m_aScore[SIDE_OWN], m_aScore[SIDE_ENEMY]);
}

void CDuel::RenderScore()
{
	// The HUD draws in its own 300-high space; the UI measures in its 600-high
	// one, so restore that mapping before placing the overlay under the timer.
	Ui()->MapScreen();
	const CUIRect Screen = *Ui()->Screen();
	char aScore[64], aInfo[96];
	FormatScore(aScore, sizeof(aScore));
	const int Players = m_aPresent[SIDE_OWN] + m_aPresent[SIDE_ENEMY];

	if(m_Winner >= 0)
		str_format(aInfo, sizeof(aInfo), Localize("%d players"), Players);
	else if(g_Config.m_FexDuelFreezeMode != 0)
		str_format(aInfo, sizeof(aInfo), Localize("First to %d · %d players · %ds delay"), std::max(1, g_Config.m_FexDuelMaxScore), Players, std::clamp(g_Config.m_FexDuelDelay, 0, 30));
	else
		str_format(aInfo, sizeof(aInfo), Localize("First to %d · %d players"), std::max(1, g_Config.m_FexDuelMaxScore), Players);

	const float Width = 224.0f, Height = 36.0f;
	CUIRect Box = {Screen.Center().x - Width / 2.0f, 26.0f, Width, Height};
	Box.Draw(ColorRGBA(0.05f, 0.02f, 0.03f, 0.62f), IGraphics::CORNER_ALL, 9.0f);

	CUIRect Tint = Box;
	Tint.HSplitTop(Box.h * 0.55f, &Tint, nullptr);
	Tint.Draw(ColorRGBA(Accent().r, Accent().g, Accent().b, 0.18f), IGraphics::CORNER_T, 9.0f);

	CUIRect Line = Box;
	Line.h = 1.0f;
	Line.x += 9.0f;
	Line.w -= 18.0f;
	Line.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.16f), IGraphics::CORNER_NONE, 0.0f);

	CUIRect Score, Info;
	Box.HSplitTop(23.0f, &Score, &Info);
	DrawText(Ui(), Score, aScore, 14.0f, TEXTALIGN_MC, 0.96f);
	DrawText(Ui(), Info, aInfo, 7.0f, TEXTALIGN_MC, 0.55f);
}

bool CDuel::DoButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Accent_, bool Danger)
{
	const bool Hovered = pUi->HotItem() == pId;
	ColorRGBA Fill = Accent_ ? ColorRGBA(Accent().r, Accent().g, Accent().b, 0.82f) : Danger ? ColorRGBA(AccentDeep().r, AccentDeep().g, AccentDeep().b, 0.85f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.07f);
	if(Hovered)
		Fill = ColorRGBA(std::min(1.0f, Fill.r + 0.10f), std::min(1.0f, Fill.g + 0.10f), std::min(1.0f, Fill.b + 0.10f), std::min(1.0f, Fill.a + 0.06f));

	Rect.Draw(Fill.WithMultipliedAlpha(m_PanelAlpha), IGraphics::CORNER_ALL, 5.0f);
	DrawText(pUi, Rect, pLabel, 8.0f, TEXTALIGN_MC, (Accent_ || Danger ? 0.98f : 0.80f) * m_PanelAlpha);
	return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CDuel::DoToggle(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Value)
{
	const bool Hovered = pUi->HotItem() == pId;
	Rect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, (Hovered ? 0.09f : 0.05f) * m_PanelAlpha), IGraphics::CORNER_ALL, 5.0f);

	CUIRect Label = Rect, Track;
	Label.VSplitRight(34.0f, &Label, &Track);
	CenterRect(Track, 30.0f, 14.0f);
	pUi->RenderFeXToggle(Track, Value ? 1.0f : 0.0f, Hovered ? 1.0f : 0.0f, m_PanelAlpha);
	DrawText(pUi, Label, pLabel, 7.5f, TEXTALIGN_ML, 0.72f * m_PanelAlpha);
	return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

int CDuel::DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, const char *pValue)
{
	CUIRect Label, Row = Rect, Minus, Value, Plus;
	Row.VSplitLeft(Row.w - 92.0f, &Label, &Row);
	DrawText(pUi, Label, pLabel, 7.5f, TEXTALIGN_ML, 0.62f);
	Row.VSplitLeft(22.0f, &Minus, &Row);
	Row.VSplitLeft(3.0f, nullptr, &Row);
	Row.VSplitLeft(40.0f, &Value, &Row);
	Row.VSplitLeft(3.0f, nullptr, &Row);
	Row.VSplitLeft(22.0f, &Plus, &Row);

	int Step = 0;
	if(DoButton(pUi, pMinusId, Minus, "-"))
		Step = -1;
	DrawText(pUi, Value, pValue, 8.0f, TEXTALIGN_MC, 0.85f);
	if(DoButton(pUi, pPlusId, Plus, "+"))
		Step = 1;
	return Step;
}

void CDuel::RenderPanel(CUi *pUi)
{
	const float Open = m_OpenAnim.Value();
	if(Open <= 0.002f)
		return;
	m_PanelAlpha = Open;

	// The panel is drawn after the menu, which may have left another screen
	// mapping behind. Map explicitly so it is always centred and sized in the
	// same 600-high space as the ClickGUI.
	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	// Scaling the panel scales every inner frame with it, because the whole
	// layout is derived from this rect.
	const float WidgetScale = 0.94f + 0.06f * Open;
	const float Width = 470.0f * WidgetScale, Height = 300.0f * WidgetScale;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Open) * 10.0f, Width, Height};

	CUIRect Shadow = Panel;
	Shadow.x -= 2.0f;
	Shadow.y += 3.0f;
	Shadow.w += 4.0f;
	Shadow.h += 4.0f;
	Shadow.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f * Open), IGraphics::CORNER_ALL, 16.0f);

	pUi->RenderFeXGlass(Panel, 14.0f, EUiGlassSurface::PANEL, false, -1, Open);

	// Same red gradient recipe as the ClickGUI: a lit red top half, a deep red
	// bottom half and one hairline, so both overlays read as one family.
	CUIRect Upper = Panel, Lower;
	Upper.HSplitTop(Panel.h * 0.55f, &Upper, &Lower);
	Upper.Draw(ColorRGBA(Accent().r, Accent().g, Accent().b, 0.15f * Open), IGraphics::CORNER_T, 14.0f);
	Lower.Draw(ColorRGBA(AccentDeep().r, AccentDeep().g, AccentDeep().b, 0.12f * Open), IGraphics::CORNER_B, 14.0f);

	CUIRect Hairline = Panel;
	Hairline.x += 14.0f;
	Hairline.w -= 28.0f;
	Hairline.h = 1.0f;
	Hairline.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.22f * Open), IGraphics::CORNER_NONE, 0.0f);

	CUIRect Content = Panel;
	Content.Margin(12.0f, &Content);

	CUIRect Header, Body;
	Content.HSplitTop(24.0f, &Header, &Body);
	Body.HSplitTop(6.0f, nullptr, &Body);

	{
		CUIRect Mark, Title, Close;
		Header.VSplitLeft(20.0f, &Mark, &Header);
		Header.VSplitLeft(7.0f, nullptr, &Header);
		Header.VSplitRight(20.0f, &Title, &Close);
		CenterRect(Mark, 20.0f, 20.0f);
		Mark.Draw(ColorRGBA(Accent().r, Accent().g, Accent().b, 0.92f), IGraphics::CORNER_ALL, 6.0f);
		DrawText(pUi, Mark, "F", 11.0f, TEXTALIGN_MC, 1.0f);
		DrawText(pUi, Title, Localize("FeX 1v1"), 11.0f, TEXTALIGN_ML, 0.95f);

		CenterRect(Close, 18.0f, 18.0f);
		const bool CloseHot = pUi->HotItem() == &m_CloseButton;
		Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, CloseHot ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		if(pUi->DoButtonLogic(&m_CloseButton, 0, &Close, BUTTONFLAG_LEFT))
			ClosePanel();
	}

	CUIRect Left, Right;
	Body.VSplitLeft(252.0f, &Left, &Right);
	Right.VSplitLeft(10.0f, nullptr, &Right);

	// ------------------------------------------------------------------ names
	{
		CUIRect LabelRow;
		Left.HSplitTop(11.0f, &LabelRow, &Left);
		DrawText(pUi, LabelRow, Localize("Players"), 7.5f, TEXTALIGN_ML, 0.45f);
		Left.HSplitTop(3.0f, nullptr, &Left);

		for(int Member = 0; Member < NUM_SLOTS; Member++)
		{
			CUIRect Row;
			Left.HSplitTop(24.0f, &Row, &Left);
			Left.HSplitTop(3.0f, nullptr, &Left);
			Row.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f * m_PanelAlpha), IGraphics::CORNER_ALL, 5.0f);

			CUIRect RowInner = Row;
			RowInner.HMargin(5.0f, &RowInner);
			CUIRect Label, Edit, Pick;
			RowInner.VSplitLeft(72.0f, &Label, &RowInner);
			// A fixed gap keeps the pick button clear of the name field at every
			// window size; the old width left the two pills touching.
			RowInner.VSplitRight(44.0f, &Edit, &Pick);
			Edit.w -= 6.0f;
			Pick.HMargin(1.0f, &Pick);

			DrawText(pUi, Label, MemberLabel(Member), 7.0f, TEXTALIGN_ML, 0.58f);
			m_aNameInputs[Member].SetBuffer(MemberName(Member), MemberNameSize(Member));
			static const CFeXInputColorFunction s_InputColor;
			pUi->DoEditBox(&m_aNameInputs[Member], &Edit, 8.0f, IGraphics::CORNER_ALL, {}, &s_InputColor);
			if(DoButton(pUi, &m_aMemberButtons[Member], Pick, Localize("pick"), m_SelectedMember == Member))
				m_SelectedMember = Member;
		}

		Left.HSplitTop(6.0f, nullptr, &Left);
		CUIRect Hint;
		Left.HSplitTop(10.0f, &Hint, &Left);
		DrawText(pUi, Hint, Localize("Pick a player for the selected name"), 7.0f, TEXTALIGN_ML, 0.40f);
		Left.HSplitTop(2.0f, nullptr, &Left);

		// The picker is its own scroll area. Every player on the server is listed,
		// not just the first four, and the rows can never spill over the panel.
		CUIRect Area = Left;
		Area.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.16f * m_PanelAlpha), IGraphics::CORNER_ALL, 5.0f);
		Area.Margin(3.0f, &Area);

		int aPlayers[MAX_CLIENTS];
		int NumPlayers = 0;
		for(int ClientId = 0; ClientId < MAX_CLIENTS; ClientId++)
		{
			const CGameClient::CClientData &Client = GameClient()->m_aClients[ClientId];
			if(Client.m_Active && !Client.m_Spec && Client.m_aName[0] != '\0')
				aPlayers[NumPlayers++] = ClientId;
		}

		CScrollRegionParams Params;
		Params.m_ScrollUnit = 44.0f;
		Params.m_DirectInput = true;
		// The default rail is 20 px wide and its grip 25 px tall, which reads as
		// a second scrollbar in the middle of a 300-unit panel. A hairline with a
		// small dot keeps the player list usable without dominating it.
		Params.m_ScrollbarThickness = 6.0f;
		Params.m_ScrollbarMargin = 2.0f;
		Params.m_SliderMinSize = 10.0f;
		Params.m_RailBgColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.06f);
		Params.m_RailColorTop = ColorRGBA(Accent().r, Accent().g, Accent().b, 0.90f);
		Params.m_RailColorBottom = ColorRGBA(AccentDeep().r, AccentDeep().g, AccentDeep().b, 0.55f);
		Params.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f);
		Params.m_SliderColorHover = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		Params.m_SliderColorGrabbed = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
		m_PlayerScroll.Begin(&Area, &Params);
		Area.h = std::max(Area.h, NumPlayers * 20.0f);

		char aBuf[160];
		for(int RowIndex = 0; RowIndex < NumPlayers; RowIndex++)
		{
			const int ClientId = aPlayers[RowIndex];
			const CGameClient::CClientData &Client = GameClient()->m_aClients[ClientId];
			CUIRect Row;
			Area.HSplitTop(18.0f, &Row, &Area);
			Area.HSplitTop(2.0f, nullptr, &Area);
			if(!m_PlayerScroll.AddRect(Row))
				continue;
			str_format(aBuf, sizeof(aBuf), "%s   (team %d)", Client.m_aName, GameClient()->m_Teams.Team(ClientId));
			if(DoButton(pUi, &m_aPlayerButtons[ClientId], Row, aBuf, str_comp(MemberName(m_SelectedMember), Client.m_aName) == 0))
			{
				char *pTarget = MemberName(m_SelectedMember);
				if(str_comp(pTarget, Client.m_aName) == 0)
					pTarget[0] = '\0';
				else
					str_copy(pTarget, Client.m_aName, MemberNameSize(m_SelectedMember));
				m_Armed = false;
				m_DownSince = -1.0;
			}
		}
		if(NumPlayers == 0)
		{
			CUIRect Row;
			Area.HSplitTop(16.0f, &Row, &Area);
			DrawText(pUi, Row, Localize("No players on this server"), 7.0f, TEXTALIGN_ML, 0.35f);
		}
		m_PlayerScroll.End();
	}

	// ---------------------------------------------------------------- match
	{
		CUIRect ScoreCard, Info;
		Right.HSplitTop(44.0f, &ScoreCard, &Right);
		Right.HSplitTop(6.0f, nullptr, &Right);
		ScoreCard.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.28f), IGraphics::CORNER_ALL, 8.0f);
		ScoreCard.HSplitTop(27.0f, &ScoreCard, &Info);

		char aBuf[128];
		FormatScore(aBuf, sizeof(aBuf));
		DrawText(pUi, ScoreCard, aBuf, 16.0f, TEXTALIGN_MC, 0.98f);
		if(IsRunning())
			str_format(aBuf, sizeof(aBuf), Localize("First to %d"), std::max(1, g_Config.m_FexDuelMaxScore));
		else
			str_format(aBuf, sizeof(aBuf), "%s", Localize("The match is not running"));
		DrawText(pUi, Info, aBuf, 7.0f, TEXTALIGN_MC, 0.5f);

		{
			CUIRect Buttons, StartRect, Reset;
			Right.HSplitTop(22.0f, &Buttons, &Right);
			Buttons.VSplitMid(&StartRect, &Reset, 6.0f);
			if(DoButton(pUi, &m_StartButton, StartRect, IsRunning() ? Localize("Stop") : Localize("Start"), !IsRunning()))
			{
				if(IsRunning())
					Stop();
				else
					Start();
			}
			if(DoButton(pUi, &m_ResetButton, Reset, Localize("Reset"), false, true))
				ResetScores();
		}
		Right.HSplitTop(5.0f, nullptr, &Right);

		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			char aValue[16];
			str_format(aValue, sizeof(aValue), "%d", g_Config.m_FexDuelMaxScore);
			const int Step = DoStepper(pUi, &m_MinusButton, &m_PlusButton, Row, Localize("Points to win"), aValue);
			if(Step != 0)
				g_Config.m_FexDuelMaxScore = std::clamp(g_Config.m_FexDuelMaxScore + Step, 1, 100);
		}
		Right.HSplitTop(4.0f, nullptr, &Right);

		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			char aValue[16];
			str_format(aValue, sizeof(aValue), Localize("%d s"), std::clamp(g_Config.m_FexDuelDelay, 0, 30));
			const int Step = DoStepper(pUi, &m_DelayMinusButton, &m_DelayPlusButton, Row, Localize("Point delay"), aValue);
			if(Step != 0)
			{
				g_Config.m_FexDuelDelay = std::clamp(g_Config.m_FexDuelDelay + Step, 0, 30);
				m_Armed = false;
				m_DownSince = -1.0;
			}
		}
		Right.HSplitTop(4.0f, nullptr, &Right);

		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			if(DoToggle(pUi, &m_FreezeButton, Row, Localize("Point when a side stays frozen"), g_Config.m_FexDuelFreezeMode != 0))
			{
				g_Config.m_FexDuelFreezeMode = g_Config.m_FexDuelFreezeMode != 0 ? 0 : 1;
				m_Armed = false;
				m_DownSince = -1.0;
			}
		}
		Right.HSplitTop(3.0f, nullptr, &Right);

		{
			CUIRect Row;
			Right.HSplitTop(22.0f, &Row, &Right);
			if(DoToggle(pUi, &m_HudButton, Row, Localize("Show the score on screen"), g_Config.m_FexDuelHud != 0))
				g_Config.m_FexDuelHud = g_Config.m_FexDuelHud != 0 ? 0 : 1;
		}
	}
}
