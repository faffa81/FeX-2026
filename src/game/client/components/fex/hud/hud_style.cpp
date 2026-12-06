// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "hud_style.h"

#include <base/math.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
	constexpr int CORNER_STEPS = 6;

	struct SPoint
	{
		float x;
		float y;
	};

	SPoint Rotated(const SPoint &Point, const SPoint &Pivot, float Rotation)
	{
		const float C = std::cos(Rotation);
		const float S = std::sin(Rotation);
		const float X = Point.x - Pivot.x;
		const float Y = Point.y - Pivot.y;
		return SPoint{Pivot.x + X * C - Y * S, Pivot.y + X * S + Y * C};
	}

	void PushArc(std::vector<SPoint> &vPoints, float CX, float CY, float Radius, float From, float To, int Steps)
	{
		if(Radius <= 0.25f)
		{
			// A squared corner still contributes the same number of points as a
			// rounded one, so the inner and outer outlines always pair up.
			for(int i = 0; i <= Steps; i++)
				vPoints.push_back(SPoint{CX, CY});
			return;
		}
		for(int i = 0; i <= Steps; i++)
		{
			const float T = (float)i / (float)Steps;
			const float Angle = mix(From, To, T);
			vPoints.push_back(SPoint{CX + std::cos(Angle) * Radius, CY + std::sin(Angle) * Radius});
		}
	}

	void BuildPerimeter(std::vector<SPoint> &vPoints, const CUIRect &Rect, const float aRadii[4], float Rotation)
	{
		vPoints.clear();
		vPoints.reserve(CORNER_STEPS * 4 + 4);
		const float Max = std::min(Rect.w, Rect.h) * 0.5f;
		const float TL = std::clamp(aRadii[0], 0.0f, Max);
		const float TR = std::clamp(aRadii[1], 0.0f, Max);
		const float BR = std::clamp(aRadii[2], 0.0f, Max);
		const float BL = std::clamp(aRadii[3], 0.0f, Max);
		const float Pi = 3.14159265359f;

		PushArc(vPoints, Rect.x + TL, Rect.y + TL, TL, Pi, Pi * 1.5f, CORNER_STEPS);
		PushArc(vPoints, Rect.x + Rect.w - TR, Rect.y + TR, TR, Pi * 1.5f, Pi * 2.0f, CORNER_STEPS);
		PushArc(vPoints, Rect.x + Rect.w - BR, Rect.y + Rect.h - BR, BR, 0.0f, Pi * 0.5f, CORNER_STEPS);
		PushArc(vPoints, Rect.x + BL, Rect.y + Rect.h - BL, BL, Pi * 0.5f, Pi, CORNER_STEPS);

		if(Rotation != 0.0f)
		{
			const SPoint Pivot{Rect.Center().x, Rect.Center().y};
			for(SPoint &Point : vPoints)
				Point = Rotated(Point, Pivot, Rotation);
		}
	}

	void FillFan(IGraphics *pGraphics, const std::vector<SPoint> &vPoints, const CUIRect &Rect, ColorRGBA Color, float Rotation)
	{
		if(vPoints.size() < 3)
			return;
		SPoint Center{Rect.Center().x, Rect.Center().y};
		if(Rotation != 0.0f)
			Center = Rotated(Center, SPoint{Rect.Center().x, Rect.Center().y}, 0.0f);

		pGraphics->TextureClear();
		pGraphics->QuadsBegin();
		pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);
		for(size_t i = 0; i < vPoints.size(); i++)
		{
			const SPoint &A = vPoints[i];
			const SPoint &B = vPoints[(i + 1) % vPoints.size()];
			const IGraphics::CFreeformItem Item(Center.x, Center.y, A.x, A.y, B.x, B.y, B.x, B.y);
			pGraphics->QuadsDrawFreeform(&Item, 1);
		}
		pGraphics->QuadsEnd();
	}

	std::vector<SPoint> s_vOuter;
	std::vector<SPoint> s_vInner;

	float SmoothStep(float T)
	{
		return T * T * (3.0f - 2.0f * T);
	}
} // namespace

void FeXHudStyle::RoundedRect(IGraphics *pGraphics, const CUIRect &Rect, const float aRadii[4], ColorRGBA Color, float Rotation)
{
	if(pGraphics == nullptr || Rect.w <= 0.0f || Rect.h <= 0.0f || Color.a <= 0.0f)
		return;
	BuildPerimeter(s_vOuter, Rect, aRadii, Rotation);
	FillFan(pGraphics, s_vOuter, Rect, Color, Rotation);
}

void FeXHudStyle::RoundedOutline(IGraphics *pGraphics, const CUIRect &Rect, const float aRadii[4], ColorRGBA Color, float Thickness, float Rotation)
{
	if(pGraphics == nullptr || Rect.w <= 0.0f || Rect.h <= 0.0f || Color.a <= 0.0f || Thickness <= 0.0f)
		return;

	float aInner[4];
	for(int i = 0; i < 4; i++)
		aInner[i] = std::max(0.0f, aRadii[i] - Thickness);
	CUIRect Inner = Rect;
	Inner.x += Thickness;
	Inner.y += Thickness;
	Inner.w = std::max(0.0f, Inner.w - Thickness * 2.0f);
	Inner.h = std::max(0.0f, Inner.h - Thickness * 2.0f);

	BuildPerimeter(s_vOuter, Rect, aRadii, Rotation);
	BuildPerimeter(s_vInner, Inner, aInner, Rotation);

	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);
	const size_t Count = std::min(s_vOuter.size(), s_vInner.size());
	for(size_t i = 0; i < Count; i++)
	{
		const SPoint &OutA = s_vOuter[i];
		const SPoint &OutB = s_vOuter[(i + 1) % Count];
		const SPoint &InA = s_vInner[i];
		const SPoint &InB = s_vInner[(i + 1) % Count];
		const IGraphics::CFreeformItem Item(OutA.x, OutA.y, OutB.x, OutB.y, InB.x, InB.y, InA.x, InA.y);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	}
	pGraphics->QuadsEnd();
}

void FeXHudStyle::VerticalBridge(IGraphics *pGraphics, const CUIRect &Upper, const CUIRect &Lower, ColorRGBA Color)
{
	if(pGraphics == nullptr || Color.a <= 0.0f)
		return;
	const float Top = Upper.y + Upper.h;
	const float Bottom = Lower.y;
	if(Bottom <= Top - 0.01f)
		return;

	constexpr int Slices = 12;
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);

	auto WidthAt = [&](float T, float &CenterX, float &HalfWidth) {
		const float Eased = SmoothStep(std::clamp(T, 0.0f, 1.0f));
		HalfWidth = mix(Upper.w, Lower.w, Eased) * 0.5f;
		CenterX = mix(Upper.Center().x, Lower.Center().x, Eased);
	};

	for(int i = 0; i < Slices; i++)
	{
		const float T0 = (float)i / (float)Slices;
		const float T1 = (float)(i + 1) / (float)Slices;
		float C0, W0, C1, W1;
		WidthAt(T0, C0, W0);
		WidthAt(T1, C1, W1);
		const float Y0 = mix(Top, Bottom, T0);
		const float Y1 = mix(Top, Bottom, T1);
		const IGraphics::CFreeformItem Item(C0 - W0, Y0, C0 + W0, Y0, C1 + W1, Y1, C1 - W1, Y1);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	}
	pGraphics->QuadsEnd();
}

void FeXHudStyle::HorizontalBridge(IGraphics *pGraphics, const CUIRect &Left, const CUIRect &Right, ColorRGBA Color)
{
	if(pGraphics == nullptr || Color.a <= 0.0f)
		return;
	const float Start = Left.x + Left.w;
	const float End = Right.x;
	if(End <= Start - 0.01f)
		return;

	constexpr int Slices = 12;
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);

	auto HeightAt = [&](float T, float &CenterY, float &HalfHeight) {
		const float Eased = SmoothStep(std::clamp(T, 0.0f, 1.0f));
		HalfHeight = mix(Left.h, Right.h, Eased) * 0.5f;
		CenterY = mix(Left.Center().y, Right.Center().y, Eased);
	};

	for(int i = 0; i < Slices; i++)
	{
		const float T0 = (float)i / (float)Slices;
		const float T1 = (float)(i + 1) / (float)Slices;
		float C0, H0, C1, H1;
		HeightAt(T0, C0, H0);
		HeightAt(T1, C1, H1);
		const float X0 = mix(Start, End, T0);
		const float X1 = mix(Start, End, T1);
		const IGraphics::CFreeformItem Item(X0, C0 - H0, X0, C0 + H0, X1, C1 + H1, X1, C1 - H1);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	}
	pGraphics->QuadsEnd();
}

void FeXHudStyle::Sheen(IGraphics *pGraphics, const CUIRect &Rect, float Rounding, ColorRGBA Color, float HeightRatio)
{
	if(Rect.h <= 1.0f)
		return;
	CUIRect Top = Rect;
	Top.h *= HeightRatio;
	float aRadii[4] = {Rounding, Rounding, 0.0f, 0.0f};
	RoundedRect(pGraphics, Top, aRadii, Color);
}
