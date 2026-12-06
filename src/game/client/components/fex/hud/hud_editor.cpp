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
		"Chat",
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

	/** UI units per HUD unit: the HUD is 300 units high, the UI is Screen.h. */
	float HudToUi(const CUIRect &Screen)
	{
		return Screen.h / 300.0f;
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
	m_OpenAnim.SetTarget(0.0f);
}

void CHudEditor::TogglePanel()
{
	if(m_PanelOpen)
		ClosePanel();
	else
		OpenPanel();
}

void CHudEditor::BeginFrame()
{
	m_Frame++;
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
	m_aRectFrame[Index] = m_Frame;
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

void CHudEditor::DrawLiveOverlay(CUi *pUi, const CUIRect &Screen, const CUIRect &Panel, float Alpha)
{
	const float Scale = HudToUi(Screen);
	const vec2 Mouse = pUi->MousePos();
	const bool Pressed = pUi->MouseButtonClicked(0);
	const bool Held = pUi->MouseButton(0) != 0;
	const bool InPanel = Contains(Panel, Mouse);
	m_HoverAny = false;

	auto BoxOf = [&](int Index) {
		const CUIRect &Hud = m_aRects[Index];
		return CUIRect{Screen.x + Hud.x * Scale, Screen.y + Hud.y * Scale, std::max(6.0f, Hud.w * Scale), std::max(6.0f, Hud.h * Scale)};
	};

	int Drawn = 0;
	for(int i = 0; i < Count(); i++)
	{
		if(m_aRectFrame[i] != m_Frame || !m_aElements[i].m_Visible)
			continue;
		Drawn++;

		CUIRect Box = BoxOf(i);
		const bool Selected = i == m_Selected;
		const bool Hovered = !InPanel && Contains(Box, Mouse);
		if(Hovered)
			m_HoverAny = true;

		const float Hover = m_aHover[i].Value();
		const float Grab = m_aGrab[i].Value();
		if(Selected || Hovered)
			Box.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, (0.06f + 0.10f * Hover + 0.05f * Grab) * Alpha), IGraphics::CORNER_ALL, 4.0f);
		Outline(Box, ColorRGBA(0.98f, 0.35f, 0.38f, (Selected ? 0.92f : Hovered ? 0.62f : 0.18f) * Alpha), Selected ? 1.5f : 1.0f);

		if(Selected)
		{
			// Corner handle: the only place that resizes, so dragging the box
			// itself always moves it.
			const float HandleSize = 7.0f + 2.0f * Grab;
			CUIRect Handle = {Box.x + Box.w - HandleSize * 0.5f, Box.y + Box.h - HandleSize * 0.5f, HandleSize, HandleSize};
			Handle.Draw(ColorRGBA(1.0f, 0.66f, 0.66f, 0.98f * Alpha), IGraphics::CORNER_ALL, 2.0f);

			if(Pressed && !InPanel)
			{
				const bool OnHandle = Mouse.x > Box.x + Box.w - 12.0f && Mouse.y > Box.y + Box.h - 12.0f;
				if(Contains(Box, Mouse) || OnHandle)
				{
					m_DragMode = OnHandle ? 2 : 1;
					m_DragStartMouse = Mouse;
					m_DragStartOffsetX = m_aElements[i].m_OffsetX;
					m_DragStartOffsetY = m_aElements[i].m_OffsetY;
					m_DragStartScale = m_aElements[i].m_Scale;
				}
			}
		}
		else if(Pressed && Hovered)
		{
			m_Selected = i;
		}

		if(Selected || Hovered)
		{
			char aLabel[96];
			str_format(aLabel, sizeof(aLabel), "%s  %d%%", s_apElementNames[i], m_aElements[i].m_Scale);
			CUIRect Label = {Box.x, Box.y > Screen.y + 12.0f ? Box.y - 11.0f : Box.y + 1.0f, std::max(100.0f, Box.w), 10.0f};
			// A dark pill keeps the name readable over any map.
			CUIRect Backing = Label;
			Backing.w = std::min(Backing.w, 90.0f);
			Backing.Draw(ColorRGBA(0.03f, 0.01f, 0.02f, 0.72f * Alpha), IGraphics::CORNER_ALL, 3.0f);
			PanelText(pUi, Label, aLabel, 6.5f, TEXTALIGN_ML, 0.92f * Alpha);
		}
	}

	if(Drawn == 0 && Alpha > 0.5f)
	{
		CUIRect Hint = {Screen.x + 20.0f, Screen.y + 60.0f, Screen.w - 40.0f, 20.0f};
		PanelText(pUi, Hint, Localize("Join a server to drag the live HUD. Visibility and size still work offline."), 8.0f, TEXTALIGN_MC, 0.45f);
	}

	if(m_DragMode != 0 && m_aRectFrame[m_Selected] == m_Frame)
	{
		const vec2 Delta = Mouse - m_DragStartMouse;
		if(m_DragMode == 1)
		{
			m_aElements[m_Selected].m_OffsetX = std::clamp(SnapValue(m_DragStartOffsetX + Delta.x / Scale), -2000.0f, 2000.0f);
			m_aElements[m_Selected].m_OffsetY = std::clamp(SnapValue(m_DragStartOffsetY + Delta.y / Scale), -2000.0f, 2000.0f);
		}
		else
		{
			const CUIRect &Hud = m_aRects[m_Selected];
			const float StartWidth = std::max(4.0f, Hud.w);
			const float Factor = std::clamp(((Mouse.x - Screen.x) / Scale - Hud.x) / StartWidth, 0.5f, 2.5f);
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
}

void CHudEditor::RenderPanel(CUi *pUi)
{
	const float Open = m_OpenAnim.Value();
	if(Open <= 0.001f)
		return;

	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	const float WidgetScale = 0.94f + 0.06f * Open;
	const float Width = 470.0f * WidgetScale, Height = 400.0f * WidgetScale;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Open) * 12.0f, Width, Height};

	// The real HUD first: the panel floats over it, and dragging happens on the
	// elements themselves, so the editor shows the game and not a mock-up.
	DrawLiveOverlay(pUi, Screen, Panel, Open);

	CUIRect Shadow = Panel;
	Shadow.x -= 2.0f;
	Shadow.y += 3.0f;
	Shadow.w += 4.0f;
	Shadow.h += 4.0f;
	Shadow.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f * Open), IGraphics::CORNER_ALL, 16.0f);

	pUi->RenderFeXGlass(Panel, 14.0f, EUiGlassSurface::PANEL, false, -1, Open);

	CUIRect Upper = Panel, Lower;
	Upper.HSplitTop(Panel.h * 0.55f, &Upper, &Lower);
	Upper.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.13f * Open), IGraphics::CORNER_T, 14.0f);
	Lower.Draw(ColorRGBA(0.45f, 0.04f, 0.08f, 0.10f * Open), IGraphics::CORNER_B, 14.0f);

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
		Header.VSplitRight(210.0f, &Title, &Hint);
		CenterIn(Mark, 20.0f, 20.0f);
		Mark.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.92f), IGraphics::CORNER_ALL, 6.0f);
		PanelText(pUi, Mark, "H", 11.0f, TEXTALIGN_MC, 1.0f);
		PanelText(pUi, Title, Localize("HUD editor"), 11.0f, TEXTALIGN_ML, 0.95f);
		PanelText(pUi, Hint, Localize("Drag the real elements, corner to resize"), 6.5f, TEXTALIGN_MR, 0.45f);

		CenterIn(Close, 18.0f, 18.0f);
		const bool CloseHot = pUi->HotItem() == &m_CloseButton;
		Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, CloseHot ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		if(pUi->DoButtonLogic(&m_CloseButton, 0, &Close, BUTTONFLAG_LEFT))
			ClosePanel();
	}

	CUIRect List, Side;
	Body.VSplitLeft(262.0f, &List, &Side);
	Side.VSplitLeft(12.0f, nullptr, &Side);

	// ------------------------------------------------------------- element list
	{
		CUIRect ListHeader;
		List.HSplitTop(12.0f, &ListHeader, &List);
		PanelText(pUi, ListHeader, Localize("ELEMENTS"), 6.5f, TEXTALIGN_ML, 0.42f);
		List.HSplitTop(3.0f, nullptr, &List);

		CUIRect ListArea = List;
		ListArea.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.20f), IGraphics::CORNER_ALL, 6.0f);
		ListArea.Margin(4.0f, &ListArea);

		CScrollRegionParams Params;
		Params.m_ScrollUnit = 44.0f;
		Params.m_DirectInput = true;
		Params.m_RailBgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
		Params.m_RailColorTop = ColorRGBA(0.95f, 0.16f, 0.22f, 0.90f);
		Params.m_RailColorBottom = ColorRGBA(0.55f, 0.06f, 0.12f, 0.55f);
		Params.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f);
		m_ListScroll.Begin(&ListArea, &Params);
		ListArea.h = std::max(ListArea.h, Count() * 21.0f);

		const float RowHeight = 19.0f;
		for(int i = 0; i < Count(); i++)
		{
			CUIRect Row;
			ListArea.HSplitTop(RowHeight, &Row, &ListArea);
			ListArea.HSplitTop(2.0f, nullptr, &ListArea);
			if(!m_ListScroll.AddRect(Row))
				continue;
			const bool Selected = i == m_Selected;
			const bool Hovered = pUi->HotItem() == &m_aSelectButtons[i];
			if(Selected)
				Row.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.20f), IGraphics::CORNER_ALL, 3.0f);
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
		m_ListScroll.End();
	}

	// ------------------------------------------------------------------ controls
	{
		CUIRect Selected, Meta;
		Side.HSplitTop(44.0f, &Selected, &Side);
		Side.HSplitTop(6.0f, nullptr, &Side);
		Selected.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.24f), IGraphics::CORNER_ALL, 6.0f);
		Selected.Margin(7.0f, &Selected);
		Selected.HSplitTop(14.0f, &Meta, &Selected);
		PanelText(pUi, Meta, s_apElementNames[m_Selected], 8.5f, TEXTALIGN_ML, 0.92f);
		char aMeta[96];
		str_format(aMeta, sizeof(aMeta), Localize("x %.0f   y %.0f   %d%%"), m_aElements[m_Selected].m_OffsetX, m_aElements[m_Selected].m_OffsetY, m_aElements[m_Selected].m_Scale);
		PanelText(pUi, Selected, aMeta, 7.0f, TEXTALIGN_ML, 0.48f);

		CUIRect ScaleRow;
		Side.HSplitTop(18.0f, &ScaleRow, &Side);
		Side.HSplitTop(5.0f, nullptr, &Side);
		DoStepper(pUi, &m_aScaleMinus[m_Selected], &m_aScalePlus[m_Selected], ScaleRow, Localize("Size"), &m_aElements[m_Selected].m_Scale, 50, 250);

		CUIRect ResetOne, ResetEverything;
		Side.HSplitTop(18.0f, &ResetOne, &Side);
		Side.HSplitTop(4.0f, nullptr, &Side);
		Side.HSplitTop(18.0f, &ResetEverything, &Side);
		if(DoSmallButton(pUi, &m_ResetButton, ResetOne, FontIcon::ARROW_ROTATE_LEFT, Localize("Reset this element")))
		{
			ResetElement((EFeXHudElement)m_Selected);
			m_GridPulse.Snap(1.0f);
			m_GridPulse.SetTarget(0.0f);
		}
		if(DoSmallButton(pUi, &m_ResetAllButton, ResetEverything, FontIcon::TRASH, Localize("Reset everything")))
			ResetAll();

		Side.HSplitTop(6.0f, nullptr, &Side);
		CUIRect Snap, Grid;
		Side.HSplitTop(18.0f, &Snap, &Side);
		Side.HSplitTop(4.0f, nullptr, &Side);
		Side.HSplitTop(18.0f, &Grid, &Side);
		char aSnap[40], aGrid[24];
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

		Side.HSplitTop(8.0f, nullptr, &Side);
		CUIRect Note;
		Side.HSplitTop(38.0f, &Note, &Side);
		PanelText(pUi, Note, Localize("Scale is applied live to most elements. Chat moves with its input line."), 6.5f, TEXTALIGN_ML, 0.38f);
	}

	{
		CUIRect Hint = {Panel.x + 14.0f, Panel.y + Panel.h - 16.0f, Panel.w - 28.0f, 10.0f};
		PanelText(pUi, Hint, Localize("F2 or Escape closes · drag an outlined element to move it · changes save immediately"), 6.5f, TEXTALIGN_ML, 0.35f);
	}
}
