// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_EASTER_EGGS_H
#define GAME_CLIENT_COMPONENTS_FEX_EASTER_EGGS_H

#include <engine/console.h>

#include <game/client/component.h>

/**
 * The things that are not documented anywhere.
 *
 * One of them is a familiar key sequence; another is reachable from the
 * ClickGUI once you know what to search for. Celebrate() paints a few seconds
 * of falling confetti and a waving word over the game. Nothing here changes
 * gameplay, sends anything to a server or saves state.
 */
class CEasterEggs : public CComponent
{
public:
	int Sizeof() const override { return sizeof(*this); }
	void OnInit() override;
	void OnConsoleInit() override;
	bool OnInput(const IInput::CEvent &Event) override;
	void OnRender() override;

	/** Starts the short celebration. Safe to call at any time. */
	void Celebrate();

private:
	static void ConEgg(IConsole::IResult *pResult, void *pUserData);

	/** Index into the secret key sequence, 0 when nothing matched yet. */
	int m_Sequence = 0;
	int64_t m_SequenceLast = 0;
	/** time() when the celebration started, 0 when it is not running. */
	int64_t m_PartyStart = 0;
	int m_PartySeed = 0;
};

#endif
