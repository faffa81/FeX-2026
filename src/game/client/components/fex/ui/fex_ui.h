/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_UI_FEX_UI_H
#define GAME_CLIENT_COMPONENTS_FEX_UI_FEX_UI_H

#include <base/types.h>

#include <engine/graphics.h>
#include <engine/textrender.h>

#include <game/client/ui.h>
#include <game/client/ui_scrollregion.h>

/**
 * FeX's own UI rectangle.
 *
 * Layout helpers mutate the receiver and return the part that was taken, so a
 * panel can be sliced into rows and columns without temporary variables:
 *
 *     SFeXRect Body = Panel.TakeTop(HEADER_HEIGHT);
 *     SFeXRect Rail = Body.TakeLeft(RAIL_WIDTH);
 *
 * It only exists for FeX surfaces; the shared DDNet menus keep using CUIRect.
 */
struct SFeXRect
{
	float x = 0.0f;
	float y = 0.0f;
	float w = 0.0f;
	float h = 0.0f;

	SFeXRect() = default;
	SFeXRect(float X, float Y, float W, float H) :
		x(X), y(Y), w(W), h(H) {}
	explicit SFeXRect(const CUIRect &Rect) :
		x(Rect.x), y(Rect.y), w(Rect.w), h(Rect.h) {}

	float Right() const { return x + w; }
	float Bottom() const { return y + h; }
	bool Valid() const { return w > 0.0f && h > 0.0f; }
	bool Inside(float X, float Y) const { return X >= x && X < x + w && Y >= y && Y < y + h; }
	bool Inside(const vec2 &Pos) const { return Inside(Pos.x, Pos.y); }
	bool Intersects(const SFeXRect &Other) const;
	SFeXRect Intersection(const SFeXRect &Other) const;

	SFeXRect Shrunk(float Amount) const { return Shrunk(Amount, Amount); }
	SFeXRect Shrunk(float Horizontal, float Vertical) const;
	SFeXRect Centered(float W, float H) const;
	SFeXRect Offset(float X, float Y) const { return SFeXRect(x + X, y + Y, w, h); }

	/** Removes a slice from this rect and returns it. */
	SFeXRect TakeTop(float Amount);
	SFeXRect TakeBottom(float Amount);
	SFeXRect TakeLeft(float Amount);
	SFeXRect TakeRight(float Amount);

	operator CUIRect() const { return CUIRect{x, y, w, h}; }
};

/** One text draw: size, alignment, colour, optional clipping and glass. */
struct SFeXText
{
	ColorRGBA Color = ColorRGBA(1.0f, 1.0f, 1.0f, 1.0f);
	float Size = 9.0f;
	int Align = TEXTALIGN_ML;
	float MaxWidth = -1.0f;
	bool Ellipsis = false;
	ETextGlassStyle Glass = ETextGlassStyle::NONE;
	float GlassStrength = 1.0f;
};

/**
 * Small immediate-mode UI layer for FeX surfaces.
 *
 * It owns the layout, input and scroll code the ClickGUI needs, so FeX screens
 * do not have to know about CUIRect, CScrollRegion or the menu widget helpers.
 * Drawing is bridged to the existing FeX glass, icon, toggle and label
 * primitives, which are shared with the rest of the client on purpose.
 */
class CFeXUi
{
public:
	explicit CFeXUi(CUi *pUi = nullptr) :
		m_pUi(pUi) {}

	void SetBase(CUi *pUi) { m_pUi = pUi; }
	CUi *Base() const { return m_pUi; }
	IGraphics *Graphics() const { return m_pUi->Graphics(); }

	// ------------------------------------------------------------- drawing
	void Fill(const SFeXRect &Rect, ColorRGBA Color, float Rounding = 0.0f, int Corners = IGraphics::CORNER_ALL);
	void Glass(const SFeXRect &Rect, float Rounding, EUiGlassSurface Surface, int ThemeOverride = -1, float Opacity = 1.0f);
	void Text(const SFeXRect &Rect, const char *pText, const SFeXText &Style);
	void Text(const SFeXRect &Rect, const char *pText, float Size, int Align, ColorRGBA Color);
	void GlassText(const SFeXRect &Rect, const char *pText, float Size, int Align, ColorRGBA Color, ETextGlassStyle Glass, float Strength = 1.0f);
	void Icon(const SFeXRect &Rect, const char *pIcon, float Size, ColorRGBA Color);
	/** Shared pill switch, inset and clamped by the FeX toggle geometry. */
	void Toggle(const SFeXRect &Track, float Selected, float Hover, float Alpha = 1.0f);
	void Clip(const SFeXRect &Rect);
	void Unclip();

	// --------------------------------------------------------------- input
	bool Button(const void *pId, const SFeXRect &Rect, unsigned Flags = BUTTONFLAG_LEFT);
	bool MouseInside(const SFeXRect &Rect) const;
	bool MouseHovered(const SFeXRect &Rect) const;
	float MouseX() const { return m_pUi->MouseX(); }
	float MouseY() const { return m_pUi->MouseY(); }
	vec2 MousePos() const { return m_pUi->MousePos(); }
	bool MouseButton(int Index) const { return m_pUi->MouseButton(Index); }
	bool MouseClicked(int Index) const { return m_pUi->MouseButtonClicked(Index); }
	const void *HotItem() const { return m_pUi->HotItem(); }
	bool EditBox(CLineInput *pLineInput, const SFeXRect &Rect, float FontSize, bool HotkeyEnabled = false);

	// -------------------------------------------------------------- scroll
	/** Clips to Area and returns the content cursor, shifted by the scroll. */
	SFeXRect BeginScroll(const SFeXRect &Area, float ScrollUnit = 44.0f);
	/** Declares one row; false when it is fully outside the viewport. */
	bool AddScrollItem(const SFeXRect &Rect);
	void EndScroll();
	void ResetScroll() { m_Scroll.Reset(); }

private:
	CUi *m_pUi;
	CScrollRegion m_Scroll;
};

/** Draws the cursor selected by fex_cursor at the UI mouse position. */
void FeXDrawCursor(CUi *pUi);

#endif
