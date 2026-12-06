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
	constexpr double PARTY_SECONDS = 11.0;
	constexpr int NUM_CONFETTI = 92;
	constexpr float TWO_PI = 6.28318530718f;

	const char *const s_apEggLines[] = {
		"I have no memory of this place.",
		"It is not a bug. It is a secret.",
		"There is no easter egg here. Move along.",
		"404: egg not found. Try harder.",
		"Made with too much red and not enough sleep.",
	};

	/** Cubic ease out, the same shape the UI springs settle into. */
	float EaseOut(float T)
	{
		T = std::clamp(T, 0.0f, 1.0f);
		const float Inv = 1.0f - T;
		return 1.0f - Inv * Inv * Inv;
	}

	void AddFreeformQuad(IGraphics *pGraphics, const vec2 &Center, float HalfWidth, float HalfHeight, float Rotation)
	{
		const float Cos = std::cos(Rotation);
		const float Sin = std::sin(Rotation);
		const vec2 AxisX(Cos * HalfWidth, Sin * HalfWidth);
		const vec2 AxisY(-Sin * HalfHeight, Cos * HalfHeight);
		const vec2 A = Center - AxisX - AxisY;
		const vec2 B = Center + AxisX - AxisY;
		const vec2 C = Center - AxisX + AxisY;
		const vec2 D = Center + AxisX + AxisY;
		const IGraphics::CFreeformItem Item(A.x, A.y, B.x, B.y, C.x, C.y, D.x, D.y);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	}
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
	// time_get() instead of time(): seconds would be a slideshow, and the whole
	// point of the overlay is that it moves.
	m_PartyStart = time_get();
	m_PartySeed = (int)(Client()->GameTick(g_Config.m_ClDummy) % 977) + (int)(time_get() % 211);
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

	const double Now = time_get();
	const double Elapsed = (Now - (double)m_PartyStart) / (double)time_freq();
	if(Elapsed < 0.0 || Elapsed > PARTY_SECONDS)
	{
		m_PartyStart = 0;
		return;
	}

	const float T = (float)Elapsed;
	const float Width = 300.0f * Graphics()->ScreenAspect();
	const float Height = 300.0f;
	Graphics()->MapScreenToSize(Width, Height);

	// Fade in over the first quarter second and out over the last second and a
	// half, so the overlay never appears or disappears in one frame.
	const float FadeIn = std::clamp(T * 4.0f, 0.0f, 1.0f);
	const float FadeOut = std::clamp((float)(PARTY_SECONDS - Elapsed) / 1.5f, 0.0f, 1.0f);
	const float Fade = FadeIn * FadeOut;

	// A soft dark veil keeps the pieces readable over bright maps.
	Graphics()->TextureClear();
	Graphics()->SetColor(0.02f, 0.0f, 0.03f, 0.22f * FadeIn * FadeOut);
	const IGraphics::CQuadItem Veil(0.0f, 0.0f, Width, Height);
	Graphics()->QuadsBegin();
	Graphics()->QuadsDrawTL(&Veil, 1);
	Graphics()->QuadsEnd();

	// Confetti: thin strips that spin as they fall and drift sideways. Every
	// piece is deterministic from the seed, so a dropped frame never makes the
	// field jump.
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	for(int i = 0; i < NUM_CONFETTI; i++)
	{
		const int Seed = m_PartySeed + i * 137;
		const float Offset = (float)(Seed % 100) / 100.0f;
		const float Speed = 0.20f + (float)(i % 7) * 0.026f;
		const float Phase = std::fmod(Offset + T * Speed, 1.0f);
		const float X = std::fmod((float)Seed * 0.37f, Width) + std::sin(T * 1.6f + (float)i * 0.8f) * 14.0f;
		const float Y = -14.0f + Phase * (Height + 28.0f);
		const float Rotation = T * (1.2f + (float)(i % 5) * 0.55f) + (float)i;
		const float Swing = 0.55f + 0.45f * std::sin(T * 3.1f + (float)i);
		const float HalfWidth = 1.1f + (float)(i % 3) * 0.5f;
		const float HalfHeight = (2.6f + (float)((i / 3) % 3) * 1.1f) * std::max(0.18f, std::fabs(Swing));
		const float Hue = std::fmod((float)Seed * 0.618f + T * 52.0f, 360.0f);
		const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(Hue / 360.0f, 0.82f, 0.62f, (0.90f * Fade) * (0.55f + 0.45f * std::fabs(Swing))));
		Graphics()->SetColor(Color.r, Color.g, Color.b, Color.a);
		AddFreeformQuad(Graphics(), vec2(X, Y), HalfWidth, HalfHeight, Rotation);
	}
	Graphics()->QuadsEnd();

	// The word pops in with a slight overshoot and keeps breathing. A dimmer,
	// larger copy behind it is the glow, and a light sweep crosses it once.
	const char *pText = "FEX";
	const float Pop = EaseOut(T * 2.4f);
	const float Overshoot = 1.0f + 0.10f * std::sin(std::clamp(T * 6.0f, 0.0f, 3.14159f));
	const float Size = 34.0f * (0.55f + 0.45f * Pop) * Overshoot;
	const float TextWidth = TextRender()->TextWidth(Size, pText);
	const float CenterX = Width / 2.0f - TextWidth / 2.0f;
	const float CenterY = Height / 2.0f - Size * 0.9f;
	const float Hue = std::fmod(T * 70.0f, 360.0f) / 360.0f;
	const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(Hue, 0.55f, 0.72f, Fade));

	TextRender()->TextColor(ColorRGBA(Color.r, Color.g, Color.b, 0.10f * Fade));
	TextRender()->Text(CenterX - Size * 0.06f, CenterY - Size * 0.04f, Size * 1.12f, pText, -1.0f);
	TextRender()->Text(CenterX + Size * 0.06f, CenterY + Size * 0.04f, Size * 1.12f, pText, -1.0f);
	TextRender()->TextColor(Color);
	TextRender()->Text(CenterX, CenterY, Size, pText, -1.0f);

	// One thin light sweep under the word, so the reveal reads as a banner.
	const float SweepT = std::clamp((T - 0.15f) / 0.9f, 0.0f, 1.0f);
	if(SweepT > 0.0f && SweepT < 1.0f)
	{
		const float LineWidth = TextWidth * 1.6f;
		const float LineX = CenterX + TextWidth * 0.5f - LineWidth * 0.5f + (SweepT - 0.5f) * LineWidth;
		Graphics()->TextureClear();
		Graphics()->SetColor(Color.r, Color.g, Color.b, 0.55f * Fade * (1.0f - std::fabs(SweepT - 0.5f) * 2.0f));
		const IGraphics::CQuadItem Line(LineX, CenterY + Size * 1.05f, LineWidth * 0.45f, 1.2f);
		Graphics()->QuadsBegin();
		Graphics()->QuadsDrawTL(&Line, 1);
		Graphics()->QuadsEnd();
	}

	TextRender()->TextColor(TextRender()->DefaultTextColor());
}
