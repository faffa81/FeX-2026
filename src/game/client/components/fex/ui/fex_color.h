// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_UI_FEX_COLOR_H
#define GAME_CLIENT_COMPONENTS_FEX_UI_FEX_COLOR_H

#include <base/color.h>

#include <cmath>

/**
 * One FeX colour.
 *
 * It keeps a hue/saturation/lightness base and can cycle that hue on its own,
 * so a cursor ring, a dot and a HUD label all share the same rainbow rules
 * instead of each feature growing its own copy of the effect. The elapsed time
 * is passed in at draw time, which keeps the value frame-rate independent and
 * lets two colours run the cycle out of phase.
 */
struct SFeXColor
{
	ColorHSLA m_Base = ColorHSLA(1.0f, 1.0f, 1.0f, 1.0f);
	bool m_Rainbow = false;
	/** Full hue turns per second. */
	float m_RainbowSpeed = 0.35f;
	/** Multiplies whatever alpha the base already has. */
	float m_Opacity = 1.0f;

	/** Resolves to the colour this frame, cycling the hue when rainbow is on. */
	ColorRGBA Resolve(float Time, float Phase = 0.0f) const
	{
		ColorHSLA Base = m_Base;
		if(m_Rainbow)
		{
			Base.h = Base.h + Time * m_RainbowSpeed + Phase;
			Base.h -= std::floor(Base.h);
		}
		Base.a *= m_Opacity;
		return color_cast<ColorRGBA>(Base);
	}
};

/** Unpacks a config colour (`MACRO_CONFIG_COL`, alpha included) into HSLA. */
inline ColorHSLA FeXUnpackColor(unsigned Packed, float Opacity = 1.0f)
{
	ColorHSLA Result = ColorHSLA(Packed, true);
	Result.a *= Opacity;
	return Result;
}

/** Packs an HSLA colour for the config, keeping alpha. */
inline unsigned FeXPackColor(const ColorHSLA &Color)
{
	return Color.Pack(true);
}

#endif
