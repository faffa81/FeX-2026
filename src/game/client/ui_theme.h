/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_THEME_H
#define GAME_CLIENT_UI_THEME_H

#include <base/color.h>

/**
 * Surface styles the UI can draw with.
 *
 * The theme is a separate module on purpose: the menus, the settings shell and
 * the future click GUI all ask the same object for colors and glass parameters
 * instead of reading the config variables themselves.
 */
enum class EUiTheme
{
	LIQUID_GLASS = 0,
	FROSTED_GLASS = 1,
	SOLID = 2,
};

/**
 * How FeX buttons paint their own surface on top of the glass pass.
 */
enum class EUiButtonStyle
{
	SOFT = 0,
	GLASS = 1,
	OUTLINE = 2,
};

/**
 * Resolved theme values for the current frame.
 */
struct SUiThemeStyle
{
	EUiTheme m_Theme;
	bool m_Glass;
	int m_GlassMode;
	EUiButtonStyle m_ButtonStyle;
	float m_GlassStrength;
	float m_GlassOpacity;
	float m_Shine;

	ColorRGBA m_Accent;
	ColorRGBA m_AccentText;
	ColorRGBA m_Text;
	ColorRGBA m_TextMuted;
	ColorRGBA m_TextFaint;

	ColorRGBA m_PanelTint;
	ColorRGBA m_PanelFallback;
	ColorRGBA m_PanelSolid;
	ColorRGBA m_CardFill;
	ColorRGBA m_CardEdgeTop;
	ColorRGBA m_CardEdgeSide;

	ColorRGBA m_ButtonFill;
	ColorRGBA m_ButtonHover;
	ColorRGBA m_ButtonActive;
	ColorRGBA m_ButtonAccent;
	ColorRGBA m_ButtonAccentHover;
};

class CUiTheme
{
public:
	/**
	 * Reads the current `ui_*` config variables and resolves the active style.
	 *
	 * @param ThemeOverride -1 follows `ui_theme`; 1 = liquid, 2 = frosted and
	 *        3 = normal. Widgets use this to offer their own surface style.
	 */
	static SUiThemeStyle Style(int ThemeOverride = -1);
	static float Shine();

	/** The accent color shared by every themed surface. */
	static ColorRGBA Accent();

	/** Stable names for settings and tooltips. */
	static const char *Name(EUiTheme Theme);
	static const char *Description(EUiTheme Theme);
	static const char *ButtonStyleName(EUiButtonStyle Style);
	static const char *ButtonStyleDescription(EUiButtonStyle Style);
};

#endif
