/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_FEX_DUEL_H
#define GAME_CLIENT_COMPONENTS_FEX_DUEL_H

#include <engine/console.h>

#include <game/client/component.h>
#include <game/client/lineinput.h>
#include <game/client/ui.h>

/**
 * FeX 1v1.
 *
 * A client-side score keeper for duels. Each side has up to two names, so a
 * duel can be played alone or with a teammate. Your own side follows the name
 * you set, or your local player while that name is empty. The names are picked
 * from the players on the server or typed, the win target is config, and the
 * scores only ever exist on this client: nothing is sent to the server.
 *
 * In freeze mode the component watches the two sides. A side is down once every
 * player of it that is present on the server is frozen (or out of the round),
 * and the other side gets the point. A side without a teammate does not need to
 * be in a team; once a teammate is set, both have to share a team. The point is
 * given once per round: the match re-arms when both sides are back up.
 */
class CDuel : public CComponent
{
public:
	enum
	{
		SIDE_OWN = 0,
		SIDE_ENEMY = 1,
		NUM_SIDES = 2,
		/** Two names per side: you and your teammate, the enemy and theirs. */
		NUM_MEMBERS = 2,
		NUM_SLOTS = NUM_SIDES * NUM_MEMBERS,
	};

	CDuel();
	int Sizeof() const override { return sizeof(*this); }
	void OnConsoleInit() override;
	void OnStateChange(int NewState, int OldState) override;
	void OnUpdate() override;
	void OnRender() override;
	bool OnInput(const IInput::CEvent &Event) override;

	bool IsPanelOpen() const { return m_PanelOpen; }
	bool IsRunning() const;
	void TogglePanel();
	void ClosePanel();

	// Match control, also reachable through the console commands.
	void Start();
	void Stop();
	void ResetScores();
	void Award(int Side);

	int Score(int Side) const;
	/** -1 while the match runs, else the side that reached the win target. */
	int Winner() const { return m_Winner; }

	/** Drawn by CMenus after it updated the UI, so clicks land on this frame. */
	void RenderPanel(CUi *pUi);

private:
	static char *MemberName(int Member);
	static size_t MemberNameSize(int Member);
	static const char *MemberLabel(int Member);
	static void ConStart(IConsole::IResult *pResult, void *pUserData);
	static void ConStop(IConsole::IResult *pResult, void *pUserData);
	static void ConReset(IConsole::IResult *pResult, void *pUserData);
	static void ConPanel(IConsole::IResult *pResult, void *pUserData);
	static void ConScore(IConsole::IResult *pResult, void *pUserData);
	static void ConSet(IConsole::IResult *pResult, void *pUserData);

	bool DoButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Accent = false, bool Danger = false);
	bool DoToggle(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Value);

	/** Client id whose name matches, or -1 when nobody on the server has it. */
	int FindClient(const char *pName) const;
	/** True when the client is frozen or out of the round. */
	bool IsDown(int ClientId) const;
	void Resolve();
	void Announce(const char *pMessage) const;
	void RenderScore() const;

	int m_aScore[NUM_SIDES];
	/** Client ids of the two members per side, -1 for an empty slot. */
	int m_aMembers[NUM_SIDES][NUM_MEMBERS];
	bool m_aPresent[NUM_SIDES];
	bool m_aDown[NUM_SIDES];
	bool m_aSharedTeam[NUM_SIDES];
	bool m_Armed;
	int m_Winner;
	bool m_PanelOpen;
	int m_SelectedMember;

	CLineInput m_aNameInputs[NUM_SLOTS];

	CButtonContainer m_aMemberButtons[NUM_SLOTS];
	CButtonContainer m_aPlayerButtons[8];
	CButtonContainer m_MinusButton;
	CButtonContainer m_PlusButton;
	CButtonContainer m_FreezeButton;
	CButtonContainer m_HudButton;
	CButtonContainer m_StartButton;
	CButtonContainer m_ResetButton;
	CButtonContainer m_CloseButton;
};

#endif
