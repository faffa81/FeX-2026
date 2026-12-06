/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_ANIM_DRAW_H
#define GAME_CLIENT_UI_ANIM_DRAW_H

#include <base/color.h>
#include <engine/graphics.h>

#include "ui_rect.h"

/**
 * Small drawing helpers used by the animation kit. They intentionally sit on
 * top of CUIRect/IGraphics so the existing menu renderer remains the source of
 * truth for geometry and blending.
 */
namespace UiAnimDraw
{
	void DrawPill(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, ColorRGBA Color);
	void DrawSoftShadow(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, float Alpha);
	void DrawCheckMark(IGraphics *pGraphics, const CUIRect &Rect, float Progress, ColorRGBA Color);
} // namespace UiAnimDraw

#endif
