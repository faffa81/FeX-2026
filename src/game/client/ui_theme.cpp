#include "ui_theme.h"

#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <algorithm>

namespace
{
	EUiTheme CurrentTheme()
	{
		return static_cast<EUiTheme>(std::clamp(g_Config.m_UiTheme, 0, 2));
	}
}

ColorRGBA CUiTheme::Accent()
{
	return color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true)).WithAlpha(1.0f);
}

SUiThemeStyle CUiTheme::Style()
{
	SUiThemeStyle Style;
	Style.m_Theme = CurrentTheme();
	Style.m_Glass = Style.m_Theme != EUiTheme::SOLID;
	Style.m_GlassMode = Style.m_Theme == EUiTheme::FROSTED_GLASS ? IGraphics::GLASS_MODE_FROSTED : IGraphics::GLASS_MODE_LIQUID;
	Style.m_GlassStrength = std::clamp(g_Config.m_UiGlassStrength / 100.0f, 0.0f, 2.0f);
	Style.m_Shine = std::clamp(g_Config.m_UiShine / 100.0f, 0.0f, 1.0f);
	Style.m_Rounding = 12.0f;

	Style.m_Accent = Accent();
	const float AccentLuma = 0.299f * Style.m_Accent.r + 0.587f * Style.m_Accent.g + 0.114f * Style.m_Accent.b;
	Style.m_AccentText = AccentLuma > 0.55f ? ColorRGBA(0.04f, 0.04f, 0.05f, 1.0f) : ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);

	Style.m_Text = ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f);
	Style.m_TextMuted = ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f);
	Style.m_TextFaint = ColorRGBA(1.0f, 1.0f, 1.0f, 0.4f);

	if(Style.m_Theme == EUiTheme::LIQUID_GLASS)
	{
		Style.m_PanelTint = ColorRGBA(0.035f, 0.045f, 0.070f, 0.20f);
		Style.m_PanelFallback = ColorRGBA(0.03f, 0.04f, 0.06f, 0.62f);
		Style.m_CardFill = ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f);
		Style.m_PanelSolid = ColorRGBA(0.07f, 0.08f, 0.10f, 0.62f);
	}
	else if(Style.m_Theme == EUiTheme::FROSTED_GLASS)
	{
		Style.m_PanelTint = ColorRGBA(0.05f, 0.05f, 0.06f, 0.26f);
		Style.m_PanelFallback = ColorRGBA(0.04f, 0.04f, 0.05f, 0.70f);
		Style.m_CardFill = ColorRGBA(1.0f, 1.0f, 1.0f, 0.07f);
		Style.m_PanelSolid = ColorRGBA(0.08f, 0.08f, 0.09f, 0.62f);
	}
	else
	{
		Style.m_PanelTint = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
		Style.m_PanelFallback = ColorRGBA(0.045f, 0.05f, 0.065f, 0.62f);
		Style.m_CardFill = ColorRGBA(0.11f, 0.12f, 0.15f, 0.98f);
		Style.m_PanelSolid = ColorRGBA(0.045f, 0.05f, 0.065f, 0.62f);
	}

	Style.m_CardEdgeTop = ColorRGBA(1.0f, 1.0f, 1.0f, Style.m_Glass ? 0.16f : 0.10f);
	Style.m_CardEdgeSide = ColorRGBA(1.0f, 1.0f, 1.0f, Style.m_Glass ? 0.08f : 0.05f);

	Style.m_ButtonFill = ColorRGBA(0.0f, 0.0f, 0.0f, 0.22f);
	Style.m_ButtonHover = ColorRGBA(1.0f, 1.0f, 1.0f, 0.12f);
	Style.m_ButtonActive = Style.m_Accent.WithAlpha(0.30f);
	Style.m_ButtonAccent = Style.m_Accent.WithAlpha(0.85f);
	Style.m_ButtonAccentHover = Style.m_Accent.WithAlpha(1.0f);

	if(Style.m_Theme == EUiTheme::SOLID)
	{
		Style.m_ButtonFill = ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f);
		Style.m_ButtonHover = ColorRGBA(1.0f, 1.0f, 1.0f, 0.13f);
	}

	return Style;
}

EUiTheme CUiTheme::Current()
{
	return CurrentTheme();
}

bool CUiTheme::IsGlass()
{
	return CurrentTheme() != EUiTheme::SOLID;
}

int CUiTheme::GlassMode()
{
	return CurrentTheme() == EUiTheme::FROSTED_GLASS ? IGraphics::GLASS_MODE_FROSTED : IGraphics::GLASS_MODE_LIQUID;
}

float CUiTheme::GlassStrength()
{
	return std::clamp(g_Config.m_UiGlassStrength / 100.0f, 0.0f, 2.0f);
}

float CUiTheme::Shine()
{
	return std::clamp(g_Config.m_UiShine / 100.0f, 0.0f, 1.0f);
}

const char *CUiTheme::Name(EUiTheme Theme)
{
	switch(Theme)
	{
	case EUiTheme::LIQUID_GLASS:
		return "Liquid glass";
	case EUiTheme::FROSTED_GLASS:
		return "Frosted glass";
	case EUiTheme::SOLID:
		return "Normal";
	}
	return "Liquid glass";
}

const char *CUiTheme::Description(EUiTheme Theme)
{
	switch(Theme)
	{
	case EUiTheme::LIQUID_GLASS:
		return "Refracting glass that bends the scene and catches the light.";
	case EUiTheme::FROSTED_GLASS:
		return "Blurred ground glass with grain and a soft rim light.";
	case EUiTheme::SOLID:
		return "Flat panels without refraction, for readability.";
	}
	return "";
}
