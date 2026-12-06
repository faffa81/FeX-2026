// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "hud_editor.h"

#include <base/str.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>
#include <game/client/ui_theme.h>
#include <game/localization.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>

namespace
{
	const char *const s_apElementNames[] = {
		"Health, armor, ammo",
		"Weapons and abilities",
		"Game timer",
		"Score display",
		"Warmup timer",
		"Spectator count",
		"Dummy actions",
		"Position and speed",
		"Spectating bar",
		"Local time",
		"Record time",
		"DDRace effects",
		"FPS and debug text",
		"Vote",
		"Game paused",
		"Sudden death",
	};
	static_assert(std::size(s_apElementNames) == (int)EFeXHudElement::NUM, "one name per HUD element");

	void PanelText(CUi *pUi, const CUIRect &Rect, const char *pText, float Size, int Align, float Alpha = 1.0f)
	{
		CUIRect Copy = Rect;
		SLabelProperties Props;
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, Alpha));
		Props.m_MaxWidth = Copy.w;
		Props.m_EllipsisAtEnd = true;
		Props.m_EnableWidthCheck = false;
		pUi->DoLabel(&Copy, pText, Size, Align, Props);
	}

	bool Contains(const CUIRect &Rect, const vec2 &Pos)
	{
		return Pos.x >= Rect.x && Pos.x <= Rect.x + Rect.w && Pos.y >= Rect.y && Pos.y <= Rect.y + Rect.h;
	}

	void CenterIn(CUIRect &Rect, float Width, float Height)
	{
		Rect.x = Rect.x + (Rect.w - Width) * 0.5f;
		Rect.y = Rect.y + (Rect.h - Height) * 0.5f;
		Rect.w = Width;
		Rect.h = Height;
	}

	void Outline(const CUIRect &Rect, const ColorRGBA &Color, float Thickness = 1.0f)
	{
		CUIRect Top = {Rect.x, Rect.y, Rect.w, Thickness};
		CUIRect Bottom = {Rect.x, Rect.y + Rect.h - Thickness, Rect.w, Thickness};
		CUIRect Left = {Rect.x, Rect.y, Thickness, Rect.h};
		CUIRect Right = {Rect.x + Rect.w - Thickness, Rect.y, Thickness, Rect.h};
		Top.Draw(Color, IGraphics::CORNER_NONE, 0.0f);
		Bottom.Draw(Color, IGraphics::CORNER_NONE, 0.0f);
		Left.Draw(Color, IGraphics::CORNER_NONE, 0.0f);
		Right.Draw(Color, IGraphics::CORNER_NONE, 0.0f);
	}
} // namespace

CHudEditor::CHudEditor()
{
	for(int i = 0; i < Count(); i++)
	{
		m_aElements[i].m_pName = s_apElementNames[i];
		m_aRects[i] = CUIRect{0.0f, 0.0f, 0.0f, 0.0f};
	}
}

const char *CHudEditor::ElementName(EFeXHudElement Element)
{
	const int Index = (int)Element;
	if(Index < 0 || Index >= Count())
		return "";
	return s_apElementNames[Index];
}

void CHudEditor::OnInit()
{
	Load();
	for(int i = 0; i < Count(); i++)
	{
		m_aHover[i].Snap(0.0f);
		m_aSelect[i].Snap(i == m_Selected ? 1.0f : 0.0f);
		m_aGrab[i].Snap(0.0f);
	}
	m_OpenAnim.Snap(0.0f);
}

void CHudEditor::OnConsoleInit()
{
	Console()->Register("fex_hud_layout", "?s[element] ?f[x] ?f[y] ?i[scale] ?i[visible]", CFGFLAG_CLIENT, ConLayout, this, "Move, resize or hide a HUD element (index or name, -1 lists all)");
	Console()->Register("fex_hud_reset", "?s[element]", CFGFLAG_CLIENT, ConReset, this, "Reset one HUD element, or all of them");
	Console()->Register("fex_hud_editor", "?i[open]", CFGFLAG_CLIENT, ConEditor, this, "Open or close the HUD editor");
}

void CHudEditor::OnReset()
{
	m_DragMode = 0;
}

void CHudEditor::OnUpdate()
{
	const float Dt = std::clamp(Client()->FrameTimeAverage(), 0.001f, 0.1f);
	const bool Instant = CAnimations::Off();

	m_OpenAnim.SetTarget(m_PanelOpen ? 1.0f : 0.0f);
	m_OpenAnim.Update(Dt);
	if(Instant)
		m_OpenAnim.Snap(m_PanelOpen ? 1.0f : 0.0f);

	for(int i = 0; i < Count(); i++)
	{
		m_aHover[i].SetTarget(m_PanelOpen && i == m_Selected && m_HoverAny ? 1.0f : 0.0f);
		m_aSelect[i].SetTarget(i == m_Selected ? 1.0f : 0.0f);
		m_aGrab[i].SetTarget(m_DragMode != 0 && i == m_Selected ? 1.0f : 0.0f);
		m_aHover[i].Update(Dt);
		m_aSelect[i].Update(Dt);
		m_aGrab[i].Update(Dt);
	}
	m_GridPulse.Update(Dt);
}

bool CHudEditor::OnInput(const IInput::CEvent &Event)
{
	if(Event.m_Key == KEY_F2 && (Event.m_Flags & IInput::FLAG_PRESS))
	{
		if(!GameClient()->m_GameConsole.IsActive() && !GameClient()->m_Chat.IsActive())
		{
			TogglePanel();
			return true;
		}
	}
	if(m_PanelOpen && Event.m_Key == KEY_ESCAPE && (Event.m_Flags & IInput::FLAG_PRESS))
	{
		ClosePanel();
		return true;
	}
	return false;
}

void CHudEditor::OpenPanel()
{
	if(m_PanelOpen)
		return;
	m_PanelOpen = true;
	GameClient()->m_Duel.ClosePanel();
}

void CHudEditor::ClosePanel()
{
	m_PanelOpen = false;
	m_DragMode = 0;
}

void CHudEditor::TogglePanel()
{
	if(m_PanelOpen)
		ClosePanel();
	else
		OpenPanel();
}

void CHudEditor::ConLayout(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CHudEditor *>(pUserData);
	const char *pElement = pResult->NumArguments() > 0 ? pResult->GetString(0) : "-1";
	if(str_comp(pElement, "-1") == 0)
	{
		for(int i = 0; i < Count(); i++)
		{
			const SFeXHudElement &Element = pThis->m_aElements[i];
			char aLine[192];
			str_format(aLine, sizeof(aLine), "%d: %s  x %.1f  y %.1f  scale %d%%  %s", i, Element.m_pName, Element.m_OffsetX, Element.m_OffsetY, Element.m_Scale, Element.m_Visible ? "shown" : "hidden");
			pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "fex_hud", aLine);
		}
		return;
	}

	int Index = -1;
	if(pElement[0] >= '0' && pElement[0] <= '9')
		Index = str_toint(pElement);
	else
		for(int i = 0; i < Count(); i++)
			if(str_find_nocase(pThis->m_aElements[i].m_pName, pElement) != nullptr)
			{
				Index = i;
				break;
			}

	if(Index < 0 || Index >= Count())
	{
		pThis->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "fex_hud", "unknown HUD element");
		return;
	}

	if(pResult->NumArguments() > 1)
		pThis->m_aElements[Index].m_OffsetX = std::clamp(pResult->GetFloat(1), -2000.0f, 2000.0f);
	if(pResult->NumArguments() > 2)
		pThis->m_aElements[Index].m_OffsetY = std::clamp(pResult->GetFloat(2), -2000.0f, 2000.0f);
	if(pResult->NumArguments() > 3)
		pThis->m_aElements[Index].m_Scale = std::clamp(pResult->GetInteger(3), 50, 250);
	if(pResult->NumArguments() > 4)
		pThis->m_aElements[Index].m_Visible = pResult->GetInteger(4) != 0;
	pThis->Save();
}

void CHudEditor::ConReset(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CHudEditor *>(pUserData);
	if(pResult->NumArguments() == 0)
	{
		pThis->ResetAll();
		return;
	}
	const int Index = str_toint(pResult->GetString(0));
	if(Index >= 0 && Index < Count())
		pThis->ResetElement((EFeXHudElement)Index);
}

void CHudEditor::ConEditor(IConsole::IResult *pResult, void *pUserData)
{
	auto *pThis = static_cast<CHudEditor *>(pUserData);
	const bool Open = pResult->NumArguments() == 0 ? !pThis->m_PanelOpen : pResult->GetInteger(0) != 0;
	if(Open)
		pThis->OpenPanel();
	else
		pThis->ClosePanel();
}

void CHudEditor::ResetElement(EFeXHudElement Element)
{
	const int Index = (int)Element;
	m_aElements[Index].m_OffsetX = 0.0f;
	m_aElements[Index].m_OffsetY = 0.0f;
	m_aElements[Index].m_Scale = 100;
	m_aElements[Index].m_Visible = true;
	Save();
}

void CHudEditor::ResetAll()
{
	for(int i = 0; i < Count(); i++)
		ResetElement((EFeXHudElement)i);
}

void CHudEditor::Load()
{
	// The element table is the default; the config string only stores what
	// differs from it, so a missing or truncated entry keeps the default.
	for(auto &Element : m_aElements)
	{
		Element.m_OffsetX = 0.0f;
		Element.m_OffsetY = 0.0f;
		Element.m_Scale = 100;
		Element.m_Visible = true;
	}

	char aBuf[1024];
	str_copy(aBuf, g_Config.m_FeXHudLayout);
	char *pEntry = aBuf;
	while(pEntry && *pEntry)
	{
		char *pNext = const_cast<char *>(str_find(pEntry, ";"));
		if(pNext)
			*pNext++ = '\0';

		int Index = -1, Scale = 100, Visible = 1;
		float X = 0.0f, Y = 0.0f;
		if(sscanf(pEntry, "%d:%f:%f:%d:%d", &Index, &X, &Y, &Scale, &Visible) == 5)
		{
			if(Index >= 0 && Index < Count())
			{
				m_aElements[Index].m_OffsetX = X;
				m_aElements[Index].m_OffsetY = Y;
				m_aElements[Index].m_Scale = std::clamp(Scale, 50, 250);
				m_aElements[Index].m_Visible = Visible != 0;
			}
		}
		pEntry = pNext;
	}
}

void CHudEditor::Save() const
{
	char aBuf[1024] = "";
	int Length = 0;
	for(int i = 0; i < Count(); i++)
	{
		const SFeXHudElement &Element = m_aElements[i];
		const int Written = str_format(aBuf + Length, sizeof(aBuf) - Length, "%d:%.1f:%.1f:%d:%d;", i, Element.m_OffsetX, Element.m_OffsetY, Element.m_Scale, Element.m_Visible ? 1 : 0);
		if(Written <= 0 || Length + Written >= (int)sizeof(aBuf))
			break;
		Length += Written;
	}
	str_copy(g_Config.m_FeXHudLayout, aBuf);
}

float CHudEditor::SnapValue(float Value) const
{
	if(!g_Config.m_FeXHudEditorSnap)
		return std::round(Value * 10.0f) / 10.0f;
	const float Grid = std::max(1, g_Config.m_FeXHudEditorGrid);
	return std::round(Value / Grid) * Grid;
}

void CHudEditor::CycleGrid()
{
	static const int s_aGrids[] = {2, 4, 8, 12, 16, 24, 32};
	int Next = 0;
	for(int i = 0; i < (int)std::size(s_aGrids); i++)
	{
		if(s_aGrids[i] == g_Config.m_FeXHudEditorGrid)
		{
			Next = s_aGrids[(i + 1) % (int)std::size(s_aGrids)];
			break;
		}
		if(s_aGrids[i] > g_Config.m_FeXHudEditorGrid)
		{
			Next = s_aGrids[i];
			break;
		}
	}
	g_Config.m_FeXHudEditorGrid = Next;
	m_GridPulse.Snap(1.0f);
	m_GridPulse.SetTarget(0.0f);
}

void CHudEditor::Nudge(int ElementIndex, float dx, float dy)
{
	m_aElements[ElementIndex].m_OffsetX = SnapValue(m_aElements[ElementIndex].m_OffsetX + dx);
	m_aElements[ElementIndex].m_OffsetY = SnapValue(m_aElements[ElementIndex].m_OffsetY + dy);
	Save();
}

void CHudEditor::RegisterRect(EFeXHudElement Element, float x, float y, float w, float h)
{
	const int Index = (int)Element;
	if(Index < 0 || Index >= Count())
		return;
	m_aRects[Index] = CUIRect{x, y, w, h};
	m_aHasRect[Index] = true;
}

CUIRect CHudEditor::Rect(EFeXHudElement Element) const
{
	return m_aRects[(int)Element];
}

bool CHudEditor::DoSmallButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active)
{
	const bool Hovered = pUi->HotItem() == pId;
	Rect.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Active ? 0.16f : (Hovered ? 0.11f : 0.06f)), IGraphics::CORNER_ALL, 4.0f);
	if(pIcon)
	{
		CUIRect Icon = Rect;
		Icon.VSplitLeft(14.0f, &Icon, nullptr);
		pUi->RenderFeXFontIcon(Icon, pIcon, 6.5f, ColorRGBA(1.0f, 1.0f, 1.0f, Active ? 0.95f : 0.72f));
	}
	CUIRect Copy = Rect;
	if(pText && pText[0])
		PanelText(pUi, Copy, pText, 7.0f, TEXTALIGN_MC, Active ? 0.95f : 0.72f);
	return pUi->DoButtonLogic(pId, 0, &Copy, BUTTONFLAG_LEFT) != 0;
}

void CHudEditor::DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, int *pValue, int Min, int Max)
{
	CUIRect Label = Rect, Body = Rect, Minus, Value, Plus;
	Body.VSplitLeft(Rect.w - 76.0f, &Label, &Body);
	Body.VSplitLeft(18.0f, &Minus, &Body);
	Body.VSplitLeft(4.0f, nullptr, &Body);
	Body.VSplitLeft(34.0f, &Value, &Body);
	Body.VSplitLeft(4.0f, nullptr, &Body);
	Body.VSplitLeft(18.0f, &Plus, &Body);

	PanelText(pUi, Label, pLabel, 7.0f, TEXTALIGN_ML, 0.62f);
	char aBuf[16];
	if(DoSmallButton(pUi, pMinusId, Minus, "-", nullptr))
		*pValue = std::clamp(*pValue - 5, Min, Max);
	str_format(aBuf, sizeof(aBuf), "%d%%", *pValue);
	PanelText(pUi, Value, aBuf, 7.5f, TEXTALIGN_MC, 0.85f);
	if(DoSmallButton(pUi, pPlusId, Plus, "+", nullptr))
		*pValue = std::clamp(*pValue + 5, Min, Max);
	if(*pValue < Min)
		*pValue = Min;
	if(*pValue > Max)
		*pValue = Max;
}

void CHudEditor::RenderPanel(CUi *pUi)
{
	const float Open = m_OpenAnim.Value();
	if(Open <= 0.001f || !m_PanelOpen)
		return;

	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	const float Width = 780.0f, Height = 470.0f;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Open) * 18.0f, Width, Height};

	CUIRect Shadow = Panel;
	Shadow.x -= 2.0f;
	Shadow.y += 3.0f;
	Shadow.w += 4.0f;
	Shadow.h += 4.0f;
	Shadow.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f), IGraphics::CORNER_ALL, 16.0f);

	pUi->RenderFeXGlass(Panel, 14.0f, EUiGlassSurface::PANEL);

	CUIRect Upper = Panel, Lower;
	Upper.HSplitTop(Panel.h * 0.55f, &Upper, &Lower);
	Upper.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.13f), IGraphics::CORNER_T, 14.0f);
	Lower.Draw(ColorRGBA(0.45f, 0.04f, 0.08f, 0.10f), IGraphics::CORNER_B, 14.0f);

	CUIRect Content = Panel;
	Content.Margin(12.0f, &Content);

	CUIRect Header, Body;
	Content.HSplitTop(24.0f, &Header, &Body);
	Body.HSplitTop(6.0f, nullptr, &Body);

	{
		CUIRect Mark, Title, Hint, Close;
		Header.VSplitLeft(20.0f, &Mark, &Header);
		Header.VSplitLeft(7.0f, nullptr, &Header);
		Header.VSplitRight(20.0f, &Title, &Close);
		Header.VSplitRight(230.0f, &Title, &Hint);
		CenterIn(Mark, 20.0f, 20.0f);
		Mark.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.92f), IGraphics::CORNER_ALL, 6.0f);
		PanelText(pUi, Mark, "H", 11.0f, TEXTALIGN_MC, 1.0f);
		PanelText(pUi, Title, Localize("HUD editor"), 11.0f, TEXTALIGN_ML, 0.95f);
		PanelText(pUi, Hint, Localize("Drag to move, corner to resize"), 7.0f, TEXTALIGN_MR, 0.45f);

		CenterIn(Close, 18.0f, 18.0f);
		const bool CloseHot = pUi->HotItem() == &m_CloseButton;
		Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, CloseHot ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		if(pUi->DoButtonLogic(&m_CloseButton, 0, &Close, BUTTONFLAG_LEFT))
			ClosePanel();
	}

	CUIRect Preview, Side;
	Body.VSplitLeft(Body.w - 214.0f, &Preview, &Side);
	Preview.VSplitRight(10.0f, &Preview, nullptr);
	Preview.HSplitTop(Preview.w * 300.0f / std::max(100.0f, m_HudWidth), &Preview, nullptr);
	if(Preview.h > Body.h - 34.0f)
	{
		Preview.h = Body.h - 34.0f;
		Preview.w = Preview.h * m_HudWidth / 300.0f;
	}

	const float MapX = Preview.w / std::max(100.0f, m_HudWidth);
	const float MapY = Preview.h / 300.0f;

	// The canvas: a dark screen with a subtle top lit gradient and the grid.
	Preview.Draw(ColorRGBA(0.03f, 0.035f, 0.045f, 0.86f), IGraphics::CORNER_ALL, 6.0f);
	{
		CUIRect Lit = Preview;
		Lit.HSplitTop(Preview.h * 0.5f, &Lit, nullptr);
		Lit.Draw(ColorRGBA(0.30f, 0.34f, 0.42f, 0.14f), IGraphics::CORNER_T, 6.0f);
	}
	if(g_Config.m_FeXHudEditorSnap)
	{
		const float Grid = std::max(1, g_Config.m_FeXHudEditorGrid);
		const float Pulse = 0.10f + 0.12f * m_GridPulse.Value();
		const ColorRGBA LineColor(1.0f, 1.0f, 1.0f, Pulse);
		for(float x = 0.0f; x <= m_HudWidth + 0.01f; x += Grid)
		{
			CUIRect Line = {Preview.x + x * MapX, Preview.y, 1.0f, Preview.h};
			Line.Draw(LineColor, IGraphics::CORNER_NONE, 0.0f);
		}
		for(float y = 0.0f; y <= 300.0f + 0.01f; y += Grid)
		{
			CUIRect Line = {Preview.x, Preview.y + y * MapY, Preview.w, 1.0f};
			Line.Draw(LineColor, IGraphics::CORNER_NONE, 0.0f);
		}
	}
	Outline(Preview, ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f));

	const vec2 Mouse = pUi->MousePos();
	const bool Pressed = pUi->MouseButtonClicked(0);
	const bool Held = pUi->MouseButton(0) != 0;
	m_HoverAny = false;

	// The selected element's box is what a drag starts on; every other box is a
	// click target that selects it.
	for(int i = 0; i < Count(); i++)
	{
		if(!m_aHasRect[i] || !m_aElements[i].m_Visible)
			continue;
		const CUIRect &HudRect = m_aRects[i];
		CUIRect Box = {Preview.x + HudRect.x * MapX, Preview.y + HudRect.y * MapY, HudRect.w * MapX, HudRect.h * MapY};
		Box.w = std::max(Box.w, 3.0f);
		Box.h = std::max(Box.h, 3.0f);

		const bool Selected = i == m_Selected;
		const bool Hovered = Contains(Box, Mouse);
		if(Hovered && Contains(Preview, Mouse))
			m_HoverAny = true;

		const float Hover = m_aHover[i].Value();
		const float Grab = m_aGrab[i].Value();
		if(Selected || Hovered)
		{
			CUIRect Fill = Box;
			Fill.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.08f + 0.12f * Hover + 0.06f * Grab), IGraphics::CORNER_ALL, 3.0f);
		}
		const float OutlineAlpha = Selected ? 0.85f : (Hovered ? 0.55f : 0.22f);
		Outline(Box, ColorRGBA(0.98f, 0.35f, 0.38f, OutlineAlpha), Selected ? 1.5f : 1.0f);

		if(Selected)
		{
			// Corner handle, gently pulsing while grabbed.
			const float Size = 6.0f + 2.0f * Grab;
			CUIRect Handle = {Box.x + Box.w - Size * 0.5f, Box.y + Box.h - Size * 0.5f, Size, Size};
			Handle.Draw(ColorRGBA(1.0f, 0.55f, 0.55f, 0.95f), IGraphics::CORNER_ALL, 2.0f);

			if(Pressed && Held && Contains(Preview, Mouse))
			{
				const bool OnHandle = Mouse.x > Box.x + Box.w - 10.0f && Mouse.y > Box.y + Box.h - 10.0f;
				m_DragMode = OnHandle ? 2 : 1;
				m_DragStartMouse = Mouse;
				m_DragStartOffsetX = m_aElements[i].m_OffsetX;
				m_DragStartOffsetY = m_aElements[i].m_OffsetY;
				m_DragStartScale = m_aElements[i].m_Scale;
			}
		}
		else if(Pressed && Hovered && Contains(Preview, Mouse))
		{
			m_Selected = i;
		}
	}

	// A press in the canvas that hits nothing clears the selection.
	if(Pressed && Contains(Preview, Mouse) && !m_HoverAny)
	{
		m_DragMode = 0;
	}

	if(m_DragMode != 0 && m_aHasRect[m_Selected])
	{
		const vec2 Delta = Mouse - m_DragStartMouse;
		if(m_DragMode == 1)
		{
			m_aElements[m_Selected].m_OffsetX = std::clamp(SnapValue(m_DragStartOffsetX + Delta.x / MapX), -2000.0f, 2000.0f);
			m_aElements[m_Selected].m_OffsetY = std::clamp(SnapValue(m_DragStartOffsetY + Delta.y / MapY), -2000.0f, 2000.0f);
		}
		else
		{
			const float StartWidth = std::max(4.0f, m_aRects[m_Selected].w * MapX);
			const float Factor = std::clamp((Mouse.x - Preview.x - m_aRects[m_Selected].x * MapX) / StartWidth, 0.5f, 2.5f);
			m_aElements[m_Selected].m_Scale = std::clamp((int)std::lround(m_DragStartScale * Factor / 5.0f) * 5, 50, 250);
		}
		if(!Held)
		{
			m_DragMode = 0;
			Save();
		}
	}
	if(m_DragMode != 0 && !Held)
	{
		m_DragMode = 0;
		Save();
	}

	// ------------------------------------------------------------ side list
	{
		CUIRect List = Side;
		CUIRect ListHeader;
		List.HSplitTop(12.0f, &ListHeader, &List);
		PanelText(pUi, ListHeader, Localize("ELEMENTS"), 6.5f, TEXTALIGN_ML, 0.42f);

		const float RowHeight = 17.0f;
		for(int i = 0; i < Count(); i++)
		{
			CUIRect Row;
			List.HSplitTop(RowHeight, &Row, &List);
			if(Row.y + Row.h > Side.y + Side.h - 78.0f)
				break;
			const bool Selected = i == m_Selected;
			const bool Hovered = pUi->HotItem() == &m_aSelectButtons[i];
			if(Selected)
				Row.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.18f), IGraphics::CORNER_ALL, 3.0f);
			else if(Hovered)
				Row.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f), IGraphics::CORNER_ALL, 3.0f);

			CUIRect Name = Row, Eye;
			Row.VSplitRight(18.0f, &Name, &Eye);
			const bool Visible = m_aElements[i].m_Visible;
			PanelText(pUi, Name, s_apElementNames[i], 7.0f, TEXTALIGN_ML, Visible ? (Selected ? 0.98f : 0.72f) : 0.32f);

			Eye.Margin(1.0f, &Eye);
			const bool EyeHot = pUi->HotItem() == &m_aVisibleButtons[i];
			if(EyeHot)
				Eye.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.08f), IGraphics::CORNER_ALL, 3.0f);
			pUi->RenderFeXFontIcon(Eye, Visible ? FontIcon::EYE : FontIcon::EYE_SLASH, 5.5f, ColorRGBA(1.0f, 1.0f, 1.0f, Visible ? 0.75f : 0.35f));
			if(pUi->DoButtonLogic(&m_aVisibleButtons[i], 0, &Eye, BUTTONFLAG_LEFT))
			{
				m_aElements[i].m_Visible = !m_aElements[i].m_Visible;
				Save();
			}
			if(pUi->DoButtonLogic(&m_aSelectButtons[i], 0, &Name, BUTTONFLAG_LEFT))
				m_Selected = i;
		}

		// Controls pinned under the list.
		CUIRect Controls = {Side.x, Side.y + Side.h - 74.0f, Side.w, 74.0f};
		CUIRect ScaleRow, ResetRow, SnapRow;
		Controls.HSplitTop(18.0f, &ScaleRow, &Controls);
		Controls.HSplitTop(4.0f, nullptr, &Controls);
		Controls.HSplitTop(18.0f, &ResetRow, &Controls);
		Controls.HSplitTop(4.0f, nullptr, &Controls);
		Controls.HSplitTop(18.0f, &SnapRow, &Controls);

		DoStepper(pUi, &m_aScaleMinus[m_Selected], &m_aScalePlus[m_Selected], ScaleRow, Localize("Size"), &m_aElements[m_Selected].m_Scale, 50, 250);

		CUIRect ResetOne, ResetEverything;
		ResetRow.VSplitLeft(ResetRow.w * 0.5f - 2.0f, &ResetOne, &ResetEverything);
		ResetEverything.x += 4.0f;
		ResetEverything.w -= 4.0f;
		if(DoSmallButton(pUi, &m_ResetButton, ResetOne, FontIcon::ARROW_ROTATE_LEFT, Localize("Reset")))
		{
			ResetElement((EFeXHudElement)m_Selected);
			m_GridPulse.Snap(1.0f);
			m_GridPulse.SetTarget(0.0f);
		}
		if(DoSmallButton(pUi, &m_ResetAllButton, ResetEverything, FontIcon::TRASH, Localize("Reset all")))
			ResetAll();

		CUIRect Snap, Grid;
		SnapRow.VSplitLeft(SnapRow.w * 0.55f - 2.0f, &Snap, &Grid);
		Grid.x += 4.0f;
		Grid.w -= 4.0f;
		char aSnap[32], aGrid[24];
		str_format(aSnap, sizeof(aSnap), Localize("Snap: %s"), g_Config.m_FeXHudEditorSnap ? Localize("on") : Localize("off"));
		str_format(aGrid, sizeof(aGrid), Localize("Grid: %d"), g_Config.m_FeXHudEditorGrid);
		if(DoSmallButton(pUi, &m_SnapButton, Snap, nullptr, aSnap, g_Config.m_FeXHudEditorSnap != 0))
		{
			g_Config.m_FeXHudEditorSnap = g_Config.m_FeXHudEditorSnap ? 0 : 1;
			m_GridPulse.Snap(1.0f);
			m_GridPulse.SetTarget(0.0f);
		}
		if(DoSmallButton(pUi, &m_GridButton, Grid, nullptr, aGrid))
			CycleGrid();
	}

	// Bottom hint, only meaningful while the game HUD is running.
	{
		CUIRect Hint = {Panel.x + 14.0f, Panel.y + Panel.h - 16.0f, Panel.w - 28.0f, 10.0f};
		PanelText(pUi, Hint, Localize("F2 or Escape closes · changes are saved immediately · /fex_hud_reset restores the defaults"), 6.5f, TEXTALIGN_ML, 0.35f);
	}
}
