// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_STYLE_H
#define GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_STYLE_H

#include <engine/graphics.h>

#include <game/client/ui.h>

/**
 * Drawing primitives shared by every HUD background.
 *
 * They paint freeform geometry instead of textures, so a surface stays crisp at
 * any resolution and can have a different radius per corner. That is what makes
 * the liquid join possible: the corner facing a connected element is squared
 * while the far corners keep the rounding of the parent.
 */
namespace FeXHudStyle
{
	/** Corner order: top left, top right, bottom right, bottom left. */
	void RoundedRect(IGraphics *pGraphics, const CUIRect &Rect, const float aRadii[4], ColorRGBA Color, float Rotation = 0.0f);
	void RoundedOutline(IGraphics *pGraphics, const CUIRect &Rect, const float aRadii[4], ColorRGBA Color, float Thickness, float Rotation = 0.0f);

	/**
	 * The neck between two connected boxes.
	 *
	 * `Upper` and `Lower` are the facing boxes; the shape tapers from the upper
	 * width to the lower one, so a small element hanging under a large panel
	 * reads as liquid pulled down from it instead of two stacked cards.
	 */
	void VerticalBridge(IGraphics *pGraphics, const CUIRect &Upper, const CUIRect &Lower, ColorRGBA Color);
	void HorizontalBridge(IGraphics *pGraphics, const CUIRect &Left, const CUIRect &Right, ColorRGBA Color);

	/** Adds a soft light band to a surface without leaving its rounded shape. */
	void Sheen(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, ColorRGBA Color, float HeightRatio = 0.45f);
} // namespace FeXHudStyle

#endif
