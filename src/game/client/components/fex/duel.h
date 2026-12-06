/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_DUEL_H
#define GAME_CLIENT_COMPONENTS_FEX_DUEL_H

#include <engine/console.h>

#include <game/client/component.h>
#include <game/client/lineinput.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_scrollregion.h>

/**
 * FeX 1v1.
 *
 * A client-side score keeper for duels. Each side has up to two names, so a
 * duel can be played alone or with a teammate. Your own side follows the name
 * you set, or your local player while that name is empty. The names are picked
 * from the players on the server or typed, the win target and the point delay
 * are config, and the scores only ever exist on this client: nothing is sent to
 * the server.
 *
 * The score only moves while a match is running, which is started from the
 * panel or the ClickGUI. In freeze mode the component watches the two sides: a
 * side is down once every player of it that is present on the server is frozen
 * (or out of the round). It has to stay down for the configured delay before
 * the other side gets the point, so a freeze at the start of a round or a short
 * stun cannot score by accident. A side without a teammate does not need to be
 * in a team; once a teammate is set, both have to share a team. The point is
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
	/** Still drawing the close animation after the panel was dismissed. */
	bool IsPanelAnimating() const;
	bool IsRunning() const;
	void OpenPanel();
	void TogglePanel();
	void ClosePanel();

	// Match control, also reachable through the console commands.
	void Start();
	void Stop();
	void ResetScores();
	void Award(int Side);

	/** Drawn by CMenus after it updated the UI, so clicks land on this frame. */
	void RenderPanel(CUi *pUi);

private:
	static char *MemberName(int Member);
	static size_t MemberNameSize(int Member);
	static const char *MemberLabel(int Member);
	static void ConReset(IConsole::IResult *pResult, void *pUserData);
	static void ConPanel(IConsole::IResult *pResult, void *pUserData);
	static void ConScore(IConsole::IResult *pResult, void *pUserData);

	bool DoButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Accent = false, bool Danger = false);
	bool DoToggle(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pLabel, bool Value);
	/** Returns -1 or +1 for the button that was pressed, 0 otherwise. */
	int DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, const char *pValue);

	/** Client id whose name matches, or -1 when nobody on the server has it. */
	int FindClient(const char *pName) const;
	/** True when the client is frozen or out of the round. */
	bool IsDown(int ClientId) const;
	void Resolve();
	void Announce(const char *pMessage) const;
	void FormatScore(char *pBuf, size_t Size) const;
	void RenderScore();
	void CloseNameInput();

	int m_aScore[NUM_SIDES];
	/** True while every present member of the side is frozen in a shared team. */
	bool m_aDown[NUM_SIDES];
	/** How many members of the side are on the server right now. */
	int m_aPresent[NUM_SIDES];
	bool m_Armed;
	/** When the currently down side started its delay, or -1 while it is up. */
	double m_DownSince;
	int m_Winner;
	bool m_PanelOpen;
	int m_SelectedMember;

	CLineInput m_aNameInputs[NUM_SLOTS];

	/** Grows the panel from 94% and shrinks it again on close. */
	CSpring m_OpenAnim;
	CScrollRegion m_PlayerScroll;
	/** Multiplier for the button chrome while the panel animates. */
	float m_PanelAlpha = 1.0f;

	CButtonContainer m_aMemberButtons[NUM_SLOTS];
	CButtonContainer m_aPlayerButtons[MAX_CLIENTS];
	CButtonContainer m_MinusButton;
	CButtonContainer m_PlusButton;
	CButtonContainer m_DelayMinusButton;
	CButtonContainer m_DelayPlusButton;
	CButtonContainer m_FreezeButton;
	CButtonContainer m_HudButton;
	CButtonContainer m_StartButton;
	CButtonContainer m_ResetButton;
	CButtonContainer m_CloseButton;
};

#endif
