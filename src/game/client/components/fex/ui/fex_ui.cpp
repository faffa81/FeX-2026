// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "fex_ui.h"

#include <base/color.h>
#include <base/math.h>
#include <base/time.h>

#include <engine/shared/config.h>

#include <game/client/ui_anim.h>

#include "fex_color.h"

#include <algorithm>
#include <cmath>

namespace
{
	const CFeXInputColorFunction s_FeXInputColor;
} // namespace

bool SFeXRect::Intersects(const SFeXRect &Other) const
{
	return x < Other.Right() && Right() > Other.x && y < Other.Bottom() && Bottom() > Other.y;
}

SFeXRect SFeXRect::Intersection(const SFeXRect &Other) const
{
	const float X = std::max(x, Other.x);
	const float Y = std::max(y, Other.y);
	const float R = std::min(Right(), Other.Right());
	const float B = std::min(Bottom(), Other.Bottom());
	return SFeXRect(X, Y, std::max(0.0f, R - X), std::max(0.0f, B - Y));
}

SFeXRect SFeXRect::Shrunk(float Horizontal, float Vertical) const
{
	return SFeXRect(x + Horizontal, y + Vertical, std::max(0.0f, w - 2.0f * Horizontal), std::max(0.0f, h - 2.0f * Vertical));
}

SFeXRect SFeXRect::Centered(float W, float H) const
{
	return SFeXRect(x + (w - W) * 0.5f, y + (h - H) * 0.5f, W, H);
}

SFeXRect SFeXRect::TakeTop(float Amount)
{
	Amount = std::clamp(Amount, 0.0f, std::max(0.0f, h));
	const SFeXRect Slice(x, y, w, Amount);
	y += Amount;
	h -= Amount;
	return Slice;
}

SFeXRect SFeXRect::TakeBottom(float Amount)
{
	Amount = std::clamp(Amount, 0.0f, std::max(0.0f, h));
	h -= Amount;
	return SFeXRect(x, y + h, w, Amount);
}

SFeXRect SFeXRect::TakeLeft(float Amount)
{
	Amount = std::clamp(Amount, 0.0f, std::max(0.0f, w));
	const SFeXRect Slice(x, y, Amount, h);
	x += Amount;
	w -= Amount;
	return Slice;
}

SFeXRect SFeXRect::TakeRight(float Amount)
{
	Amount = std::clamp(Amount, 0.0f, std::max(0.0f, w));
	w -= Amount;
	return SFeXRect(x + w, y, Amount, h);
}

void CFeXUi::Fill(const SFeXRect &Rect, ColorRGBA Color, float Rounding, int Corners)
{
	if(!Rect.Valid() || Color.a <= 0.0f)
		return;
	CUIRect Native = Rect;
	Native.Draw(Color, Corners, Rounding);
}

void CFeXUi::Glass(const SFeXRect &Rect, float Rounding, EUiGlassSurface Surface, int ThemeOverride, float Opacity)
{
	if(!Rect.Valid())
		return;
	CUIRect Native = Rect;
	m_pUi->RenderFeXGlass(Native, Rounding, Surface, false, ThemeOverride, Opacity);
}

void CFeXUi::Text(const SFeXRect &Rect, const char *pText, const SFeXText &Style)
{
	if(!Rect.Valid() || pText == nullptr || pText[0] == '\0')
		return;
	SLabelProperties Props;
	Props.SetColor(Style.Color);
	Props.m_GlassStyle = Style.Glass;
	Props.m_GlassStrength = Style.GlassStrength;
	if(Style.MaxWidth > 0.0f)
	{
		Props.m_MaxWidth = Style.MaxWidth;
		Props.m_EnableWidthCheck = false;
		Props.m_EllipsisAtEnd = Style.Ellipsis;
	}
	CUIRect Native = Rect;
	m_pUi->DoLabel(&Native, pText, Style.Size, Style.Align, Props);
}

void CFeXUi::Text(const SFeXRect &Rect, const char *pText, float Size, int Align, ColorRGBA Color)
{
	SFeXText Style;
	Style.Size = Size;
	Style.Align = Align;
	Style.Color = Color;
	Text(Rect, pText, Style);
}

void CFeXUi::GlassText(const SFeXRect &Rect, const char *pText, float Size, int Align, ColorRGBA Color, ETextGlassStyle GlassStyle, float Strength)
{
	SFeXText Style;
	Style.Size = Size;
	Style.Align = Align;
	Style.Color = Color;
	Style.Glass = GlassStyle;
	Style.GlassStrength = Strength;
	Text(Rect, pText, Style);
}

void CFeXUi::Icon(const SFeXRect &Rect, const char *pIcon, float Size, ColorRGBA Color)
{
	if(!Rect.Valid() || pIcon == nullptr)
		return;
	CUIRect Native = Rect;
	m_pUi->RenderFeXFontIcon(Native, pIcon, Size, Color);
}

void CFeXUi::Toggle(const SFeXRect &Track, float Selected, float Hover, float Alpha)
{
	if(!Track.Valid())
		return;
	CUIRect Native = Track;
	m_pUi->RenderFeXToggle(Native, Selected, Hover, Alpha);
}

void CFeXUi::Clip(const SFeXRect &Rect)
{
	CUIRect Native = Rect;
	m_pUi->ClipEnable(&Native);
}

void CFeXUi::Unclip()
{
	m_pUi->ClipDisable();
}

bool CFeXUi::Button(const void *pId, const SFeXRect &Rect, unsigned Flags)
{
	if(!Rect.Valid())
		return false;
	CUIRect Native = Rect;
	return m_pUi->DoButtonLogic(pId, 0, &Native, Flags) != 0;
}

bool CFeXUi::MouseInside(const SFeXRect &Rect) const
{
	return Rect.Inside(m_pUi->MousePos());
}

bool CFeXUi::MouseHovered(const SFeXRect &Rect) const
{
	CUIRect Native = Rect;
	return m_pUi->MouseHovered(&Native);
}

bool CFeXUi::EditBox(CLineInput *pLineInput, const SFeXRect &Rect, float FontSize, bool HotkeyEnabled)
{
	if(!Rect.Valid())
		return false;
	CUIRect Native = Rect;
	return m_pUi->DoEditBox_Search(pLineInput, &Native, FontSize, HotkeyEnabled, &s_FeXInputColor);
}

SFeXRect CFeXUi::BeginScroll(const SFeXRect &Area, float ScrollUnit)
{
	// Room for the content cursor to grow past the viewport. Rows are laid out
	// one after another, so a cursor clamped to the visible height would squash
	// every row that does not fit: the list would report no overflow, the rail
	// could never move and every card after the first would be cut off.
	constexpr float CONTENT_LAYOUT_HEIGHT = 2000.0f;

	CUIRect Native = Area;
	CScrollRegionParams Params;
	Params.m_ScrollUnit = ScrollUnit;
	// The column keeps its width whether or not the rail is visible, so a list
	// does not jump sideways the moment it grows long enough to scroll. The rail
	// itself only appears when there is something to scroll, so a short list
	// never shows a scrollbar that cannot move.
	Params.m_ReserveScrollbarSpace = true;
	Params.m_ScrollbarThickness = 13.0f;
	Params.m_ScrollbarMargin = 5.0f;
	Params.m_SliderMinSize = 9.0f;
	Params.m_ScrollbarBgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
	Params.m_RailBgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
	// The FeX track is a hairline with a white dot as the handle, and it reads
	// the wheel and the pointer itself instead of the scroll hotkey hand-off.
	Params.m_DirectInput = true;
	// Lit at the top and fading down to the handle; the part below the handle is
	// drawn unlit.
	Params.m_RailColorTop = ColorRGBA(0.95f, 0.16f, 0.22f, 0.95f);
	Params.m_RailColorBottom = ColorRGBA(0.55f, 0.06f, 0.12f, 0.55f);
	Params.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f);
	Params.m_SliderColorHover = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
	Params.m_SliderColorGrabbed = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
	m_Scroll.Begin(&Native, &Params);
	SFeXRect Content(Native);
	Content.h = std::max(Content.h, CONTENT_LAYOUT_HEIGHT);
	return Content;
}

bool CFeXUi::AddScrollItem(const SFeXRect &Rect)
{
	CUIRect Native = Rect;
	return m_Scroll.AddRect(Native);
}

void CFeXUi::EndScroll()
{
	m_Scroll.End();
}

namespace
{
	void CursorRing(IGraphics *pGraphics, const vec2 &Pos, float Outer, float Inner, const ColorRGBA &Color)
	{
		if(Color.a <= 0.0f || Outer <= Inner)
			return;
		pGraphics->TextureClear();
		pGraphics->QuadsBegin();
		pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);
		constexpr int Segments = 48;
		constexpr float TwoPi = 6.28318530718f;
		for(int i = 0; i < Segments; i++)
		{
			const float A0 = (float)i / (float)Segments * TwoPi;
			const float A1 = (float)(i + 1) / (float)Segments * TwoPi;
			const IGraphics::CFreeformItem Segment(
				Pos.x + std::cos(A0) * Outer, Pos.y + std::sin(A0) * Outer,
				Pos.x + std::cos(A1) * Outer, Pos.y + std::sin(A1) * Outer,
				Pos.x + std::cos(A0) * Inner, Pos.y + std::sin(A0) * Inner,
				Pos.x + std::cos(A1) * Inner, Pos.y + std::sin(A1) * Inner);
			pGraphics->QuadsDrawFreeform(&Segment, 1);
		}
		pGraphics->QuadsEnd();
	}

	SFeXColor CursorColor(unsigned Packed, bool Rainbow, int Alpha)
	{
		SFeXColor Color;
		Color.m_Base = FeXUnpackColor(Packed);
		Color.m_Rainbow = Rainbow;
		Color.m_RainbowSpeed = g_Config.m_FexCursorRainbowSpeed / 100.0f * 0.30f;
		Color.m_Opacity = std::clamp(Alpha / 100.0f, 0.0f, 1.0f);
		return Color;
	}
} // namespace

void FeXDrawCursor(CUi *pUi)
{
	if(pUi == nullptr || g_Config.m_FexCursor == 0)
		return;

	IGraphics *pGraphics = pUi->Graphics();
	const vec2 Pos = pUi->MousePos();
	const float Size = std::clamp((float)g_Config.m_FexCursorSize, 8.0f, 64.0f);
	// A frozen clock stops the rainbow cycle when the player turns motion off.
	const bool Motion = CAnimations::Enabled() && !CAnimations::Off() && !CAnimations::ReducedMotion();
	const float Time = Motion ? (float)((double)time_get() / (double)time_freq()) : 0.0f;

	if(g_Config.m_FexCursor == 1)
	{
		// The original FeX cursor: a crisp ring and a dot.
		const ColorRGBA Color = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_FexCursorColor, true));
		const float Outer = Size * 0.5f;
		const float Thickness = std::max(1.5f, Size * 0.085f);
		CursorRing(pGraphics, Pos, Outer, std::max(1.0f, Outer - Thickness), Color);

		const float DotSize = std::max(2.0f, Size * 0.22f);
		CUIRect Dot = {Pos.x - DotSize * 0.5f, Pos.y - DotSize * 0.5f, DotSize, DotSize};
		Dot.Draw(Color, IGraphics::CORNER_ALL, DotSize * 0.5f);
		return;
	}

	// Halo preset: a soft outer ring with a lit inner dot. Each part has its own
	// colour, opacity and rainbow switch, resolved by the shared FeX colour.
	const SFeXColor OuterStyle = CursorColor(g_Config.m_FexCursorOuterColor, g_Config.m_FexCursorOuterRainbow != 0, g_Config.m_FexCursorOuterAlpha);
	const SFeXColor InnerStyle = CursorColor(g_Config.m_FexCursorInnerColor, g_Config.m_FexCursorInnerRainbow != 0, g_Config.m_FexCursorInnerAlpha);
	const ColorRGBA OuterColor = OuterStyle.Resolve(Time);
	const ColorRGBA InnerColor = InnerStyle.Resolve(Time, 0.12f);
	const float Glow = std::clamp(g_Config.m_FexCursorGlow / 100.0f, 0.0f, 1.0f);

	const float Radius = Size * 0.5f;
	const float RingThickness = std::max(1.2f, Size * 0.065f);

	// Blurred halo around the ring. A handful of thin rings is cheaper than a
	// blur pass and reads the same at cursor size.
	if(Glow > 0.01f)
	{
		constexpr int HaloLayers = 7;
		for(int i = HaloLayers; i >= 1; i--)
		{
			const float Spread = (float)i * (1.3f + Size * 0.035f);
			const float Alpha = OuterColor.a * Glow * 0.055f * (1.0f - (float)i / (HaloLayers + 1));
			CursorRing(pGraphics, Pos, Radius + Spread, Radius + Spread - 2.2f, ColorRGBA(OuterColor.r, OuterColor.g, OuterColor.b, Alpha));
		}
	}

	CursorRing(pGraphics, Pos, Radius + RingThickness * 0.5f, Radius - RingThickness * 0.5f, OuterColor);
	// A faint inner ring gives the halo its glass-like depth.
	CursorRing(pGraphics, Pos, Radius * 0.64f + 0.5f, Radius * 0.64f - 0.5f, ColorRGBA(OuterColor.r, OuterColor.g, OuterColor.b, OuterColor.a * 0.30f));

	const float DotSize = std::max(2.5f, Size * 0.20f);
	if(Glow > 0.01f)
	{
		constexpr int DotLayers = 5;
		for(int i = DotLayers; i >= 1; i--)
		{
			const float LayerSize = DotSize + (float)i * (1.2f + Size * 0.022f);
			const float Alpha = InnerColor.a * Glow * 0.10f * (1.0f - (float)i / (DotLayers + 1));
			CUIRect Layer = {Pos.x - LayerSize * 0.5f, Pos.y - LayerSize * 0.5f, LayerSize, LayerSize};
			Layer.Draw(ColorRGBA(InnerColor.r, InnerColor.g, InnerColor.b, Alpha), IGraphics::CORNER_ALL, LayerSize * 0.5f);
		}
	}
	CUIRect Dot = {Pos.x - DotSize * 0.5f, Pos.y - DotSize * 0.5f, DotSize, DotSize};
	Dot.Draw(InnerColor, IGraphics::CORNER_ALL, DotSize * 0.5f);
}
