// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "bootintro.h"

#include <base/color.h>
#include <base/math.h>
#include <base/time.h>

#include <engine/graphics.h>
#include <engine/input.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/sound.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/components/sounds.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_theme.h>
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>
#include <cmath>

namespace
{
	constexpr float INTRO_DURATION = 20.0f;
	const char *const INTRO_SOUND = "audio/fex_boot.opus";

	ColorRGBA Accent()
	{
		return color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true)).WithAlpha(1.0f);
	}

	ColorRGBA WithAlpha(ColorRGBA Color, float Alpha)
	{
		Color.a *= std::clamp(Alpha, 0.0f, 1.0f);
		return Color;
	}

	SLabelProperties Label(ColorRGBA Color)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		return Props;
	}

	float Segment(float Time, float Start, float End)
	{
		if(Time < Start || Time > End)
			return 0.0f;
		return std::clamp((Time - Start) / 0.55f, 0.0f, 1.0f) * std::clamp((End - Time) / 0.65f, 0.0f, 1.0f);
	}

	float Hash(int Index)
	{
		return std::fmod(std::sin((float)Index * 127.1f) * 43758.5453f, 1.0f);
	}

	void DrawRing(IGraphics *pGraphics, vec2 Center, float Radius, float Thickness, ColorRGBA Color, int Segments = 96)
	{
		pGraphics->TextureClear();
		pGraphics->LinesBegin();
		for(int i = 0; i < Segments; i++)
		{
			const float A0 = 2.0f * pi * (float)i / (float)Segments;
			const float A1 = 2.0f * pi * (float)(i + 1) / (float)Segments;
			IGraphics::CLineItem Line(
				Center.x + std::cos(A0) * Radius, Center.y + std::sin(A0) * Radius,
				Center.x + std::cos(A1) * Radius, Center.y + std::sin(A1) * Radius);
			pGraphics->SetColor(Color);
			pGraphics->LinesDraw(&Line, 1);
		}
		pGraphics->LinesEnd();
		(void)Thickness;
	}
} // namespace

CBootIntro::CBootIntro() = default;

void CBootIntro::OnUpdate()
{
	if(!m_CheckedFirstLaunch)
	{
		m_CheckedFirstLaunch = true;
		m_Active = GameClient()->m_PlayStats.WasFirstLaunch();
		m_LastTick = time_get();
	}
}

void CBootIntro::OnShutdown()
{
	if(m_SoundId >= 0)
	{
		Sound()->Stop(m_SoundId);
		m_SoundId = -1;
	}
}

void CBootIntro::Start()
{
	m_Started = true;
	m_LastTick = time_get();
	GameClient()->m_Sounds.Stop(SOUND_MENU);

	if(!Sound()->IsSoundEnabled())
		return;
	m_SoundId = Sound()->LoadOpus(INTRO_SOUND);
	if(m_SoundId >= 0)
		Sound()->Play(CSounds::CHN_MUSIC, m_SoundId, ISound::FLAG_NO_PANNING, 0.72f);
}

void CBootIntro::Finish()
{
	if(m_Finished)
		return;
	m_Finished = true;
	m_Active = false;
	if(m_SoundId >= 0)
	{
		Sound()->Stop(m_SoundId);
		m_SoundId = -1;
	}
	GameClient()->m_PlayStats.MarkIntroSeen();
	if(g_Config.m_SndEnable && g_Config.m_SndMusic)
		GameClient()->m_Sounds.Enqueue(CSounds::CHN_MUSIC, SOUND_MENU);
}

void CBootIntro::DrawStars(const CUIRect &Screen, float Time, float Alpha)
{
	Graphics()->TextureClear();
	for(int i = 0; i < 150; i++)
	{
		const float SeedX = std::fabs(Hash(i + 1));
		const float SeedY = std::fabs(Hash(i + 77));
		const float SeedS = std::fabs(Hash(i + 151));
		const float Drift = std::fmod(SeedX + Time * (0.0007f + SeedS * 0.0016f), 1.0f);
		const float Twinkle = 0.32f + 0.68f * (0.5f + 0.5f * std::sin(Time * (0.8f + SeedS * 2.2f) + (float)i));
		const float Size = 0.7f + SeedS * 2.2f;
		CUIRect Star;
		Star.x = Screen.x + Drift * Screen.w;
		Star.y = Screen.y + SeedY * Screen.h;
		Star.w = Size;
		Star.h = Size;
		Star.Draw(ColorRGBA(0.72f + SeedS * 0.28f, 0.82f, 1.0f, Alpha * Twinkle * (0.35f + SeedS * 0.65f)), IGraphics::CORNER_ALL, Size);
	}
}

bool CBootIntro::Render()
{
	if(!m_Active)
		return false;

	if(!m_Started)
		Start();

	const int64_t Now = time_get();
	if(m_LastTick != 0 && Now > m_LastTick)
		m_Elapsed += (float)(Now - m_LastTick) / (float)time_freq();
	m_LastTick = Now;
	m_Elapsed = std::clamp(m_Elapsed, 0.0f, INTRO_DURATION);

	const bool MouseDown = Ui()->MouseButton(0);
	if(m_Elapsed > 0.8f &&
		(m_Elapsed >= INTRO_DURATION ||
			Input()->KeyPress(KEY_ESCAPE) || Input()->KeyPress(KEY_SPACE) || Input()->KeyPress(KEY_RETURN) ||
			(MouseDown && !m_WasMouseDown)))
	{
		Finish();
		return true;
	}
	m_WasMouseDown = MouseDown;

	Ui()->MapScreen();
	const CUIRect Screen = *Ui()->Screen();
	const float W = Screen.w;
	const float H = Screen.h;
	const float T = m_Elapsed;
	const float Fade = std::min(1.0f, std::min(T / 0.8f, (INTRO_DURATION - T) / 1.2f));
	const ColorRGBA Base = Accent();

	// Deep-space wash: a cold top, a warmer accent horizon and a dark floor.
	Screen.Draw4(
		ColorRGBA(0.006f, 0.010f, 0.026f, 1.0f),
		ColorRGBA(0.010f, 0.016f, 0.038f, 1.0f),
		ColorRGBA(0.025f, 0.020f, 0.045f, 1.0f),
		ColorRGBA(0.004f, 0.005f, 0.012f, 1.0f),
		IGraphics::CORNER_NONE, 0.0f);
	DrawStars(Screen, T, Fade);

	// Soft nebula glows, kept behind the logo and type.
	CUIRect Nebula;
	Nebula = {W * 0.10f, H * 0.05f, W * 0.65f, H * 0.85f};
	Nebula.Draw(ColorRGBA(0.15f, 0.35f, 0.85f, 0.035f * Fade), IGraphics::CORNER_ALL, Nebula.w * 0.5f);
	Nebula = {W * 0.38f, H * 0.30f, W * 0.70f, H * 0.85f};
	Nebula.Draw(ColorRGBA(Base.r, Base.g, Base.b, 0.045f * Fade), IGraphics::CORNER_ALL, Nebula.w * 0.5f);
	Nebula = {W * 0.60f, H * 0.02f, W * 0.55f, H * 0.55f};
	Nebula.Draw(ColorRGBA(0.55f, 0.18f, 0.80f, 0.032f * Fade), IGraphics::CORNER_ALL, Nebula.w * 0.5f);

	const vec2 Center(W * 0.5f, H * 0.42f);
	const float LogoIn = std::clamp((T - 1.1f) / 2.2f, 0.0f, 1.0f);
	const float LogoScale = 0.72f + 0.28f * (1.0f - std::pow(1.0f - LogoIn, 3.0f));
	const float LogoAlpha = LogoIn * Fade;

	// Orbit rings and moving satellites around the mark.
	const float OrbitFade = std::clamp((T - 1.0f) / 1.4f, 0.0f, 1.0f) * Fade;
	for(int Ring = 0; Ring < 3; Ring++)
	{
		const float Radius = (52.0f + Ring * 31.0f) * LogoScale;
		const ColorRGBA RingColor = WithAlpha(Base, 0.10f * OrbitFade * (1.0f - Ring * 0.20f));
		DrawRing(Graphics(), Center, Radius, 1.0f, RingColor, 80);
		const float Angle = T * (0.28f + Ring * 0.09f) + Ring * 2.1f;
		CUIRect Dot;
		Dot.w = Dot.h = 4.0f - Ring * 0.7f;
		Dot.x = Center.x + std::cos(Angle) * Radius - Dot.w * 0.5f;
		Dot.y = Center.y + std::sin(Angle) * Radius - Dot.h * 0.5f;
		Dot.Draw(WithAlpha(Base, (0.45f - Ring * 0.09f) * OrbitFade), IGraphics::CORNER_ALL, Dot.w);
	}

	// Logo mark with a restrained halo.
	const float MarkSize = 104.0f * LogoScale;
	CUIRect Mark = {Center.x - MarkSize * 0.5f, Center.y - MarkSize * 0.5f, MarkSize, MarkSize};
	CUIRect Halo = Mark;
	Halo.Margin(-18.0f, &Halo);
	Halo.Draw(WithAlpha(Base, 0.055f * LogoAlpha), IGraphics::CORNER_ALL, Halo.w * 0.5f);
	Mark.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.18f * LogoAlpha), IGraphics::CORNER_ALL, 24.0f);
	static IGraphics::CTextureHandle s_Logo = Graphics()->LoadTexture("fex_logo.png", IStorage::TYPE_ALL);
	if(s_Logo.IsValid())
	{
		Graphics()->TextureSet(s_Logo);
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 0.98f * LogoAlpha);
		IGraphics::CQuadItem LogoQuad(Mark.x, Mark.y, Mark.w, Mark.h);
		Graphics()->QuadsDrawTL(&LogoQuad, 1);
		Graphics()->QuadsEnd();
	}

	// Title and the three trailer beats.
	const float TitleAlpha = LogoAlpha;
	CUIRect Title = {0.0f, Center.y + MarkSize * 0.5f + 15.0f, W, 42.0f};
	Ui()->DoLabel(&Title, "FeX", 34.0f, TEXTALIGN_MC, Label(ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f * TitleAlpha)));

	CUIRect Line = {0.0f, Center.y + MarkSize * 0.5f + 54.0f, W, 22.0f};
	const float Beat1 = Segment(T, 2.4f, 6.2f);
	const float Beat2 = Segment(T, 6.4f, 11.2f);
	const float Beat3 = Segment(T, 11.4f, 16.2f);
	if(Beat1 > 0.001f)
		Ui()->DoLabel(&Line, Localize("A new way to move"), 12.0f, TEXTALIGN_MC, Label(ColorRGBA(0.82f, 0.90f, 1.0f, 0.86f * Beat1)));
	if(Beat2 > 0.001f)
		Ui()->DoLabel(&Line, Localize("Every match. Every jump. Every world."), 12.0f, TEXTALIGN_MC, Label(ColorRGBA(0.82f, 0.90f, 1.0f, 0.86f * Beat2)));
	if(Beat3 > 0.001f)
		Ui()->DoLabel(&Line, Localize("Welcome to FeX"), 12.0f, TEXTALIGN_MC, Label(ColorRGBA(0.82f, 0.90f, 1.0f, 0.86f * Beat3)));

	const float Final = Segment(T, 16.4f, 19.6f);
	if(Final > 0.001f)
	{
		CUIRect Version = {0.0f, H * 0.74f, W, 24.0f};
		char aVersion[96];
		str_format(aVersion, sizeof(aVersion), "%s %s", CLIENT_NAME, FEX_VERSION_FULL);
		Ui()->DoLabel(&Version, aVersion, 9.0f, TEXTALIGN_MC, Label(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f * Final)));
	}

	// A thin trailer progress line, then the skip hint.
	const float Progress = std::clamp(T / INTRO_DURATION, 0.0f, 1.0f);
	CUIRect Bar = {W * 0.31f, H - 55.0f, W * 0.38f, 2.0f};
	Bar.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.12f * Fade), IGraphics::CORNER_ALL, 1.0f);
	CUIRect Fill = Bar;
	Fill.w *= Progress;
	Fill.Draw(WithAlpha(Base, 0.88f * Fade), IGraphics::CORNER_ALL, 1.0f);
	CUIRect Skip = {0.0f, H - 36.0f, W - 18.0f, 16.0f};
	Ui()->DoLabel(&Skip, Localize("Click or press Esc to skip"), 7.5f, TEXTALIGN_MR, Label(ColorRGBA(1.0f, 1.0f, 1.0f, 0.30f * Fade)));

	Graphics()->SetColor(1.0f, 1.0f, 1.0f, 1.0f);
	TextRender()->TextColor(TextRender()->DefaultTextColor());
	return true;
}
