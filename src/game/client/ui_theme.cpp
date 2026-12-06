// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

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

SUiThemeStyle CUiTheme::Style(int ThemeOverride)
{
	SUiThemeStyle Style;
	Style.m_Theme = ThemeOverride >= 1 ? static_cast<EUiTheme>(std::clamp(ThemeOverride - 1, 0, 2)) : CurrentTheme();
	Style.m_Glass = Style.m_Theme != EUiTheme::SOLID;
	Style.m_GlassMode = Style.m_Theme == EUiTheme::FROSTED_GLASS ? IGraphics::GLASS_MODE_FROSTED : IGraphics::GLASS_MODE_LIQUID;
	Style.m_ButtonStyle = static_cast<EUiButtonStyle>(std::clamp(g_Config.m_UiButtonStyle, 0, 2));
	Style.m_GlassStrength = std::clamp(g_Config.m_UiGlassStrength / 100.0f, 0.0f, 2.0f);
	// Frosted glass gets blurry and starts copying too much of the scene at high
	// strengths. Keep the cap independent of the saved slider value.
	if(Style.m_Theme == EUiTheme::FROSTED_GLASS)
		Style.m_GlassStrength = std::min(Style.m_GlassStrength, 0.50f);
	Style.m_GlassOpacity = std::clamp(Style.m_Theme == EUiTheme::FROSTED_GLASS ? g_Config.m_UiGlassOpacityFrosted / 100.0f :
			(Style.m_Theme == EUiTheme::SOLID ? g_Config.m_UiGlassOpacitySolid / 100.0f : g_Config.m_UiGlassOpacityLiquid / 100.0f),
		0.0f, 1.0f);
	Style.m_Shine = std::clamp(g_Config.m_UiShine / 100.0f, 0.0f, 1.0f);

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
		Style.m_CardFill = ColorRGBA(0.02f, 0.03f, 0.05f, 0.30f);
		Style.m_PanelSolid = ColorRGBA(0.07f, 0.08f, 0.10f, 0.68f);
	}
	else if(Style.m_Theme == EUiTheme::FROSTED_GLASS)
	{
		Style.m_PanelTint = ColorRGBA(0.05f, 0.05f, 0.06f, 0.26f);
		Style.m_PanelFallback = ColorRGBA(0.04f, 0.04f, 0.05f, 0.70f);
		Style.m_CardFill = ColorRGBA(0.02f, 0.02f, 0.03f, 0.34f);
		Style.m_PanelSolid = ColorRGBA(0.08f, 0.08f, 0.09f, 0.70f);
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

	Style.m_ButtonFill = ColorRGBA(0.02f, 0.03f, 0.05f, 0.42f);
	Style.m_ButtonHover = ColorRGBA(1.0f, 1.0f, 1.0f, 0.16f);
	Style.m_ButtonActive = Style.m_Accent.WithAlpha(0.30f);
	Style.m_ButtonAccent = Style.m_Accent.WithAlpha(0.30f);
	Style.m_ButtonAccentHover = Style.m_Accent.WithAlpha(0.42f);

	if(Style.m_Theme == EUiTheme::SOLID)
	{
		Style.m_ButtonFill = ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f);
		Style.m_ButtonHover = ColorRGBA(1.0f, 1.0f, 1.0f, 0.13f);
	}

	return Style;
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

const char *CUiTheme::ButtonStyleName(EUiButtonStyle Style)
{
	switch(Style)
	{
	case EUiButtonStyle::SOFT:
		return "Soft";
	case EUiButtonStyle::GLASS:
		return "Glass";
	case EUiButtonStyle::OUTLINE:
		return "Outline";
	}
	return "Soft";
}

const char *CUiTheme::ButtonStyleDescription(EUiButtonStyle Style)
{
	switch(Style)
	{
	case EUiButtonStyle::SOFT:
		return "A quiet inset fill with a lit edge and a soft shadow on primary actions.";
	case EUiButtonStyle::GLASS:
		return "A clear glass pill that refracts the menu behind it.";
	case EUiButtonStyle::OUTLINE:
		return "A transparent control drawn with a thin accent or light edge.";
	}
	return "";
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
