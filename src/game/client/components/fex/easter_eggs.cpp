// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "easter_eggs.h"

#include <algorithm>

#include <base/color.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/localization.h>

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iterator>

namespace
{
	constexpr int PARTY_SECONDS = 9;
	constexpr int NUM_CONFETTI = 54;

	const char *const s_apEggLines[] = {
		"I have no memory of this place.",
		"It is not a bug. It is a secret.",
		"There is no easter egg here. Move along.",
		"404: egg not found. Try harder.",
		"Made with too much red and not enough sleep.",
	};
} // namespace

void CEasterEggs::OnInit()
{
	m_Sequence = 0;
	m_SequenceLast = 0;
	m_PartyStart = 0;
}

void CEasterEggs::OnConsoleInit()
{
	Console()->Register("fex_egg", "?i[index]", CFGFLAG_CLIENT, ConEgg, this, "Ask for an egg");
}

void CEasterEggs::ConEgg(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CEasterEggs *>(pUserData);
	const int Index = pResult->NumArguments() > 0 ? pResult->GetInteger(0) : (int)(::time(nullptr) % (int)std::size(s_apEggLines));
	pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "fex_egg", s_apEggLines[std::clamp(Index, 0, (int)std::size(s_apEggLines) - 1)]);
}

void CEasterEggs::Celebrate()
{
	m_PartyStart = (int64_t)::time(nullptr);
	m_PartySeed = (int)(m_PartyStart % 977) + (int)(Client()->GameTick(g_Config.m_ClDummy) % 211);
}

bool CEasterEggs::OnInput(const IInput::CEvent &Event)
{
	if(!(Event.m_Flags & IInput::FLAG_PRESS))
		return false;

	// Only the tail of the sequence is swallowed: B and A are ordinary game
	// keys, so a stray press before the sequence matched must reach the game.
	static const int s_aSequence[] = {KEY_UP, KEY_UP, KEY_DOWN, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_LEFT, KEY_RIGHT, KEY_B, KEY_A};
	constexpr int SequenceLength = (int)std::size(s_aSequence);

	if(GameClient()->m_GameConsole.IsActive() || GameClient()->m_Chat.IsActive() || GameClient()->m_Menus.IsActive())
	{
		m_Sequence = 0;
		return false;
	}

	// A stale half-sequence should not wait forever for its continuation.
	if(m_Sequence > 0 && (int64_t)::time(nullptr) - m_SequenceLast > 5)
		m_Sequence = 0;
	m_SequenceLast = (int64_t)::time(nullptr);

	if(Event.m_Key == s_aSequence[m_Sequence])
	{
		m_Sequence++;
		if(m_Sequence == SequenceLength)
		{
			m_Sequence = 0;
			Celebrate();
			return true;
		}
		// Consume only the end of the sequence, where no movement key is left.
		return m_Sequence >= SequenceLength - 2;
	}

	m_Sequence = Event.m_Key == s_aSequence[0] ? 1 : 0;
	return false;
}

void CEasterEggs::OnRender()
{
	if(m_PartyStart == 0)
		return;

	const double Elapsed = (double)::time(nullptr) - (double)m_PartyStart;
	if(Elapsed < 0.0 || Elapsed > PARTY_SECONDS)
	{
		m_PartyStart = 0;
		return;
	}

	const float Width = 300.0f * Graphics()->ScreenAspect();
	const float Height = 300.0f;
	Graphics()->MapScreenToSize(Width, Height);

	const float Fade = Elapsed > PARTY_SECONDS - 1.5 ? (float)((PARTY_SECONDS - Elapsed) / 1.5) : 1.0f;

	// Confetti: deterministic positions from the seed, so a dropped frame never
	// makes the pieces jump.
	Graphics()->TextureClear();
	for(int i = 0; i < NUM_CONFETTI; i++)
	{
		const int Seed = m_PartySeed + i * 137;
		const float X = std::fmod((float)Seed, Width) + std::sin((float)(Elapsed * 2.1 + i)) * 9.0f;
		const float Y = std::fmod((float)(Seed * 7 % 300) + (float)Elapsed * (26.0f + (i % 5) * 9.0f), Height + 20.0f) - 10.0f;
		const float Hue = std::fmod((float)Seed * 0.618f + (float)Elapsed * 40.0f, 360.0f);
		const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(Hue / 360.0f, 0.85f, 0.62f, 0.85f * Fade));
		Graphics()->SetColor(Color);
		const float Size = 1.6f + (i % 3) * 0.9f;
		Graphics()->DrawRect(X, Y, Size, Size * 2.2f, Color, IGraphics::CORNER_ALL, Size * 0.4f);
	}

	// The word breathes with the confetti and uses the FeX red as its base.
	const char *pText = "FEX";
	const float Size = 26.0f + std::sin((float)Elapsed * 3.0f) * 2.5f;
	const float TextWidth = TextRender()->TextWidth(Size, pText);
	const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(std::fmod((float)Elapsed * 70.0f, 360.0f) / 360.0f, 0.55f, 0.72f, Fade));
	TextRender()->TextColor(Color);
	TextRender()->Text(Width / 2.0f - TextWidth / 2.0f, Height / 2.0f - Size, Size, pText, -1.0f);
	TextRender()->TextColor(TextRender()->DefaultTextColor());

	Graphics()->MapScreenToSize(Width, Height);
}
