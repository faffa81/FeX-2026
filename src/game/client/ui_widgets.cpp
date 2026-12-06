// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "ui_widgets.h"

#include <base/time.h>

#include <engine/textrender.h>

#include <game/client/ui.h>
#include <game/localization.h>

#include <algorithm>

void CUiWidgets::Clock(CUi *pUi, const CUIRect &Rect, int ThemeOverride)
{
	if(Rect.w < 40.0f || Rect.h < 34.0f)
		return;

	pUi->RenderFeXGlass(Rect, 13.0f, EUiGlassSurface::PANEL, false, ThemeOverride);
	static const int s_ClockShineId = 0;
	pUi->RenderFeXButtonShine(Rect, 13.0f, &s_ClockShineId, false);

	char aDate[64];
	char aTime[32];
	str_timestamp_format(aDate, sizeof(aDate), "%a %b %d");
	str_timestamp_format(aTime, sizeof(aTime), "%H:%M");

	CUIRect Inner;
	Rect.Margin(12.0f, &Inner);

	CUIRect Date, Time;
	Inner.HSplitTop(std::min(13.0f, Inner.h * 0.24f), &Date, &Time);
	Time.HSplitTop(1.0f, nullptr, &Time);

	SLabelProperties DateProps;
	DateProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.64f));
	DateProps.m_MaxWidth = Date.w;
	DateProps.m_EllipsisAtEnd = true;
	DateProps.m_EnableWidthCheck = false;
	pUi->DoLabel(&Date, aDate, 9.0f, TEXTALIGN_MC, DateProps);

	const float TimeSize = std::clamp(Time.h * 0.94f, 20.0f, 38.0f);
	SLabelProperties TimeProps;
	TimeProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.94f));
	pUi->DoLabel(&Time, aTime, TimeSize, TEXTALIGN_MC, TimeProps);

	// A small hairline under the time keeps the widget grounded on the scene
	// without adding a second opaque surface.
	CUIRect Line;
	Line.x = Rect.x + (Rect.w - std::min(Inner.w * 0.32f, 54.0f)) * 0.5f;
	Line.y = Rect.y + Rect.h - 7.0f;
	Line.w = std::min(Inner.w * 0.32f, 54.0f);
	Line.h = 1.0f;
	Line.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.13f), IGraphics::CORNER_NONE, 0.0f);
}
