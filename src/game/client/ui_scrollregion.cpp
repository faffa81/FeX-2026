/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#include "ui_scrollregion.h"

#include <base/vmath.h>

#include <engine/client.h>
#include <engine/graphics.h>
#include <engine/input.h>
#include <engine/keys.h>
#include <engine/shared/config.h>

CScrollRegion::CScrollRegion()
{
	Reset();
}

void CScrollRegion::Reset()
{
	m_ScrollPos = 0.0f;
	m_ContentSize = 0.0f;
	m_RequestScrollPos = -1.0f;
	m_ScrollDirection = SCROLLRELATIVE_NONE;
	m_ScrollSpeedMultiplier = 1.0f;

	m_AnimTimeMax = 0.0f;
	m_AnimTime = 0.0f;
	m_AnimInitScrollPos = 0.0f;
	m_AnimTargetScrollPos = 0.0f;

	m_ContentAreaRect = m_RailRect = m_ScrollbarRect = m_LastAddedRect = CUIRect{0.0f, 0.0f, 0.0f, 0.0f};
	m_SliderGrabPos = 0.0f;
	m_RenderScrollPos = 0.0f;
	m_Dragging = false;
	m_ContentScrollOffset = 0.0f;
	m_Params = CScrollRegionParams();
}

void CScrollRegion::Begin(CUIRect *pClipRect, const CScrollRegionParams *pParams)
{
	if(pParams)
		m_Params = *pParams;
	m_ContentAreaRect = *pClipRect;

	CUIRect ScrollbarBg = SplitContentArea();
	DrawBackground(ScrollbarBg);

	// The offset the content is laid out with is derived here from the stored
	// position, so it always matches the position the rail shows. Clamping it
	// first settles a list that got shorter (a category switch, a resize, a
	// search) instead of leaving the content scrolled past its end.
	m_ScrollPos = std::clamp(m_ScrollPos, 0.0f, std::max(0.0f, MaxScroll()));
	m_ContentScrollOffset = ContentOverflows() ? -m_ScrollPos : 0.0f;
	m_ContentSize = 0.0f;

	Ui()->ClipEnable(&m_ContentAreaRect);
	*pClipRect = m_ContentAreaRect;
	if(m_Params.m_ScrollHorizontal)
		pClipRect->x += m_ContentScrollOffset;
	else
		pClipRect->y += m_ContentScrollOffset;
}

void CScrollRegion::End()
{
	Ui()->ClipDisable();

	// Only drive the scrollbar when there is something to scroll, or when the
	// caller asked for the rail to stay visible on short lists.
	if(!ContentOverflows() && !m_Params.m_ForceShowScrollbar)
		return;

	if(!m_Params.m_DirectInput)
		DoScrollInput();
	UpdateHotScrollRegion();
	AdvanceAnimation();
	DoSlider();
}

bool CScrollRegion::AddRect(const CUIRect &Rect, bool ShouldScrollHere)
{
	m_LastAddedRect = Rect;
	if(m_Params.m_ScrollHorizontal)
		m_ContentSize = std::max(std::ceil(Rect.x + Rect.w - (m_ContentAreaRect.x + m_ContentScrollOffset)), m_ContentSize);
	else
		m_ContentSize = std::max(std::ceil(Rect.y + Rect.h - (m_ContentAreaRect.y + m_ContentScrollOffset)), m_ContentSize);
	if(ShouldScrollHere)
		ScrollHere();
	return !RectClipped(Rect);
}

void CScrollRegion::ScrollHere(EScrollOption Option)
{
	const float LastAddedPos = m_Params.m_ScrollHorizontal ? m_LastAddedRect.x : m_LastAddedRect.y;
	const float LastAddedSize = m_Params.m_ScrollHorizontal ? m_LastAddedRect.w : m_LastAddedRect.h;
	const float MinHeight = std::min(ContentAreaSize(), LastAddedSize);
	const float TopScroll = LastAddedPos - (ContentAreaPos() + m_ContentScrollOffset);

	switch(Option)
	{
	case SCROLLHERE_TOP:
		m_RequestScrollPos = TopScroll;
		break;

	case SCROLLHERE_BOTTOM:
		m_RequestScrollPos = TopScroll - (ContentAreaSize() - MinHeight);
		break;

	case SCROLLHERE_KEEP_IN_VIEW:
	default:
		const float DeltaPos = LastAddedPos - ContentAreaPos();
		if(DeltaPos < 0)
			m_RequestScrollPos = TopScroll;
		else if(DeltaPos > (ContentAreaSize() - MinHeight))
			m_RequestScrollPos = TopScroll - (ContentAreaSize() - MinHeight);
		break;
	}
}

void CScrollRegion::ScrollRelative(EScrollRelative Direction, float SpeedMultiplier)
{
	m_ScrollDirection = Direction;
	m_ScrollSpeedMultiplier = SpeedMultiplier;
}

void CScrollRegion::ScrollRelativeDirect(vec2 ScrollAmount)
{
	if(m_Params.m_ScrollHorizontal)
		m_RequestScrollPos = std::clamp(m_ScrollPos + ScrollAmount.x, 0.0f, m_ContentSize - ContentAreaSize());
	else
		m_RequestScrollPos = std::clamp(m_ScrollPos + ScrollAmount.y, 0.0f, m_ContentSize - ContentAreaSize());
}

void CScrollRegion::DoEdgeScrolling()
{
	if(!ContentOverflows())
		return;

	const float ScrollBorderSize = 20.0f;
	const float MaxScrollMultiplier = 2.0f;
	const float ScrollSpeedFactor = MaxScrollMultiplier / ScrollBorderSize;
	const float TopScrollPosition = ContentAreaPos() + ScrollBorderSize;
	const float BottomScrollPosition = ContentAreaPos() + ContentAreaSize() - ScrollBorderSize;
	const float MousePos = m_Params.m_ScrollHorizontal ? Ui()->MouseX() : Ui()->MouseY();
	if(MousePos < TopScrollPosition)
		ScrollRelative(SCROLLRELATIVE_UP, std::min(MaxScrollMultiplier, (TopScrollPosition - MousePos) * ScrollSpeedFactor));
	else if(MousePos > BottomScrollPosition)
		ScrollRelative(SCROLLRELATIVE_DOWN, std::min(MaxScrollMultiplier, (MousePos - BottomScrollPosition) * ScrollSpeedFactor));
}

bool CScrollRegion::RectClipped(const CUIRect &Rect) const
{
	return (m_ContentAreaRect.x > (Rect.x + Rect.w) || (m_ContentAreaRect.x + m_ContentAreaRect.w) < Rect.x || m_ContentAreaRect.y > (Rect.y + Rect.h) || (m_ContentAreaRect.y + m_ContentAreaRect.h) < Rect.y);
}

bool CScrollRegion::ContentOverflows() const
{
	return m_Params.m_ScrollHorizontal ? m_ContentSize > m_ContentAreaRect.w : m_ContentSize > m_ContentAreaRect.h;
}

bool CScrollRegion::ScrollbarShown() const
{
	return ContentOverflows() || m_Params.m_ForceShowScrollbar;
}

bool CScrollRegion::Animating() const
{
	return m_AnimTime > 0.0f;
}

bool CScrollRegion::Active() const
{
	return Ui()->ActiveItem() == &m_ScrollPos;
}

float CScrollRegion::ContentAreaPos() const
{
	return m_Params.m_ScrollHorizontal ? m_ContentAreaRect.x : m_ContentAreaRect.y;
}

float CScrollRegion::ContentAreaSize() const
{
	return m_Params.m_ScrollHorizontal ? m_ContentAreaRect.w : m_ContentAreaRect.h;
}

float CScrollRegion::MaxScroll() const
{
	return m_ContentSize - ContentAreaSize();
}

CUIRect CScrollRegion::SplitContentArea()
{
	CUIRect ScrollbarBg;
	// The column can be reserved without showing the rail: a list that does not
	// scroll yet should not jump sideways the moment it does.
	const bool Reserve = ScrollbarShown() || m_Params.m_ReserveScrollbarSpace;
	if(m_Params.m_ScrollHorizontal)
		m_ContentAreaRect.HSplitBottom(m_Params.m_ScrollbarThickness, Reserve ? &m_ContentAreaRect : nullptr, &ScrollbarBg);
	else
		m_ContentAreaRect.VSplitRight(m_Params.m_ScrollbarThickness, Reserve ? &m_ContentAreaRect : nullptr, &ScrollbarBg);
	if(m_Params.m_ScrollbarNoOuterMargin)
	{
		if(m_Params.m_ScrollHorizontal)
		{
			ScrollbarBg.VMargin(m_Params.m_ScrollbarMargin, &m_RailRect);
			m_RailRect.HSplitTop(m_Params.m_ScrollbarMargin, nullptr, &m_RailRect);
		}
		else
		{
			ScrollbarBg.HMargin(m_Params.m_ScrollbarMargin, &m_RailRect);
			m_RailRect.VSplitLeft(m_Params.m_ScrollbarMargin, nullptr, &m_RailRect);
		}
	}
	else
	{
		ScrollbarBg.Margin(m_Params.m_ScrollbarMargin, &m_RailRect);
	}

	m_ScrollbarRect = ScrollbarBg;
	return ScrollbarBg;
}

void CScrollRegion::DrawBackground(const CUIRect &ScrollbarBg)
{
	// only show scrollbar if required
	if(ScrollbarShown())
	{
		if(m_Params.m_ScrollbarBgColor.a > 0.0f)
		{
			int Corners = m_Params.m_ScrollHorizontal ? IGraphics::CORNER_B : IGraphics::CORNER_R;
			ScrollbarBg.Draw(m_Params.m_ScrollbarBgColor, Corners, 4.0f);
		}
		if(m_Params.m_RailBgColor.a > 0.0f)
		{
			float Rounding = m_Params.m_ScrollHorizontal ? m_RailRect.h / 2.0f : m_RailRect.w / 2.0f;
			m_RailRect.Draw(m_Params.m_RailBgColor, IGraphics::CORNER_ALL, Rounding);
		}
	}
	if(m_Params.m_ClipBgColor.a > 0.0f)
	{
		int CornersPartial = m_Params.m_ScrollHorizontal ? IGraphics::CORNER_T : IGraphics::CORNER_L;
		m_ContentAreaRect.Draw(m_Params.m_ClipBgColor, ScrollbarShown() ? CornersPartial : IGraphics::CORNER_ALL, 4.0f);
	}
}

void CScrollRegion::DoScrollInput()
{
	// The hover test is repeated here instead of relying only on the hot
	// region of the previous frame: an overlay that just opened has not
	// registered yet, and a scrollbar that swallows the first wheel ticks
	// reads as broken.
	CUIRect RegionRect = m_ContentAreaRect;
	if(m_Params.m_ScrollHorizontal)
		RegionRect.h += m_Params.m_ScrollbarThickness;
	else
		RegionRect.w += m_Params.m_ScrollbarThickness;
	const bool Hovered = Ui()->Enabled() && Ui()->MouseHovered(&RegionRect);

	if(m_ScrollDirection != SCROLLRELATIVE_NONE || Ui()->HotScrollRegion() == this || Hovered)
	{
		bool ProgrammaticScroll = false;
		if(Ui()->ConsumeHotkey(CUi::HOTKEY_SCROLL_UP))
			m_ScrollDirection = SCROLLRELATIVE_UP;
		else if(Ui()->ConsumeHotkey(CUi::HOTKEY_SCROLL_DOWN))
			m_ScrollDirection = SCROLLRELATIVE_DOWN;
		else
			ProgrammaticScroll = true;

		if(!ProgrammaticScroll)
			m_ScrollSpeedMultiplier = 1.0f;

		// TClient: Hack to allow slider scroll adjustment
		if(Input()->ModifierIsPressed())
			m_ScrollDirection = SCROLLRELATIVE_NONE;

		if(m_ScrollDirection != SCROLLRELATIVE_NONE)
		{
			const bool IsPageScroll = Input()->AltIsPressed();
			const float ScrollUnit = IsPageScroll && !ProgrammaticScroll ? ContentAreaSize() : m_Params.m_ScrollUnit;

			m_AnimTimeMax = g_Config.m_UiSmoothScrollTime / 1000.0f;
			m_AnimTime = m_AnimTimeMax;
			m_AnimInitScrollPos = m_ScrollPos;
			m_AnimTargetScrollPos = (ProgrammaticScroll ? m_ScrollPos : m_AnimTargetScrollPos) + (int)m_ScrollDirection * ScrollUnit * m_ScrollSpeedMultiplier;
			m_ScrollDirection = SCROLLRELATIVE_NONE;
			m_ScrollSpeedMultiplier = 1.0f;
		}
	}
}

void CScrollRegion::UpdateHotScrollRegion()
{
	CUIRect RegionRect = m_ContentAreaRect;
	if(m_Params.m_ScrollHorizontal)
		RegionRect.h += m_Params.m_ScrollbarThickness;
	else
		RegionRect.w += m_Params.m_ScrollbarThickness;

	if(Ui()->Enabled() && Ui()->MouseHovered(&RegionRect))
	{
		Ui()->SetHotScrollRegion(this);
	}
}

void CScrollRegion::AdvanceAnimation()
{
	if(m_RequestScrollPos >= 0.0f)
	{
		m_AnimTargetScrollPos = m_RequestScrollPos;
		m_AnimTime = 0.0f;
		m_RequestScrollPos = -1.0f;
	}

	m_AnimTargetScrollPos = std::clamp(m_AnimTargetScrollPos, 0.0f, MaxScroll());

	if(absolute(m_AnimInitScrollPos - m_AnimTargetScrollPos) < 0.5f)
		m_AnimTime = 0.0f;

	if(m_AnimTime > 0.0f && !Input()->ModifierIsPressed()) // TClient: Hack to allow slider scroll adjustment
	{
		m_AnimTime -= Client()->RenderFrameTime();
		if(m_AnimTime < 0.0f)
		{
			m_AnimTime = 0.0f;
		}
		const float AnimProgress = m_AnimTimeMax > 0.0f ? (1.0f - std::pow(m_AnimTime / m_AnimTimeMax, 3.0f)) : 1.0f; // cubic ease out
		m_ScrollPos = m_AnimInitScrollPos + (m_AnimTargetScrollPos - m_AnimInitScrollPos) * AnimProgress;
	}
	else
	{
		m_ScrollPos = m_AnimTargetScrollPos;
	}
}

void CScrollRegion::DoSlider()
{
	if(m_Params.m_DirectInput)
	{
		DoFeXSlider();
		return;
	}

	const bool Overflows = ContentOverflows();
	const float RailSize = m_Params.m_ScrollHorizontal ? m_RailRect.w : m_RailRect.h;
	// A forced rail on a short list keeps a small grip at the top instead of
	// leaving an empty track, so it still reads as a scrollbar.
	const float SliderSize = Overflows ? std::max(m_Params.m_SliderMinSize, ContentAreaSize() / m_ContentSize * RailSize) : std::min(m_Params.m_SliderMinSize, RailSize);

	CUIRect Slider = m_RailRect;
	float &SliderPos = m_Params.m_ScrollHorizontal ? Slider.x : Slider.y;
	if(m_Params.m_ScrollHorizontal)
		Slider.w = SliderSize;
	else
		Slider.h = SliderSize;

	const float MaxSlider = std::max(0.0f, RailSize - SliderSize);
	const float ScrollFraction = (Overflows && MaxScroll() > 0.0f) ? std::clamp(m_ScrollPos / MaxScroll(), 0.0f, 1.0f) : 0.0f;
	SliderPos += ScrollFraction * MaxSlider;

	const void *pId = &m_ScrollPos;
	const float MousePos = m_Params.m_ScrollHorizontal ? Ui()->MouseX() : Ui()->MouseY();
	const bool WasActive = Ui()->ActiveItem() == pId;
	Ui()->DoButtonLogic(pId, 0, &m_ScrollbarRect, BUTTONFLAG_LEFT);
	if(Ui()->CheckActiveItem(pId))
	{
		if(!WasActive)
		{
			m_SliderGrabPos = Ui()->MouseHovered(&Slider) ? (MousePos - SliderPos) : (SliderSize / 2.0f);
			m_SliderGrabPos = std::clamp(m_SliderGrabPos, 0.0f, SliderSize);
		}
		if(MaxSlider > 0.0f)
		{
			m_ScrollPos += (MousePos - (SliderPos + m_SliderGrabPos)) / MaxSlider * MaxScroll();
			m_AnimTargetScrollPos = m_ScrollPos;
			m_AnimTime = 0.0f;
		}
	}

	// The offset itself is derived in Begin() from the position, so the index
	// page and the FeX bar share one writer for it.
	m_ScrollPos = std::clamp(m_ScrollPos, 0.0f, MaxScroll());

	const float Rounding = m_Params.m_ScrollHorizontal ? Slider.h / 2.0f : Slider.w / 2.0f;
	ColorRGBA SliderColor = m_Params.SliderColor(Ui()->CheckActiveItem(pId), Ui()->HotItem() == pId);
	if(!Overflows)
		SliderColor.a *= 0.35f;
	Slider.Draw(SliderColor, IGraphics::CORNER_ALL, Rounding);
}

void CScrollRegion::DoFeXSlider()
{
	const bool Overflows = ContentOverflows();
	const float Max = std::max(0.0f, MaxScroll());
	const bool Horizontal = m_Params.m_ScrollHorizontal;
	const float RailSize = Horizontal ? m_RailRect.w : m_RailRect.h;
	const float DotSize = m_Params.m_SliderMinSize;
	const float Travel = std::max(0.0f, RailSize - DotSize);
	const float RailStart = Horizontal ? m_RailRect.x : m_RailRect.y;

	// The whole scrollbar column reacts, and the wheel also works while the
	// pointer is anywhere over the list, which is what people expect from a
	// scrollbar that sits at the edge of the content.
	const bool OverBar = Ui()->Enabled() && Ui()->MouseInside(&m_ScrollbarRect);
	const bool OverContent = Ui()->Enabled() && Ui()->MouseInside(&m_ContentAreaRect);

	if(Overflows && Max > 0.0f && (OverBar || OverContent))
	{
		// Engine input instead of the UI hotkey: the ClickGUI is drawn after the
		// menu, so it never reliably receives the scroll hotkey of the frame.
		const bool WheelUp = Input()->KeyPress(KEY_MOUSE_WHEEL_UP);
		const bool WheelDown = Input()->KeyPress(KEY_MOUSE_WHEEL_DOWN);
		if(WheelUp || WheelDown)
		{
			// A widget under the pointer may have taken the wheel first (a slider,
			// for example). In that case the list must not scroll as well.
			if(Ui()->ConsumeHotkey(WheelUp ? CUi::HOTKEY_SCROLL_UP : CUi::HOTKEY_SCROLL_DOWN))
			{
				const float Step = std::max(m_Params.m_ScrollUnit, 1.0f);
				m_AnimTargetScrollPos = std::clamp((m_AnimTime > 0.0f ? m_AnimTargetScrollPos : m_ScrollPos) + (WheelUp ? -Step : Step), 0.0f, Max);
				m_AnimInitScrollPos = m_ScrollPos;
				m_AnimTimeMax = g_Config.m_UiSmoothScrollTime / 1000.0f;
				m_AnimTime = m_AnimTimeMax;
			}
		}
	}

	// Dragging: press anywhere on the column and the dot jumps to it, then
	// follows the pointer until the button is released. The grab is latched, so
	// leaving the thin column while dragging keeps scrolling instead of stopping
	// dead, which is what a scrollbar handle is expected to do.
	if(!Ui()->MouseButton(0))
	{
		m_Dragging = false;
	}
	else if(Overflows && Travel > 0.0f && (m_Dragging || (OverBar && Ui()->MouseButtonClicked(0))))
	{
		const float Mouse = Horizontal ? Ui()->MouseX() : Ui()->MouseY();
		const float Fraction = std::clamp((Mouse - RailStart - DotSize * 0.5f) / Travel, 0.0f, 1.0f);
		m_ScrollPos = Fraction * Max;
		m_AnimTargetScrollPos = m_ScrollPos;
		m_AnimInitScrollPos = m_ScrollPos;
		m_AnimTime = 0.0f;
		m_RenderScrollPos = m_ScrollPos;
		m_Dragging = true;
	}

	m_ScrollPos = std::clamp(m_ScrollPos, 0.0f, Max);

	// The dot eases toward the scroll position, so a wheel tick or a drag reads
	// as a movement instead of a jump.
	const float Dt = std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f);
	if(m_Dragging)
		m_RenderScrollPos = m_ScrollPos;
	else
		m_RenderScrollPos += (m_ScrollPos - m_RenderScrollPos) * std::min(1.0f, Dt * 18.0f);
	if(absolute(m_ScrollPos - m_RenderScrollPos) < 0.05f)
		m_RenderScrollPos = m_ScrollPos;

	const float Fraction = (Overflows && Max > 0.0f) ? std::clamp(m_RenderScrollPos / Max, 0.0f, 1.0f) : 0.0f;
	const float DotPos = RailStart + Fraction * Travel;

	CUIRect Dot;
	Dot.w = DotSize;
	Dot.h = DotSize;
	if(Horizontal)
	{
		Dot.x = DotPos;
		Dot.y = m_RailRect.y + (m_RailRect.h - DotSize) * 0.5f;
	}
	else
	{
		Dot.x = m_RailRect.x + (m_RailRect.w - DotSize) * 0.5f;
		Dot.y = DotPos;
	}

	const float Split = Horizontal ? Dot.x + DotSize * 0.5f : Dot.y + DotSize * 0.5f;
	DrawRail(m_RailRect, Split);

	// A soft halo while hovered or dragged, so the handle reads as interactive.
	if(OverBar || m_Dragging)
	{
		CUIRect Glow = Dot;
		Glow.w += 8.0f;
		Glow.h += 8.0f;
		Glow.x -= 4.0f;
		Glow.y -= 4.0f;
		Glow.Draw(m_Params.m_SliderColor.WithAlpha(0.20f), IGraphics::CORNER_ALL, Glow.w * 0.5f);
	}

	const ColorRGBA DotColor = m_Params.SliderColor(m_Dragging, OverBar || m_Dragging).WithAlpha(Overflows ? 1.0f : 0.45f);
	Dot.Draw(DotColor, IGraphics::CORNER_ALL, DotSize * 0.5f);
}

void CScrollRegion::DrawRail(const CUIRect &Rail, float Split)
{
	IGraphics *pGraphics = Ui()->Graphics();
	if(pGraphics == nullptr)
		return;

	const bool Horizontal = m_Params.m_ScrollHorizontal;
	const float Thickness = Horizontal ? Rail.h : Rail.w;
	const float Start = Horizontal ? Rail.x : Rail.y;
	const float Length = Horizontal ? Rail.w : Rail.h;
	if(Length < 1.0f || Thickness < 0.5f)
		return;

	const float End = Start + Length;
	Split = std::clamp(Split, Start, End);

	const ColorRGBA Top = m_Params.m_RailColorTop;
	const ColorRGBA Bottom = m_Params.m_RailColorBottom;
	if(Top.a <= 0.0f && Bottom.a <= 0.0f)
		return;

	pGraphics->TextureClear();
	pGraphics->QuadsBegin();

	auto DrawBand = [&](float From, float To, const ColorRGBA &Color) {
		if(To - From < 0.05f)
			return;
		pGraphics->SetColor(Color.r, Color.g, Color.b, Color.a);
		CUIRect Band = Rail;
		if(Horizontal)
		{
			Band.x = From;
			Band.w = To - From;
		}
		else
		{
			Band.y = From;
			Band.h = To - From;
		}
		const IGraphics::CFreeformItem Item(Band.x, Band.y, Band.x + Band.w, Band.y, Band.x, Band.y + Band.h, Band.x + Band.w, Band.y + Band.h);
		pGraphics->QuadsDrawFreeform(&Item, 1);
	};

	// The gradient always runs across the whole track, bright at the top and
	// fading down, but only the part above the handle is highlighted. Below the
	// handle it keeps the same shape at a fraction of the alpha, so the track
	// reads as one gradient instead of two different lines.
	constexpr int Slices = 24;
	auto ColorAt = [&](float T) {
		ColorRGBA Color(
			Top.r + (Bottom.r - Top.r) * T,
			Top.g + (Bottom.g - Top.g) * T,
			Top.b + (Bottom.b - Top.b) * T,
			Top.a + (Bottom.a - Top.a) * T);
		return Color;
	};
	auto FadeBelow = [&](const ColorRGBA &Color) {
		ColorRGBA Faded = Color;
		Faded.a *= 0.28f;
		return Faded;
	};

	for(int i = 0; i < Slices; i++)
	{
		const float T0 = (float)i / (float)Slices;
		const float T1 = (float)(i + 1) / (float)Slices;
		const float BandStart = Start + Length * T0;
		const float BandEnd = Start + Length * T1;

		if(BandEnd <= Split)
		{
			DrawBand(BandStart, BandEnd, ColorAt(T1));
		}
		else if(BandStart >= Split)
		{
			DrawBand(BandStart, BandEnd, FadeBelow(ColorAt(T1)));
		}
		else
		{
			const float Fraction = (Split - Start) / Length;
			DrawBand(BandStart, Split, ColorAt(Fraction));
			DrawBand(Split, BandEnd, FadeBelow(ColorAt(T1)));
		}
	}

	pGraphics->QuadsEnd();
}
