// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "ui_toast.h"

#include <base/math.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/textrender.h>

#include <game/client/ui.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>

namespace
{
	constexpr float TOAST_WIDTH = 286.0f;
	constexpr float TOAST_GAP = 8.0f;
	constexpr float TOAST_PADDING = 13.0f;
	constexpr float TOAST_BASE_HEIGHT = 64.0f;
	constexpr float TOAST_PROGRESS_HEIGHT = 18.0f;

	ColorRGBA KindColor(CUiToast::EKind Kind)
	{
		switch(Kind)
		{
		case CUiToast::EKind::SUCCESS:
			return ColorRGBA(0.40f, 0.90f, 0.58f, 1.0f);
		case CUiToast::EKind::WARNING:
			return ColorRGBA(1.0f, 0.74f, 0.34f, 1.0f);
		case CUiToast::EKind::ERROR:
			return ColorRGBA(1.0f, 0.42f, 0.44f, 1.0f);
		case CUiToast::EKind::PROGRESS:
			return ColorRGBA(0.55f, 0.78f, 1.0f, 1.0f);
		case CUiToast::EKind::INFO:
		default:
			return ColorRGBA(0.78f, 0.86f, 1.0f, 1.0f);
		}
	}

	float EaseOutCubic(float T)
	{
		T = std::clamp(T, 0.0f, 1.0f);
		return 1.0f - std::pow(1.0f - T, 3.0f);
	}
} // namespace

int CUiToast::Add(const char *pTitle, const char *pBody, EKind Kind, double Lifetime)
{
	SToast Toast;
	Toast.m_Id = m_NextId++;
	Toast.m_Kind = Kind;
	Toast.m_HasProgress = false;
	Toast.m_Progress = 0.0f;
	Toast.m_Born = (double)time_get() / (double)time_freq();
	Toast.m_Lifetime = Lifetime;
	str_copy(Toast.m_aTitle, pTitle != nullptr ? pTitle : "");
	str_copy(Toast.m_aBody, pBody != nullptr ? pBody : "");
	m_vToasts.push_back(Toast);

	// Keep the stack useful instead of letting a burst of events fill the screen.
	constexpr size_t MAX_TOASTS = 4;
	while(m_vToasts.size() > MAX_TOASTS)
		m_vToasts.erase(m_vToasts.begin());
	return Toast.m_Id;
}

int CUiToast::AddProgress(const char *pTitle, const char *pBody)
{
	const int Id = Add(pTitle, pBody, EKind::PROGRESS, 20.0);
	for(SToast &Toast : m_vToasts)
	{
		if(Toast.m_Id == Id)
		{
			Toast.m_HasProgress = true;
			Toast.m_Progress = 0.0f;
			break;
		}
	}
	return Id;
}

void CUiToast::SetProgress(int Id, float Progress)
{
	for(SToast &Toast : m_vToasts)
	{
		if(Toast.m_Id == Id)
		{
			Toast.m_Progress = std::clamp(Progress, 0.0f, 1.0f);
			Toast.m_Born = (double)time_get() / (double)time_freq();
			break;
		}
	}
}

void CUiToast::SetBody(int Id, const char *pBody)
{
	for(SToast &Toast : m_vToasts)
	{
		if(Toast.m_Id == Id)
		{
			str_copy(Toast.m_aBody, pBody != nullptr ? pBody : "");
			break;
		}
	}
}

void CUiToast::Remove(int Id)
{
	m_vToasts.erase(
		std::remove_if(m_vToasts.begin(), m_vToasts.end(), [Id](const SToast &Toast) { return Toast.m_Id == Id; }),
		m_vToasts.end());
}

void CUiToast::Clear()
{
	m_vToasts.clear();
}

void CUiToast::Render(CUi *pUi, const CUIRect &Screen)
{
	const double Now = (double)time_get() / (double)time_freq();
	constexpr double EXIT_TIME = 0.26;
	m_vToasts.erase(
		std::remove_if(m_vToasts.begin(), m_vToasts.end(), [Now](const SToast &Toast) {
			return Toast.m_Lifetime > 0.0 && Now - Toast.m_Born > Toast.m_Lifetime + EXIT_TIME;
		}),
		m_vToasts.end());

	if(m_vToasts.empty())
		return;

	const float Right = Screen.x + Screen.w - 18.0f;
	float Bottom = Screen.y + Screen.h - 18.0f;

	for(auto It = m_vToasts.rbegin(); It != m_vToasts.rend(); ++It)
	{
		const SToast &Toast = *It;
		const float Age = (float)(Now - Toast.m_Born);
		const float Enter = EaseOutCubic(Age / 0.32f);
		const float Exit = Toast.m_Lifetime > 0.0 ? EaseOutCubic((float)(Toast.m_Lifetime + EXIT_TIME - Age) / (float)EXIT_TIME) : 1.0f;

		const float Height = TOAST_BASE_HEIGHT + (Toast.m_HasProgress ? TOAST_PROGRESS_HEIGHT : 0.0f);
		CUIRect Rect;
		Rect.w = TOAST_WIDTH;
		Rect.h = Height;
		Rect.x = Right - Rect.w + (1.0f - Enter) * 28.0f + (1.0f - Exit) * 22.0f;
		Rect.y = Bottom - Rect.h;

		const float Alpha = (0.35f + 0.65f * Enter) * Exit;
		pUi->RenderFeXGlass(Rect, 12.0f, EUiGlassSurface::PANEL, false, -1, Alpha);

		// A soft top edge and a colored status dot carry the glass without adding
		// another opaque card on top of it.
		CUIRect Accent;
		Accent.x = Rect.x + TOAST_PADDING;
		Accent.y = Rect.y + 15.0f;
		Accent.w = 6.0f;
		Accent.h = 6.0f;
		Accent.Draw(KindColor(Toast.m_Kind).WithAlpha(Alpha), IGraphics::CORNER_ALL, 3.0f);

		CUIRect Title, Body;
		CUIRect Text = Rect;
		Text.x += TOAST_PADDING + 14.0f;
		Text.w -= TOAST_PADDING * 2.0f + 14.0f;
		Text.y += 10.0f;
		Text.h -= 18.0f;
		Text.HSplitTop(15.0f, &Title, &Body);

		SLabelProperties TitleProps;
		TitleProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.94f * Alpha));
		TitleProps.m_MaxWidth = Title.w;
		TitleProps.m_EllipsisAtEnd = true;
		TitleProps.m_EnableWidthCheck = false;
		pUi->DoLabel(&Title, Toast.m_aTitle, 10.5f, TEXTALIGN_ML, TitleProps);

		SLabelProperties BodyProps;
		BodyProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.58f * Alpha));
		BodyProps.m_MaxWidth = Body.w;
		BodyProps.m_EllipsisAtEnd = true;
		BodyProps.m_EnableWidthCheck = false;
		pUi->DoLabel(&Body, Toast.m_aBody, 8.5f, TEXTALIGN_ML, BodyProps);

		if(Toast.m_HasProgress)
		{
			CUIRect Progress;
			Progress.x = Text.x;
			Progress.y = Rect.y + Rect.h - 15.0f;
			Progress.w = Text.w;
			Progress.h = 4.0f;
			pUi->RenderProgressBar(Progress, Toast.m_Progress, Exit);
		}

		Bottom = Rect.y - TOAST_GAP;
	}
}
