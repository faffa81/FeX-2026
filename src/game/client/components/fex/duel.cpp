#include "duel.h"

#include <base/str.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/gameclient.h>
#include <game/localization.h>

#include <algorithm>

namespace
{
	ColorRGBA DuelPanelColor() { return ColorRGBA(0.05f, 0.06f, 0.08f, 0.94f); }
	ColorRGBA DuelRowColor() { return ColorRGBA(0.14f, 0.15f, 0.18f, 0.8f); }
	ColorRGBA DuelAccentColor() { return ColorRGBA(0.20f, 0.46f, 0.80f, 0.92f); }
	ColorRGBA DuelDangerColor() { return ColorRGBA(0.55f, 0.15f, 0.16f, 0.92f); }
} // namespace

CDuel::CDuel()
{
	for(int Side = 0; Side < NUM_SIDES; Side++)
	{
		m_aScore[Side] = 0;
		m_aDown[Side] = false;
	}
	m_Armed = false;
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
	g_Config.m_FexDuelEnable = 1;
	Announce(Localize("1v1: the match started"));
}

void CDuel::Stop()
{
	g_Config.m_FexDuelEnable = 0;
	Announce(Localize("1v1: the match stopped"));
}

void CDuel::ResetScores()
{
	m_aScore[SIDE_OWN] = m_aScore[SIDE_ENEMY] = 0;
	m_Winner = -1;
	m_Armed = false;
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
		// A side is down for the round once every member present on the server
		// is frozen. With a teammate set, both also have to share a real team.
		m_aDown[Side] = Present > 0 && Down == Present && (Present < 2 || (SameTeam && Team > TEAM_FLOCK));
	}
}

void CDuel::OnUpdate()
{
	if(Client()->State() != IClient::STATE_ONLINE)
		return;

	Resolve();

	if(!IsRunning())
		return;

	const int Max = std::max(1, g_Config.m_FexDuelMaxScore);
	for(int Side = 0; Side < NUM_SIDES; Side++)
		m_aScore[Side] = std::min(m_aScore[Side], Max);
	if(m_Winner < 0 && (m_aScore[SIDE_OWN] >= Max || m_aScore[SIDE_ENEMY] >= Max))
	{
		m_Winner = m_aScore[SIDE_OWN] >= Max ? SIDE_OWN : SIDE_ENEMY;
		return;
	}

	if(m_Winner >= 0 || g_Config.m_FexDuelFreezeMode == 0)
		return;

	const bool OwnDown = m_aDown[SIDE_OWN];
	const bool EnemyDown = m_aDown[SIDE_ENEMY];
	if(!OwnDown && !EnemyDown)
	{
		// Both sides are back up, so the next freeze can score again.
		m_Armed = true;
		return;
	}
	if(!m_Armed || (OwnDown && EnemyDown))
		return;

	// The frozen side loses the round, so the other side gets the point.
	Award(OwnDown ? SIDE_ENEMY : SIDE_OWN);
	m_Armed = false;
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

void CDuel::TogglePanel()
{
	m_PanelOpen = !m_PanelOpen;
	if(m_PanelOpen && Client()->State() == IClient::STATE_ONLINE && !GameClient()->m_Menus.IsActive())
	{
		// Opening it in game takes the mouse away from the aim, where it has no
		// visible position. Start in the middle so the cursor is always seen.
		const vec2 Mouse = Ui()->UpdatedMousePos();
		Ui()->OnCursorMove(Graphics()->WindowWidth() * 0.5f - Mouse.x, Graphics()->WindowHeight() * 0.5f - Mouse.y);
	}
}

void CDuel::ClosePanel()
{
	// A name field can still own the keyboard after the panel closes, which
	// would swallow chat and console input, so release it here.
	CLineInput *pInput = CLineInput::GetActiveInput();
	for(int Member = 0; pInput != nullptr && Member < NUM_SLOTS; Member++)
	{
		if(pInput == &m_aNameInputs[Member])
		{
			pInput->Deactivate();
			break;
		}
	}
	m_PanelOpen = false;
}

bool CDuel::OnInput(const IInput::CEvent &Event)
{
	if(!m_PanelOpen)
	{
		if(!(Event.m_Flags & IInput::FLAG_PRESS))
			return false;
		const int Key = Input()->FindKeyByName(g_Config.m_FexDuelKey);
		if(Key <= 0 || Event.m_Key != Key)
			return false;
		if(GameClient()->m_Menus.IsActive() || GameClient()->m_Menus.IsClickGuiOpen() || GameClient()->m_Chat.IsActive() || GameClient()->m_GameConsole.IsActive())
			return false;
		TogglePanel();
		return true;
	}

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

void CDuel::RenderScore() const
{
	const CUIRect Screen = *Ui()->Screen();
	char aScore[64], aInfo[96];
	FormatScore(aScore, sizeof(aScore));

	const float Width = 230.0f, Height = 44.0f;
	CUIRect Box = {Screen.Center().x - Width / 2.0f, 26.0f, Width, Height};
	Box.Draw(ColorRGBA(0.05f, 0.06f, 0.08f, 0.72f), IGraphics::CORNER_ALL, 8.0f);

	CUIRect Score, Info;
	Box.HSplitTop(26.0f, &Score, &Box);
	Box.HSplitTop(18.0f, &Info, &Box);
	if(m_Winner >= 0)
		str_format(aInfo, sizeof(aInfo), "%s", Localize("1v1 match"));
	else
		str_format(aInfo, sizeof(aInfo), Localize("First to %d to win"), std::max(1, g_Config.m_FexDuelMaxScore));

	Ui()->DoLabel(&Score, aScore, 16.0f, TEXTALIGN_MC);
	Ui()->DoLabel(&Info, aInfo, 8.0f, TEXTALIGN_MC);
}

bool CDuel::DoButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Accent, bool Danger)
{
	ColorRGBA Color = Accent ? DuelAccentColor() : Danger ? DuelDangerColor() : DuelRowColor();
	if(pUi->MouseHovered(&Rect))
		Color = ColorRGBA(Color.r * 1.15f, Color.g * 1.15f, Color.b * 1.15f, Color.a);

	Rect.Draw(Color, IGraphics::CORNER_ALL, 5.0f);
	CUIRect Label = Rect;
	pUi->DoLabel(&Label, pLabel, 9.0f, TEXTALIGN_MC);
	return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CDuel::DoToggle(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Value)
{
	Rect.Draw(DuelRowColor(), IGraphics::CORNER_ALL, 5.0f);

	CUIRect Label = Rect, Track, Knob;
	Label.VSplitRight(46.0f, &Label, &Track);
	Track.Margin(4.0f, &Track);
	Track.h = std::min(Track.h, 16.0f);
	Track.y = Rect.y + (Rect.h - Track.h) * 0.5f;
	Track.Draw(ColorRGBA(0.08f, 0.09f, 0.11f, 1.0f), IGraphics::CORNER_ALL, 8.0f);

	Knob = Track;
	Knob.w = Track.w * 0.5f;
	Knob.x = Value ? Track.x + Track.w - Knob.w : Track.x;
	Knob.Draw(Value ? ColorRGBA(0.30f, 0.72f, 0.92f, 1.0f) : ColorRGBA(0.55f, 0.57f, 0.60f, 1.0f), IGraphics::CORNER_ALL, 7.0f);

	pUi->DoLabel(&Label, pLabel, 9.0f, TEXTALIGN_ML);
	return pUi->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

void CDuel::RenderPanel(CUi *pUi)
{
	if(!m_PanelOpen)
		return;

	const CUIRect Screen = *pUi->Screen();
	CUIRect Panel = {Screen.Center().x - 250.0f, Screen.Center().y - 240.0f, 500.0f, 480.0f};
	Panel.Draw(DuelPanelColor(), IGraphics::CORNER_ALL, 12.0f);

	CUIRect Content = Panel;
	Content.Margin(14.0f, &Content);

	CUIRect Row;
	Content.HSplitTop(22.0f, &Row, &Content);
	pUi->DoLabel(&Row, Localize("FeX 1v1"), 16.0f, TEXTALIGN_ML);
	Content.HSplitTop(4.0f, nullptr, &Content);

	Content.HSplitTop(30.0f, &Row, &Content);
	char aBuf[128];
	FormatScore(aBuf, sizeof(aBuf));
	pUi->DoLabel(&Row, aBuf, 18.0f, TEXTALIGN_MC);

	Content.HSplitTop(14.0f, &Row, &Content);
	if(IsRunning())
		str_format(aBuf, sizeof(aBuf), Localize("First to %d to win"), std::max(1, g_Config.m_FexDuelMaxScore));
	else
		str_format(aBuf, sizeof(aBuf), "%s", Localize("The match is not running"));
	pUi->DoLabel(&Row, aBuf, 8.0f, TEXTALIGN_MC);
	Content.HSplitTop(6.0f, nullptr, &Content);

	{
		CUIRect StartRect, ResetRect;
		Content.HSplitTop(24.0f, &Row, &Content);
		Row.VSplitMid(&StartRect, &ResetRect, 8.0f);
		if(DoButton(pUi, &m_StartButton, StartRect, IsRunning() ? Localize("Stop the match") : Localize("Start the match"), IsRunning()))
		{
			if(IsRunning())
				Stop();
			else
				Start();
		}
		if(DoButton(pUi, &m_ResetButton, ResetRect, Localize("Reset the score"), false, true))
			ResetScores();
	}
	Content.HSplitTop(6.0f, nullptr, &Content);

	for(int Member = 0; Member < NUM_SLOTS; Member++)
	{
		Content.HSplitTop(22.0f, &Row, &Content);
		CUIRect Label, Pick, Edit;
		Row.VSplitLeft(96.0f, &Label, &Row);
		Row.VSplitRight(40.0f, &Edit, &Pick);
		Edit.w -= 4.0f;
		Pick.Margin(2.0f, &Pick);
		pUi->DoLabel(&Label, MemberLabel(Member), 8.0f, TEXTALIGN_ML);
		m_aNameInputs[Member].SetBuffer(MemberName(Member), MemberNameSize(Member));
		pUi->DoEditBox(&m_aNameInputs[Member], &Edit, 9.0f);
		if(DoButton(pUi, &m_aMemberButtons[Member], Pick, Localize("pick"), m_SelectedMember == Member))
			m_SelectedMember = Member;
		Content.HSplitTop(3.0f, nullptr, &Content);
	}
	Content.HSplitTop(3.0f, nullptr, &Content);

	Content.HSplitTop(14.0f, &Row, &Content);
	str_format(aBuf, sizeof(aBuf), Localize("Pick a player for %s"), MemberLabel(m_SelectedMember));
	pUi->DoLabel(&Row, aBuf, 8.0f, TEXTALIGN_ML);

	int Rows = 0;
	for(int ClientId = 0; ClientId < MAX_CLIENTS && Rows < 6; ClientId++)
	{
		const CGameClient::CClientData &Client = GameClient()->m_aClients[ClientId];
		if(!Client.m_Active || Client.m_Spec || Client.m_aName[0] == '\0')
			continue;

		Content.HSplitTop(18.0f, &Row, &Content);
		str_format(aBuf, sizeof(aBuf), "%s   (team %d)", Client.m_aName, GameClient()->m_Teams.Team(ClientId));
		if(DoButton(pUi, &m_aPlayerButtons[Rows], Row, aBuf, str_comp(MemberName(m_SelectedMember), Client.m_aName) == 0))
		{
			char *pTarget = MemberName(m_SelectedMember);
			if(str_comp(pTarget, Client.m_aName) == 0)
				pTarget[0] = '\0';
			else
				str_copy(pTarget, Client.m_aName, MemberNameSize(m_SelectedMember));
			m_Armed = false;
		}
		Rows++;
	}
	if(Rows == 0)
	{
		Content.HSplitTop(18.0f, &Row, &Content);
		pUi->DoLabel(&Row, Localize("No players on this server"), 8.0f, TEXTALIGN_ML);
	}
	Content.HSplitTop(6.0f, nullptr, &Content);

	{
		CUIRect Label, Minus, Value, Plus;
		Content.HSplitTop(22.0f, &Row, &Content);
		Row.VSplitLeft(150.0f, &Label, &Row);
		pUi->DoLabel(&Label, Localize("Points to win"), 8.0f, TEXTALIGN_ML);
		Row.VSplitLeft(Row.w - 94.0f, nullptr, &Row);
		Row.VSplitLeft(22.0f, &Minus, &Row);
		Row.VSplitLeft(4.0f, nullptr, &Row);
		Row.VSplitLeft(42.0f, &Value, &Row);
		Row.VSplitLeft(4.0f, nullptr, &Row);
		Row.VSplitLeft(22.0f, &Plus, &Row);
		if(DoButton(pUi, &m_MinusButton, Minus, "-"))
			g_Config.m_FexDuelMaxScore = std::clamp(g_Config.m_FexDuelMaxScore - 1, 1, 100);
		str_format(aBuf, sizeof(aBuf), "%d", g_Config.m_FexDuelMaxScore);
		pUi->DoLabel(&Value, aBuf, 10.0f, TEXTALIGN_MC);
		if(DoButton(pUi, &m_PlusButton, Plus, "+"))
			g_Config.m_FexDuelMaxScore = std::clamp(g_Config.m_FexDuelMaxScore + 1, 1, 100);
		Content.HSplitTop(5.0f, nullptr, &Content);
	}

	Content.HSplitTop(22.0f, &Row, &Content);
	if(DoToggle(pUi, &m_FreezeButton, Row, Localize("Point when a side is frozen in a team"), g_Config.m_FexDuelFreezeMode != 0))
		g_Config.m_FexDuelFreezeMode = g_Config.m_FexDuelFreezeMode != 0 ? 0 : 1;
	Content.HSplitTop(5.0f, nullptr, &Content);

	Content.HSplitTop(22.0f, &Row, &Content);
	if(DoToggle(pUi, &m_HudButton, Row, Localize("Show the score on screen"), g_Config.m_FexDuelHud != 0))
		g_Config.m_FexDuelHud = g_Config.m_FexDuelHud != 0 ? 0 : 1;
	Content.HSplitTop(6.0f, nullptr, &Content);

	Content.HSplitTop(24.0f, &Row, &Content);
	if(DoButton(pUi, &m_CloseButton, Row, Localize("Close")))
		ClosePanel();
}
