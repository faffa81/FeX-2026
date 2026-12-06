/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#include "ui_anim_draw.h"

#include <algorithm>
#include <cmath>

void UiAnimDraw::DrawPill(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, ColorRGBA Color)
{
	if(pGraphics == nullptr || Rect.w <= 0.0f || Rect.h <= 0.0f)
		return;
	Rect.Draw(Color, IGraphics::CORNER_ALL, std::min(Rounding, std::min(Rect.w, Rect.h) * 0.5f));
}

void UiAnimDraw::DrawSoftShadow(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, float Alpha)
{
	if(pGraphics == nullptr || Alpha <= 0.0f)
		return;

	// Three nested rounded quads are enough for a soft, low-cost shadow. The
	// outer layers are larger and fainter; no per-frame texture allocation.
	for(int i = 3; i >= 1; --i)
	{
		CUIRect Shadow = Rect;
		const float Spread = (float)i * 2.0f;
		Shadow.x -= Spread;
		Shadow.y -= Spread;
		Shadow.w += Spread * 2.0f;
		Shadow.h += Spread * 2.0f;
		const float LayerAlpha = Alpha * (0.18f / (float)i);
		Shadow.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, LayerAlpha), IGraphics::CORNER_ALL, Rounding + Spread);
	}
}

void UiAnimDraw::DrawCheckMark(IGraphics *pGraphics, const CUIRect &Rect, float Progress, ColorRGBA Color)
{
	if(pGraphics == nullptr || Progress <= 0.0f)
		return;

	// A tiny polyline along the check path, clipped by progress. Text is never
	// scaled; only this vector mark is drawn progressively.
	constexpr int Segments = 10;
	const float P = std::clamp(Progress, 0.0f, 1.0f);
	const vec2 Start(Rect.x + Rect.w * 0.22f, Rect.y + Rect.h * 0.54f);
	const vec2 Middle(Rect.x + Rect.w * 0.42f, Rect.y + Rect.h * 0.74f);
	const vec2 End(Rect.x + Rect.w * 0.80f, Rect.y + Rect.h * 0.28f);

	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->SetColor(Color);
	for(int i = 0; i < Segments; ++i)
	{
		const float T0 = (float)i / (float)Segments;
		const float T1 = (float)(i + 1) / (float)Segments;
		if(T0 >= P)
			break;
		const float ClampedT1 = std::min(T1, P);
		auto Point = [&](float T) {
			const float MidT = 0.56f;
			const vec2 A = T <= MidT ? Start : Middle;
			const vec2 B = T <= MidT ? Middle : End;
			const float Local = T <= MidT ? T / MidT : (T - MidT) / (1.0f - MidT);
			return A + (B - A) * Local;
		};
		const vec2 A = Point(T0);
		const vec2 B = Point(ClampedT1);
		const float Thickness = std::max(1.0f, Rect.h * 0.09f);
		const vec2 Normal = normalize(vec2(B.y - A.y, A.x - B.x)) * Thickness;
		IGraphics::CFreeformItem Segment(A - Normal, B - Normal, A + Normal, B + Normal);
		pGraphics->QuadsDrawFreeform(&Segment, 1);
	}
	pGraphics->QuadsEnd();
}
