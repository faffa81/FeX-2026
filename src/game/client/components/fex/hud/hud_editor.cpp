// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "hud_editor.h"

#include "hud_style.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/components/fex/ui/fex_color.h>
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
		"TClient status bar",
		"TClient frozen display",
	};
	static_assert(std::size(s_apElementNames) == (int)EFeXHudElement::NUM, "one name per HUD element");

	/** Background swatches, as packed HSLA with alpha. */
	const unsigned s_aBackgroundSwatches[8] = {
		0x80000000, // black, half
		0xCC000000, // black, stronger
		0x99000066, // dark grey
		0xB3FFFFFF, // white, soft
		0xBF00CC8C, // red
		0xBF14E68C, // orange
		0xBF54A680, // green
		0xBF94CC99, // blue
	};

	const unsigned s_aTextSwatches[8] = {
		0xFFFFFFFF, // white
		0xFFB3B3B3, // light grey
		0xFF000000, // black
		0xFF00CC8C, // red
		0xFF14E68C, // orange
		0xFF54A680, // green
		0xFF94CC99, // blue
		0xFFC7A699, // purple
	};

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

	double NowSeconds()
	{
		return (double)time_get() / (double)time_freq();
	}

	/** FeX motion is only on when the kit, the profile and the speed allow it. */
	bool MotionEnabled()
	{
		return CAnimations::Enabled() && !CAnimations::Off() && !CAnimations::ReducedMotion();
	}

	const char *BackgroundName(int Mode)
	{
		switch(Mode)
		{
		case FEX_HUD_BG_LIQUID: return Localize("Liquid");
		case FEX_HUD_BG_FROSTED: return Localize("Frosted");
		case FEX_HUD_BG_SOLID: return Localize("Solid");
		default: return Localize("None");
		}
	}

	ColorRGBA StyleFill(const SFeXHudElement &Element)
	{
		ColorRGBA Color = color_cast<ColorRGBA>(FeXUnpackColor(Element.m_BackgroundColor, Element.m_Opacity / 100.0f));
		if(Element.m_Background == FEX_HUD_BG_FROSTED)
			Color.a *= 1.15f;
		else if(Element.m_Background == FEX_HUD_BG_SOLID)
			Color.a = std::min(1.0f, Color.a * 1.6f);
		Color.a = std::clamp(Color.a, 0.0f, 1.0f);
		return Color;
	}

	void RoundedCorners(float Rounding, float aRadii[4])
	{
		aRadii[0] = aRadii[1] = aRadii[2] = aRadii[3] = Rounding;
	}

	void DrawElementBody(IGraphics *pGraphics, const CUIRect &Box, const SFeXHudElement &Element, ColorRGBA Fill, float aRadii[4], float Rock)
	{
		FeXHudStyle::RoundedRect(pGraphics, Box, aRadii, Fill, Rock);

		if(Element.m_Background == FEX_HUD_BG_LIQUID)
		{
			ColorRGBA Sheen(1.0f, 1.0f, 1.0f, 0.06f + Fill.a * 0.05f);
			float aSheenRadii[4] = {aRadii[0], aRadii[1], 0.0f, 0.0f};
			FeXHudStyle::RoundedRect(pGraphics, CUIRect{Box.x, Box.y, Box.w, Box.h * 0.45f}, aSheenRadii, Sheen, Rock);
			FeXHudStyle::RoundedOutline(pGraphics, Box, aRadii, ColorRGBA(1.0f, 1.0f, 1.0f, 0.12f), 0.6f, Rock);
		}
		else if(Element.m_Background == FEX_HUD_BG_FROSTED)
		{
			float aInnerRadii[4];
			for(int i = 0; i < 4; i++)
				aInnerRadii[i] = std::max(0.0f, aRadii[i] - 1.0f);
			CUIRect Inner = Box;
			Inner.x += 0.8f;
			Inner.y += 0.8f;
			Inner.w = std::max(0.0f, Inner.w - 1.6f);
			Inner.h = std::max(0.0f, Inner.h - 1.6f);
			FeXHudStyle::RoundedRect(pGraphics, Inner, aInnerRadii, ColorRGBA(1.0f, 1.0f, 1.0f, 0.045f), Rock);
			FeXHudStyle::RoundedOutline(pGraphics, Box, aRadii, ColorRGBA(1.0f, 1.0f, 1.0f, 0.18f), 0.7f, Rock);
		}
		else
		{
			FeXHudStyle::RoundedOutline(pGraphics, Box, aRadii, ColorRGBA(0.0f, 0.0f, 0.0f, 0.25f), 0.7f, Rock);
		}
	}
} // namespace

CHudEditor::CHudEditor()
{
	for(int i = 0; i < Count(); i++)
		m_aElements[i].m_pName = s_apElementNames[i];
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
		m_aRock[i].Snap(0.0f);
	}
	m_OpenAnim.Snap(0.0f);
	m_GridReveal.Snap(0.0f);
	m_ContextAnim.Snap(0.0f);
	m_LocateAnim.Snap(0.0f);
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
	m_PickMode = 0;
	m_ContextOpen = false;
}

void CHudEditor::OnUpdate()
{
	const float Dt = std::clamp(Client()->FrameTimeAverage(), 0.001f, 0.1f);
	const bool Instant = !MotionEnabled();
	const float Speed = CAnimations::SpeedScale();

	CAnimations::SetSpring(m_OpenAnim, m_PanelOpen ? 1.0f : 0.0f, UiAnim::ESpringPreset::SMOOTH);
	CAnimations::SetSpring(m_GridReveal, m_PanelOpen ? 1.0f : 0.0f, UiAnim::ESpringPreset::GEL);
	CAnimations::SetSpring(m_ContextAnim, m_ContextOpen ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
	m_OpenAnim.Update(Dt, Speed);
	m_GridReveal.Update(Dt, Speed);
	m_ContextAnim.Update(Dt, Speed);
	if(Instant)
	{
		m_OpenAnim.Snap(m_PanelOpen ? 1.0f : 0.0f);
		m_GridReveal.Snap(m_PanelOpen ? 1.0f : 0.0f);
		m_ContextAnim.Snap(m_ContextOpen ? 1.0f : 0.0f);
	}

	for(int i = 0; i < Count(); i++)
	{
		CAnimations::SetSpring(m_aHover[i], m_PanelOpen && i == m_Selected && m_HoverAny ? 1.0f : 0.0f, UiAnim::ESpringPreset::SMOOTH);
		CAnimations::SetSpring(m_aSelect[i], i == m_Selected ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
		CAnimations::SetSpring(m_aGrab[i], m_DragMode != 0 && i == m_Selected ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
		m_aHover[i].Update(Dt, Speed);
		m_aSelect[i].Update(Dt, Speed);
		m_aGrab[i].Update(Dt, Speed);
		m_aRock[i].Update(Dt, Speed);
	}
	m_GridPulse.Update(Dt, Speed);
	m_LocateAnim.Update(Dt, Speed);
	if(Instant)
	{
		// Turning motion off must stop every editor animation, including the ones
		// that are retargeted directly instead of through SetSpring.
		for(int i = 0; i < Count(); i++)
		{
			m_aHover[i].Snap(m_PanelOpen && i == m_Selected && m_HoverAny ? 1.0f : 0.0f);
			m_aSelect[i].Snap(i == m_Selected ? 1.0f : 0.0f);
			m_aGrab[i].Snap(m_DragMode != 0 && i == m_Selected ? 1.0f : 0.0f);
			m_aRock[i].Snap(0.0f);
		}
		m_GridPulse.Snap(0.0f);
		m_LocateAnim.Snap(0.0f);
	}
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
		if(m_ContextOpen)
		{
			m_ContextOpen = false;
			return true;
		}
		if(m_PickMode != 0)
		{
			m_PickMode = 0;
			return true;
		}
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
	if(m_LocateElement < 0)
		Locate(m_Selected);
}

void CHudEditor::ClosePanel()
{
	m_PanelOpen = false;
	m_DragMode = 0;
	m_PickMode = 0;
	m_ContextOpen = false;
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
	m_aElements[Index].m_Background = FEX_HUD_BG_LIQUID;
	m_aElements[Index].m_BackgroundColor = 0x73000000;
	m_aElements[Index].m_TextColor = 0xFFFFFFFF;
	m_aElements[Index].m_Padding = 2;
	m_aElements[Index].m_Rounding = 5;
	m_aElements[Index].m_Opacity = 100;
	m_aElements[Index].m_AnchorTo = -1;
	m_aElements[Index].m_LinkTo = -1;
	Save();
}

void CHudEditor::ResetAll()
{
	for(int i = 0; i < Count(); i++)
		ResetElement((EFeXHudElement)i);
}

void CHudEditor::Load()
{
	// The element table is the default; each config string only stores what
	// differs from it, so a missing or truncated entry keeps the default.
	for(auto &Element : m_aElements)
	{
		Element.m_OffsetX = 0.0f;
		Element.m_OffsetY = 0.0f;
		Element.m_Scale = 100;
		Element.m_Visible = true;
		Element.m_Background = FEX_HUD_BG_LIQUID;
		Element.m_BackgroundColor = 0x73000000;
		Element.m_TextColor = 0xFFFFFFFF;
		Element.m_Padding = 2;
		Element.m_Rounding = 5;
		Element.m_Opacity = 100;
		Element.m_AnchorTo = -1;
		Element.m_LinkTo = -1;
	}

	char aBuf[2048];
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

	str_copy(aBuf, g_Config.m_FeXHudStyle);
	pEntry = aBuf;
	while(pEntry && *pEntry)
	{
		char *pNext = const_cast<char *>(str_find(pEntry, ";"));
		if(pNext)
			*pNext++ = '\0';

		int Index = -1, Mode = FEX_HUD_BG_LIQUID, Padding = 2, Rounding = 5, Opacity = 100, Anchor = -1;
		unsigned Background = 0x73000000, Text = 0xFFFFFFFF;
		if(sscanf(pEntry, "%d:%d:%u:%u:%d:%d:%d:%d", &Index, &Mode, &Background, &Text, &Padding, &Rounding, &Opacity, &Anchor) == 8)
		{
			if(Index >= 0 && Index < Count())
			{
				SFeXHudElement &Element = m_aElements[Index];
				Element.m_Background = std::clamp(Mode, 0, 3);
				Element.m_BackgroundColor = Background;
				Element.m_TextColor = Text;
				Element.m_Padding = std::clamp(Padding, -12, 16);
				Element.m_Rounding = std::clamp(Rounding, 0, 24);
				Element.m_Opacity = std::clamp(Opacity, 0, 100);
				Element.m_AnchorTo = (Anchor >= 0 && Anchor < Count() && Anchor != Index) ? Anchor : -1;
			}
		}
		pEntry = pNext;
	}

	str_copy(aBuf, g_Config.m_FeXHudLinks);
	pEntry = aBuf;
	while(pEntry && *pEntry)
	{
		char *pNext = const_cast<char *>(str_find(pEntry, ";"));
		if(pNext)
			*pNext++ = '\0';
		int From = -1, To = -1;
		if(sscanf(pEntry, "%d>%d", &From, &To) == 2)
			if(From >= 0 && From < Count() && To >= 0 && To < Count() && From != To)
				m_aElements[From].m_LinkTo = To;
		pEntry = pNext;
	}
}

void CHudEditor::Save() const
{
	char aBuf[2048] = "";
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
	SaveStyle();
	SaveLinks();
}

void CHudEditor::SaveStyle() const
{
	char aBuf[2048] = "";
	int Length = 0;
	for(int i = 0; i < Count(); i++)
	{
		const SFeXHudElement &Element = m_aElements[i];
		const int Written = str_format(aBuf + Length, sizeof(aBuf) - Length, "%d:%d:%u:%u:%d:%d:%d:%d;", i, Element.m_Background, Element.m_BackgroundColor, Element.m_TextColor, Element.m_Padding, Element.m_Rounding, Element.m_Opacity, Element.m_AnchorTo);
		if(Written <= 0 || Length + Written >= (int)sizeof(aBuf))
			break;
		Length += Written;
	}
	str_copy(g_Config.m_FeXHudStyle, aBuf);
}

void CHudEditor::SaveLinks() const
{
	char aBuf[512] = "";
	int Length = 0;
	for(int i = 0; i < Count(); i++)
	{
		if(m_aElements[i].m_LinkTo < 0)
			continue;
		const int Written = str_format(aBuf + Length, sizeof(aBuf) - Length, "%d>%d;", i, m_aElements[i].m_LinkTo);
		if(Written <= 0 || Length + Written >= (int)sizeof(aBuf))
			break;
		Length += Written;
	}
	str_copy(g_Config.m_FeXHudLinks, aBuf);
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

ColorRGBA CHudEditor::TextColor(EFeXHudElement Element) const
{
	const SFeXHudElement &Style = m_aElements[(int)Element];
	return color_cast<ColorRGBA>(FeXUnpackColor(Style.m_TextColor, Style.m_Opacity / 100.0f));
}

void CHudEditor::ApplyTextColor(EFeXHudElement Element) const
{
	const ColorRGBA Color = TextColor(Element);
	TextRender()->TextColor(Color);
}

bool CHudEditor::AnchorWouldCycle(int Child, int Parent) const
{
	int Cur = Parent;
	int Guard = 0;
	while(Cur >= 0 && Guard++ < Count())
	{
		if(Cur == Child)
			return true;
		Cur = m_aElements[Cur].m_AnchorTo;
	}
	return false;
}

bool CHudEditor::IsAnchoredTo(int Child, int Parent) const
{
	int Cur = m_aElements[Child].m_AnchorTo;
	int Guard = 0;
	while(Cur >= 0 && Guard++ < Count())
	{
		if(Cur == Parent)
			return true;
		Cur = m_aElements[Cur].m_AnchorTo;
	}
	return false;
}

void CHudEditor::MoveAnchored(int Parent, float DeltaX, float DeltaY)
{
	if(DeltaX == 0.0f && DeltaY == 0.0f)
		return;
	for(int i = 0; i < Count(); i++)
	{
		if(i == Parent || !IsAnchoredTo(i, Parent))
			continue;
		m_aElements[i].m_OffsetX = std::clamp(m_aElements[i].m_OffsetX + DeltaX, -2000.0f, 2000.0f);
		m_aElements[i].m_OffsetY = std::clamp(m_aElements[i].m_OffsetY + DeltaY, -2000.0f, 2000.0f);
	}
}

void CHudEditor::LinkOpposite(int Index, int *pOther, bool *pVertical) const
{
	// A link is stored on one side only, but both sides read as connected: the
	// partner finds the reverse entry too, so both bodies can square the edge
	// that meets the bridge instead of only the element that holds the link.
	int Other = m_aElements[Index].m_LinkTo;
	if(Other < 0)
	{
		for(int i = 0; i < Count(); i++)
		{
			if(i != Index && m_aElements[i].m_LinkTo == Index)
			{
				Other = i;
				break;
			}
		}
	}
	if(pOther)
		*pOther = Other;
	if(pVertical)
		*pVertical = false;
	if(Other < 0 || Other >= Count() || !m_aHasRect[Index] || !m_aHasRect[Other])
		return;
	const CUIRect &A = m_aRects[Index];
	const CUIRect &B = m_aRects[Other];
	if(pVertical)
		*pVertical = std::abs(A.Center().x - B.Center().x) <= std::abs(A.Center().y - B.Center().y);
}

float CHudEditor::RockAngle(int Index) const
{
	if(!MotionEnabled() || !m_PanelOpen || m_DragMode == 0 || Index != m_Selected)
		return 0.0f;
	return m_aRock[Index].Value();
}

void CHudEditor::RenderBackgrounds()
{
	if(m_HudWidth <= 0.0f)
		return;

	IGraphics *pGraphics = Graphics();
	// Bridges first, then the bodies, so the seams are filled before the two
	// surfaces cover their own edges.
	for(int i = 0; i < Count(); i++)
	{
		const SFeXHudElement &Element = m_aElements[i];
		if(!Element.m_Visible || Element.m_Background == FEX_HUD_BG_NONE)
			continue;
		if(!IsFresh(i))
			continue;
		int Other = -1;
		bool Vertical = false;
		LinkOpposite(i, &Other, &Vertical);
		if(Other < 0 || i > Other || !m_aElements[Other].m_Visible || !IsFresh(Other))
			continue;
		const CUIRect &A = m_aRects[i];
		const CUIRect &B = m_aRects[Other];
		// The wider surface decides the bridge colour, so a small element jointed
		// into a large panel reads as part of the panel rather than a stripe.
		const float AreaA = A.w * A.h;
		const float AreaB = B.w * B.h;
		const ColorRGBA Color = StyleFill(AreaA >= AreaB ? Element : m_aElements[Other]);
		if(Vertical)
		{
			if(A.y < B.y)
				FeXHudStyle::VerticalBridge(pGraphics, A, B, Color);
			else
				FeXHudStyle::VerticalBridge(pGraphics, B, A, Color);
		}
		else
		{
			if(A.x < B.x)
				FeXHudStyle::HorizontalBridge(pGraphics, A, B, Color);
			else
				FeXHudStyle::HorizontalBridge(pGraphics, B, A, Color);
		}
	}

	for(int i = 0; i < Count(); i++)
	{
		const SFeXHudElement &Element = m_aElements[i];
		if(!Element.m_Visible || Element.m_Background == FEX_HUD_BG_NONE)
			continue;
		if(!IsFresh(i))
			continue;

		CUIRect Box = m_aRects[i];
		Box.x -= Element.m_Padding;
		Box.y -= Element.m_Padding;
		Box.w = std::max(2.0f, Box.w + Element.m_Padding * 2.0f);
		Box.h = std::max(2.0f, Box.h + Element.m_Padding * 2.0f);

		float aRadii[4];
		RoundedCorners(Element.m_Rounding, aRadii);

		int Other = -1;
		bool Vertical = false;
		LinkOpposite(i, &Other, &Vertical);
		if(Other >= 0)
		{
			const CUIRect &Link = m_aRects[Other];
			if(Vertical)
			{
				if(Link.Center().y < m_aRects[i].Center().y)
					aRadii[0] = aRadii[1] = 0.0f;
				else
					aRadii[2] = aRadii[3] = 0.0f;
			}
			else
			{
				if(Link.Center().x < m_aRects[i].Center().x)
					aRadii[0] = aRadii[3] = 0.0f;
				else
					aRadii[1] = aRadii[2] = 0.0f;
			}
		}

		DrawElementBody(pGraphics, Box, Element, StyleFill(Element), aRadii, RockAngle(i));
	}
}

bool CHudEditor::DoSmallButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active)
{
	if(Rect.w <= 0.0f || Rect.h <= 0.0f)
		return false;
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

void CHudEditor::DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, int *pValue, int Min, int Max, int Step)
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
		*pValue = std::clamp(*pValue - Step, Min, Max);
	str_format(aBuf, sizeof(aBuf), "%d", *pValue);
	PanelText(pUi, Value, aBuf, 7.5f, TEXTALIGN_MC, 0.85f);
	if(DoSmallButton(pUi, pPlusId, Plus, "+", nullptr))
		*pValue = std::clamp(*pValue + Step, Min, Max);
	*pValue = std::clamp(*pValue, Min, Max);
}

void CHudEditor::Locate(int Index)
{
	if(Index < 0 || Index >= Count())
		return;
	m_LocateElement = Index;
	m_LocateStart = (float)NowSeconds();
	m_LocateAnim.Snap(1.0f);
	m_LocateAnim.SetTarget(0.0f);
}

void CHudEditor::DrawGrid(CUi *pUi, const CUIRect &Screen, float Alpha)
{
	const float Reveal = std::clamp(m_GridReveal.Value(), 0.0f, 1.0f) * Alpha;
	if(Reveal <= 0.01f)
		return;
	const vec2 Mouse = pUi->MousePos();
	const float Radius = g_Config.m_FeXHudEditorGridReveal * Reveal;
	if(Radius < 8.0f)
		return;
	const float Scale = HudToUi(Screen);
	const float Step = std::max(6.0f, g_Config.m_FeXHudEditorGrid * Scale);
	const float Pulse = MotionEnabled() ? 0.75f + 0.25f * m_GridPulse.Value() : 1.0f;
	const ColorRGBA Line = ColorRGBA(1.0f, 0.28f, 0.34f, 0.30f * Pulse);
	constexpr int Segments = 9;

	auto DrawLine = [&](float X0, float Y0, float X1, float Y1) {
		for(int i = 0; i < Segments; i++)
		{
			const float T0 = (float)i / Segments;
			const float T1 = (float)(i + 1) / Segments;
			const float XA = mix(X0, X1, T0);
			const float YA = mix(Y0, Y1, T0);
			const float XB = mix(X0, X1, T1);
			const float YB = mix(Y0, Y1, T1);
			const float Dist = length(vec2((XA + XB) * 0.5f - Mouse.x, (YA + YB) * 0.5f - Mouse.y)) / Radius;
			const float Fade = std::clamp(1.0f - Dist, 0.0f, 1.0f);
			if(Fade <= 0.02f)
				continue;
			CUIRect Dot;
			Dot.x = std::min(XA, XB) - 0.5f;
			Dot.y = std::min(YA, YB) - 0.5f;
			Dot.w = std::abs(XB - XA) + 1.0f;
			Dot.h = std::abs(YB - YA) + 1.0f;
			Dot.Draw(Line.WithMultipliedAlpha(Fade * Fade), IGraphics::CORNER_ALL, 0.5f);
		}
	};

	// Anchored to the screen, not the pointer: the disc uncovers a fixed grid
	// instead of dragging the grid along with the mouse.
	const float StartX = Screen.x;
	const float StartY = Screen.y;
	for(float X = StartX; X <= Screen.x + Screen.w; X += Step)
	{
		const float DX = X - Mouse.x;
		if(std::abs(DX) >= Radius)
			continue;
		const float Half = std::sqrt(std::max(0.0f, Radius * Radius - DX * DX));
		DrawLine(X, Mouse.y - Half, X, Mouse.y + Half);
	}
	for(float Y = StartY; Y <= Screen.y + Screen.h; Y += Step)
	{
		const float DY = Y - Mouse.y;
		if(std::abs(DY) >= Radius)
			continue;
		const float Half = std::sqrt(std::max(0.0f, Radius * Radius - DY * DY));
		DrawLine(Mouse.x - Half, Y, Mouse.x + Half, Y);
	}

	// A hairline ring marks the edge of the disc, so the grid reads as a lens
	// instead of a rectangle with a soft border.
	{
		CUIRect Ring = {Mouse.x - Radius, Mouse.y - Radius, Radius * 2.0f, Radius * 2.0f};
		float aRingRadii[4];
		RoundedCorners(Radius, aRingRadii);
		FeXHudStyle::RoundedOutline(pUi->Graphics(), Ring, aRingRadii, ColorRGBA(0.98f, 0.35f, 0.38f, 0.06f * Pulse), 1.0f);
	}
}

void CHudEditor::DrawLiveOverlay(CUi *pUi, const CUIRect &Screen, const CUIRect &Panel, float Alpha)
{
	const float Scale = HudToUi(Screen);
	const vec2 Mouse = pUi->MousePos();
	const bool Pressed = pUi->MouseButtonClicked(0);
	const bool RightPressed = pUi->MouseButtonClicked(1);
	const bool Held = pUi->MouseButton(0) != 0;
	const bool InPanel = Contains(Panel, Mouse);
	m_HoverAny = false;

	auto BoxOf = [&](int Index) {
		const CUIRect &Hud = m_aRects[Index];
		return CUIRect{Screen.x + Hud.x * Scale, Screen.y + Hud.y * Scale, std::max(6.0f, Hud.w * Scale), std::max(6.0f, Hud.h * Scale)};
	};

	if(m_PickMode != 0 && Pressed && !InPanel)
	{
		for(int i = 0; i < Count(); i++)
		{
			if(i == m_PickSource || !m_aElements[i].m_Visible || !IsFresh(i))
				continue;
			if(!Contains(BoxOf(i), Mouse))
				continue;
			if(m_PickMode == 1 && !AnchorWouldCycle(m_PickSource, i))
				m_aElements[m_PickSource].m_AnchorTo = i;
			else if(m_PickMode == 2)
				m_aElements[m_PickSource].m_LinkTo = i;
			m_PickMode = 0;
			Save();
			return;
		}
		m_PickMode = 0;
	}

	int Drawn = 0;
	for(int i = 0; i < Count(); i++)
	{
		if(!IsFresh(i) || !m_aElements[i].m_Visible)
			continue;
		Drawn++;

		CUIRect Box = BoxOf(i);
		const bool Selected = i == m_Selected;
		const bool Hovered = !InPanel && !m_ContextOpen && Contains(Box, Mouse);
		if(Hovered)
			m_HoverAny = true;

		const float Hover = m_aHover[i].Value();
		const float Grab = m_aGrab[i].Value();
		const float Rock = RockAngle(i);
		if(Selected || Hovered)
			Box.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, (0.06f + 0.10f * Hover + 0.05f * Grab) * Alpha), IGraphics::CORNER_ALL, 4.0f);

		if(Rock != 0.0f)
		{
			float aRadii[4];
			RoundedCorners(3.0f, aRadii);
			FeXHudStyle::RoundedOutline(pUi->Graphics(), Box, aRadii, ColorRGBA(0.98f, 0.35f, 0.38f, (Selected ? 0.92f : 0.4f) * Alpha), 1.2f, Rock);
		}
		else
		{
			Outline(Box, ColorRGBA(0.98f, 0.35f, 0.38f, (Selected ? 0.92f : Hovered ? 0.62f : 0.18f) * Alpha), Selected ? 1.5f : 1.0f);
		}

		if(Selected && m_PickMode == 0)
		{
			// Corner handle: the only place that resizes, so dragging the box
			// itself always moves it.
			const float HandleSize = 7.0f + 2.0f * Grab;
			CUIRect Handle = {Box.x + Box.w - HandleSize * 0.5f, Box.y + Box.h - HandleSize * 0.5f, HandleSize, HandleSize};
			Handle.Draw(ColorRGBA(1.0f, 0.66f, 0.66f, 0.98f * Alpha), IGraphics::CORNER_ALL, 2.0f);
		}

		if(RightPressed && Hovered)
		{
			m_ContextElement = i;
			m_ContextPos = Mouse;
			m_ContextOpen = true;
			m_Selected = i;
			Locate(i);
		}
		else if(Pressed && Hovered && m_ContextOpen)
		{
			m_ContextOpen = false;
		}
		else if(Pressed && Hovered && m_PickMode == 0)
		{
			if(Selected)
			{
				const bool OnHandle = Mouse.x > Box.x + Box.w - 12.0f && Mouse.y > Box.y + Box.h - 12.0f;
				m_DragMode = OnHandle ? 2 : 1;
				m_DragStartMouse = Mouse;
				m_DragLastMouse = Mouse;
				m_DragStartOffsetX = m_aElements[i].m_OffsetX;
				m_DragStartOffsetY = m_aElements[i].m_OffsetY;
				m_DragStartScale = m_aElements[i].m_Scale;
				m_DragStartWidth = m_aRects[i].w;
			}
			else
			{
				// Selecting and moving is one gesture: a fresh element follows the
				// pointer immediately instead of needing a second click.
				m_Selected = i;
				m_DragMode = 1;
				m_DragStartMouse = Mouse;
				m_DragLastMouse = Mouse;
				m_DragStartOffsetX = m_aElements[i].m_OffsetX;
				m_DragStartOffsetY = m_aElements[i].m_OffsetY;
				m_DragStartScale = m_aElements[i].m_Scale;
				m_DragStartWidth = m_aRects[i].w;
			}
		}

		if((Selected || Hovered) && !m_ContextOpen)
		{
			char aLabel[96];
			str_format(aLabel, sizeof(aLabel), "%s  %d%%", s_apElementNames[i], m_aElements[i].m_Scale);
			CUIRect Label = {Box.x, Box.y > Screen.y + 12.0f ? Box.y - 11.0f : Box.y + 1.0f, std::max(100.0f, Box.w), 10.0f};
			CUIRect Backing = Label;
			Backing.w = std::min(Backing.w, 90.0f);
			Backing.Draw(ColorRGBA(0.03f, 0.01f, 0.02f, 0.72f * Alpha), IGraphics::CORNER_ALL, 3.0f);
			PanelText(pUi, Label, aLabel, 6.5f, TEXTALIGN_ML, 0.92f * Alpha);
		}
	}

	if(Drawn == 0 && Alpha > 0.5f)
	{
		CUIRect Hint = {Screen.x + 20.0f, Screen.y + 60.0f, Screen.w - 40.0f, 20.0f};
		PanelText(pUi, Hint, Localize("Join a server to drag the live HUD. Look, anchor and size still work offline."), 8.0f, TEXTALIGN_MC, 0.45f);
	}

	if(m_PickMode != 0)
	{
		CUIRect Hint = {Screen.x, Screen.y + 8.0f, Screen.w, 16.0f};
		PanelText(pUi, Hint, m_PickMode == 1 ? Localize("Click the element to anchor to") : Localize("Click the element to connect to"), 9.0f, TEXTALIGN_MC, 0.9f);
	}

	if(m_DragMode != 0 && IsFresh(m_Selected))
	{
		const vec2 Delta = Mouse - m_DragStartMouse;
		const vec2 Step = Mouse - m_DragLastMouse;
		m_DragLastMouse = Mouse;
		if(m_DragMode == 1)
		{
			const float OldX = m_aElements[m_Selected].m_OffsetX;
			const float OldY = m_aElements[m_Selected].m_OffsetY;
			const float NewX = std::clamp(SnapValue(m_DragStartOffsetX + Delta.x / Scale), -2000.0f, 2000.0f);
			const float NewY = std::clamp(SnapValue(m_DragStartOffsetY + Delta.y / Scale), -2000.0f, 2000.0f);
			m_aElements[m_Selected].m_OffsetX = NewX;
			m_aElements[m_Selected].m_OffsetY = NewY;
			MoveAnchored(m_Selected, NewX - OldX, NewY - OldY);
			// A short lean into the drag: the background and the outline rock a
			// little, then settle back once the element is dropped.
			CAnimations::SetSpring(m_aRock[m_Selected], std::clamp(Step.x * 0.0018f, -0.075f, 0.075f), UiAnim::ESpringPreset::SNAPPY);
		}
		else
		{
			const CUIRect &Hud = m_aRects[m_Selected];
			const float StartWidth = std::max(4.0f, m_DragStartWidth);
			const float Factor = std::clamp(((Mouse.x - Screen.x) / Scale - Hud.x) / StartWidth, 0.5f, 2.5f);
			m_aElements[m_Selected].m_Scale = std::clamp((int)std::lround(m_DragStartScale * Factor / 5.0f) * 5, 50, 250);
			CAnimations::SetSpring(m_aRock[m_Selected], std::clamp(Step.x * 0.0012f, -0.05f, 0.05f), UiAnim::ESpringPreset::SNAPPY);
		}
		if(!Held)
		{
			m_DragMode = 0;
			if(MotionEnabled())
				m_aRock[m_Selected].SetTarget(0.0f);
			else
				m_aRock[m_Selected].Snap(0.0f);
			Save();
		}
	}
	else if(m_DragMode != 0)
	{
		m_DragMode = 0;
		if(MotionEnabled())
			m_aRock[m_Selected].SetTarget(0.0f);
		else
			m_aRock[m_Selected].Snap(0.0f);
	}
}

void CHudEditor::DrawLocator(CUi *pUi, const CUIRect &Screen, float Alpha)
{
	if(m_LocateElement < 0 || m_LocateElement >= Count())
		return;
	const float Age = (float)(NowSeconds() - m_LocateStart);
	const float Duration = 2.2f;
	if(Age > Duration)
	{
		m_LocateElement = -1;
		return;
	}
	const bool Motion = MotionEnabled();
	const float Fade = Motion ? 1.0f - std::clamp((Age - Duration * 0.6f) / (Duration * 0.4f), 0.0f, 1.0f) : 1.0f;
	const float Pulse = Motion ? 0.5f + 0.5f * std::sin(Age * 11.0f) : 0.65f;
	const float Scale = HudToUi(Screen);
	const int Element = m_LocateElement;

	CUIRect Box;
	bool OnScreen = true;
	if(m_aHasRect[Element])
	{
		const CUIRect &Hud = m_aRects[Element];
		Box = CUIRect{Screen.x + Hud.x * Scale, Screen.y + Hud.y * Scale, std::max(8.0f, Hud.w * Scale), std::max(8.0f, Hud.h * Scale)};
		// Off-screen elements still get a marker at the nearest screen edge.
		const float Margin = 22.0f;
		const bool Outside = Box.x + Box.w < Screen.x || Box.x > Screen.x + Screen.w || Box.y + Box.h < Screen.y || Box.y > Screen.y + Screen.h;
		if(Outside || Box.w <= 0.0f || Box.h <= 0.0f)
		{
			OnScreen = false;
			const vec2 Center(Box.x + Box.w * 0.5f, Box.y + Box.h * 0.5f);
			const vec2 ScreenCenter = Screen.Center();
			vec2 Dir = Center - ScreenCenter;
			if(length(Dir) < 1.0f)
				Dir = vec2(1.0f, 0.0f);
			Dir = normalize(Dir);
			const float HalfW = Screen.w * 0.5f - Margin;
			const float HalfH = Screen.h * 0.5f - Margin;
			const float T = std::min(std::abs(HalfW / (std::abs(Dir.x) > 0.001f ? Dir.x : 0.001f)), std::abs(HalfH / (std::abs(Dir.y) > 0.001f ? Dir.y : 0.001f)));
			Box = CUIRect{ScreenCenter.x + Dir.x * T - 9.0f, ScreenCenter.y + Dir.y * T - 9.0f, 18.0f, 18.0f};
		}
	}
	else
	{
		OnScreen = false;
		Box = CUIRect{Screen.Center().x - 9.0f, Screen.Center().y - 9.0f, 18.0f, 18.0f};
	}

	Box.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, (0.10f + 0.16f * Pulse) * Fade), IGraphics::CORNER_ALL, 6.0f);
	Outline(Box, ColorRGBA(1.0f, 0.55f, 0.58f, (0.55f + 0.40f * Pulse) * Fade), 1.6f);

	CUIRect Label = Box;
	Label.h = 12.0f;
	Label.y = Box.y - 14.0f;
	if(Label.y < Screen.y)
		Label.y = Box.y + Box.h + 2.0f;
	Label.w = std::max(150.0f, Box.w + 60.0f);
	Label.x = std::clamp(Box.Center().x - Label.w * 0.5f, Screen.x + 4.0f, Screen.x + Screen.w - Label.w - 4.0f);
	CUIRect Backing = Label;
	Backing.Draw(ColorRGBA(0.03f, 0.01f, 0.02f, 0.82f * Fade), IGraphics::CORNER_ALL, 4.0f);
	char aBuf[96];
	str_format(aBuf, sizeof(aBuf), OnScreen ? "%s" : "%s (off-screen)", s_apElementNames[Element]);
	PanelText(pUi, Label, aBuf, 7.5f, TEXTALIGN_MC, 0.95f * Fade);
}

void CHudEditor::DrawContextOverlay(CUi *pUi, const CUIRect &Screen, float Alpha)
{
	if(!m_ContextOpen || m_ContextElement < 0 || m_ContextElement >= Count())
		return;
	const float Reveal = std::clamp(m_ContextAnim.Value(), 0.0f, 1.0f) * Alpha;
	if(Reveal <= 0.01f)
		return;

	const vec2 Mouse = pUi->MousePos();
	SFeXHudElement &Element = m_aElements[m_ContextElement];

	const float Width = 246.0f;
	const float Height = 292.0f;
	CUIRect Card;
	Card.w = Width * (0.94f + 0.06f * Reveal);
	Card.h = Height * (0.94f + 0.06f * Reveal);
	Card.x = std::clamp(m_ContextPos.x + 8.0f, Screen.x + 8.0f, Screen.x + Screen.w - Width - 8.0f);
	Card.y = std::clamp(m_ContextPos.y + 8.0f, Screen.y + 8.0f, Screen.y + Screen.h - Height - 8.0f);

	CUIRect Shadow = Card;
	Shadow.x -= 2.0f;
	Shadow.y += 3.0f;
	Shadow.w += 4.0f;
	Shadow.h += 4.0f;
	Shadow.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.35f * Reveal), IGraphics::CORNER_ALL, 12.0f);
	pUi->RenderFeXGlass(Card, 10.0f, EUiGlassSurface::PANEL, false, -1, Reveal);
	Card.Draw(ColorRGBA(0.05f, 0.01f, 0.03f, 0.55f * Reveal), IGraphics::CORNER_ALL, 10.0f);
	Card.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.10f * Reveal), IGraphics::CORNER_T, 10.0f);

	CUIRect Content = Card;
	Content.Margin(9.0f, &Content);

	CUIRect Header, Row, Meta;
	Content.HSplitTop(16.0f, &Header, &Content);
	Content.HSplitTop(4.0f, nullptr, &Content);
	PanelText(pUi, Header, s_apElementNames[m_ContextElement], 8.5f, TEXTALIGN_ML, 0.96f * Reveal);

	// Quick actions: locate, hide, close.
	{
		Content.HSplitTop(18.0f, &Row, &Content);
		Content.HSplitTop(5.0f, nullptr, &Content);
		CUIRect LocateButton, HideButton, CloseButton;
		Row.VSplitLeft(74.0f, &LocateButton, &Row);
		Row.VSplitLeft(4.0f, nullptr, &Row);
		Row.VSplitLeft(66.0f, &HideButton, &Row);
		Row.VSplitLeft(4.0f, nullptr, &Row);
		CloseButton = Row;
		if(DoSmallButton(pUi, &m_ContextLocate, LocateButton, FontIcon::MAGNIFYING_GLASS, Localize("Locate")))
			Locate(m_ContextElement);
		if(DoSmallButton(pUi, &m_ContextHide, HideButton, Element.m_Visible ? FontIcon::EYE_SLASH : FontIcon::EYE, Element.m_Visible ? Localize("Hide") : Localize("Show")))
		{
			Element.m_Visible = !Element.m_Visible;
			Save();
		}
		if(DoSmallButton(pUi, &m_ContextClose, CloseButton, FontIcon::XMARK, nullptr))
			m_ContextOpen = false;
	}

	// Background mode.
	Content.HSplitTop(12.0f, &Meta, &Content);
	PanelText(pUi, Meta, Localize("BACKGROUND"), 6.0f, TEXTALIGN_ML, 0.38f * Reveal);
	Content.HSplitTop(2.0f, nullptr, &Content);
	{
		Content.HSplitTop(18.0f, &Row, &Content);
		Content.HSplitTop(5.0f, nullptr, &Content);
		const float Gap = 3.0f;
		const float ButtonWidth = (Row.w - Gap * 3.0f) / 4.0f;
		for(int i = 0; i < 4; i++)
		{
			CUIRect Choice;
			Row.VSplitLeft(ButtonWidth, &Choice, &Row);
			if(i < 3)
				Row.VSplitLeft(Gap, nullptr, &Row);
			if(DoSmallButton(pUi, &m_aBackgroundButtons[i], Choice, nullptr, BackgroundName(i), Element.m_Background == i))
			{
				Element.m_Background = i;
				SaveStyle();
			}
		}
	}

	// Colour swatches.
	{
		CUIRect BgLabel, FgLabel;
		Content.HSplitTop(11.0f, &BgLabel, &Content);
		PanelText(pUi, BgLabel, Localize("BACKGROUND COLOUR"), 6.0f, TEXTALIGN_ML, 0.38f * Reveal);
		Content.HSplitTop(2.0f, nullptr, &Content);
		Content.HSplitTop(16.0f, &Row, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		const float Gap = 3.0f;
		const float SwatchWidth = (Row.w - Gap * 7.0f) / 8.0f;
		for(int i = 0; i < 8; i++)
		{
			CUIRect Swatch;
			Row.VSplitLeft(SwatchWidth, &Swatch, &Row);
			if(i < 7)
				Row.VSplitLeft(Gap, nullptr, &Row);
			const bool Active = Element.m_BackgroundColor == s_aBackgroundSwatches[i];
			const ColorHSLA SwatchColor(s_aBackgroundSwatches[i], true);
			Swatch.Draw(color_cast<ColorRGBA>(SwatchColor), IGraphics::CORNER_ALL, 3.0f);
			if(Active)
			{
				// A rounded ring plus a centre dot marks the choice without leaving
				// white square corners around a rounded swatch.
				const ColorRGBA Marker = SwatchColor.l > 0.55f ? ColorRGBA(0.0f, 0.0f, 0.0f, 0.92f * Reveal) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Reveal);
				float aRadii[4];
				RoundedCorners(3.0f, aRadii);
				FeXHudStyle::RoundedOutline(pUi->Graphics(), Swatch, aRadii, Marker, 1.4f);
				CUIRect Dot = {Swatch.Center().x - 2.0f, Swatch.Center().y - 2.0f, 4.0f, 4.0f};
				Dot.Draw(Marker, IGraphics::CORNER_ALL, 2.0f);
			}
			if(pUi->DoButtonLogic(&m_aBackgroundSwatches[i], 0, &Swatch, BUTTONFLAG_LEFT))
			{
				Element.m_BackgroundColor = s_aBackgroundSwatches[i];
				SaveStyle();
			}
		}

		Content.HSplitTop(11.0f, &FgLabel, &Content);
		PanelText(pUi, FgLabel, Localize("TEXT COLOUR"), 6.0f, TEXTALIGN_ML, 0.38f * Reveal);
		Content.HSplitTop(2.0f, nullptr, &Content);
		Content.HSplitTop(16.0f, &Row, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		for(int i = 0; i < 8; i++)
		{
			CUIRect Swatch;
			Row.VSplitLeft(SwatchWidth, &Swatch, &Row);
			if(i < 7)
				Row.VSplitLeft(Gap, nullptr, &Row);
			const bool Active = Element.m_TextColor == s_aTextSwatches[i];
			const ColorHSLA SwatchColor(s_aTextSwatches[i], true);
			Swatch.Draw(color_cast<ColorRGBA>(SwatchColor), IGraphics::CORNER_ALL, 3.0f);
			if(Active)
			{
				const ColorRGBA Marker = SwatchColor.l > 0.55f ? ColorRGBA(0.0f, 0.0f, 0.0f, 0.92f * Reveal) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Reveal);
				float aRadii[4];
				RoundedCorners(3.0f, aRadii);
				FeXHudStyle::RoundedOutline(pUi->Graphics(), Swatch, aRadii, Marker, 1.4f);
				CUIRect Dot = {Swatch.Center().x - 2.0f, Swatch.Center().y - 2.0f, 4.0f, 4.0f};
				Dot.Draw(Marker, IGraphics::CORNER_ALL, 2.0f);
			}
			if(pUi->DoButtonLogic(&m_aTextSwatches[i], 0, &Swatch, BUTTONFLAG_LEFT))
			{
				Element.m_TextColor = s_aTextSwatches[i];
				SaveStyle();
			}
		}
	}

	// Shape.
	{
		CUIRect OpacityRow, RoundingRow, PaddingRow;
		Content.HSplitTop(18.0f, &OpacityRow, &Content);
		Content.HSplitTop(2.0f, nullptr, &Content);
		Content.HSplitTop(18.0f, &RoundingRow, &Content);
		Content.HSplitTop(2.0f, nullptr, &Content);
		Content.HSplitTop(18.0f, &PaddingRow, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);
		const int BeforeOpacity = Element.m_Opacity;
		const int BeforeRounding = Element.m_Rounding;
		const int BeforePadding = Element.m_Padding;
		DoStepper(pUi, &m_OpacityMinus, &m_OpacityPlus, OpacityRow, Localize("Opacity"), &Element.m_Opacity, 0, 100, 10);
		DoStepper(pUi, &m_RoundingMinus, &m_RoundingPlus, RoundingRow, Localize("Rounding"), &Element.m_Rounding, 0, 24, 2);
		DoStepper(pUi, &m_PaddingMinus, &m_PaddingPlus, PaddingRow, Localize("Padding"), &Element.m_Padding, -12, 16, 2);
		if(Element.m_Opacity != BeforeOpacity || Element.m_Rounding != BeforeRounding || Element.m_Padding != BeforePadding)
			SaveStyle();
	}

	// Anchoring and linking.
	{
		Content.HSplitTop(18.0f, &Row, &Content);
		Content.HSplitTop(5.0f, nullptr, &Content);
		CUIRect AnchorButton, LinkButton;
		Row.VSplitMid(&AnchorButton, &LinkButton, 4.0f);
		if(DoSmallButton(pUi, &m_ContextAnchor, AnchorButton, FontIcon::ARROWS_LEFT_RIGHT, Localize("Anchor"), Element.m_AnchorTo >= 0))
		{
			m_PickMode = 1;
			m_PickSource = m_ContextElement;
			m_ContextOpen = false;
		}
		if(DoSmallButton(pUi, &m_ContextLink, LinkButton, FontIcon::ARROWS_LEFT_RIGHT, Localize("Connect"), Element.m_LinkTo >= 0))
		{
			m_PickMode = 2;
			m_PickSource = m_ContextElement;
			m_ContextOpen = false;
		}
	}

	{
		Content.HSplitTop(18.0f, &Row, &Content);
		CUIRect UnlinkButton, ResetButton;
		Row.VSplitMid(&UnlinkButton, &ResetButton, 4.0f);
		if(DoSmallButton(pUi, &m_ContextUnlink, UnlinkButton, FontIcon::XMARK, Localize("Unlink")))
		{
			// The link may be stored on either side, so clear both directions.
			for(int i = 0; i < Count(); i++)
				if(m_aElements[i].m_LinkTo == m_ContextElement)
					m_aElements[i].m_LinkTo = -1;
			Element.m_LinkTo = -1;
			Element.m_AnchorTo = -1;
			Save();
		}
		if(DoSmallButton(pUi, &m_ContextReset, ResetButton, FontIcon::ARROW_ROTATE_LEFT, Localize("Reset")))
			ResetElement((EFeXHudElement)m_ContextElement);
	}

	// Clicking outside dismisses the card, but the click must not start a drag
	// on the element underneath.
	if(pUi->MouseButtonClicked(0) && !Contains(Card, Mouse))
		m_ContextOpen = false;
}

void CHudEditor::RenderPanel(CUi *pUi)
{
	const float Open = m_OpenAnim.Value();
	if(Open <= 0.001f)
		return;

	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	const float WidgetScale = 0.94f + 0.06f * Open;
	const float Width = 620.0f * WidgetScale, Height = 430.0f * WidgetScale;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Open) * 12.0f, Width, Height};

	// The grid sits behind the live HUD, uncovered around the pointer only.
	DrawGrid(pUi, Screen, Open);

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
		Header.VSplitRight(250.0f, &Title, &Hint);
		CenterIn(Mark, 20.0f, 20.0f);
		Mark.Draw(ColorRGBA(0.95f, 0.17f, 0.20f, 0.92f), IGraphics::CORNER_ALL, 6.0f);
		PanelText(pUi, Mark, "H", 11.0f, TEXTALIGN_MC, 1.0f);
		PanelText(pUi, Title, Localize("HUD editor"), 11.0f, TEXTALIGN_ML, 0.95f);
		PanelText(pUi, Hint, Localize("Drag, right-click for settings, corner to resize"), 6.5f, TEXTALIGN_MR, 0.45f);

		CenterIn(Close, 18.0f, 18.0f);
		const bool CloseHot = pUi->HotItem() == &m_CloseButton;
		Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, CloseHot ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		if(pUi->DoButtonLogic(&m_CloseButton, 0, &Close, BUTTONFLAG_LEFT))
			ClosePanel();
	}

	CUIRect List, Side;
	Body.VSplitLeft(300.0f, &List, &Side);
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
		Params.m_ScrollbarThickness = 6.0f;
		Params.m_ScrollbarMargin = 2.0f;
		Params.m_SliderMinSize = 10.0f;
		Params.m_RailBgColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.06f);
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

			char aName[80];
			if(m_aElements[i].m_AnchorTo >= 0)
			{
				str_format(aName, sizeof(aName), "%s  [a]", s_apElementNames[i]);
			}
			else if(m_aElements[i].m_LinkTo >= 0)
			{
				str_format(aName, sizeof(aName), "%s  [c]", s_apElementNames[i]);
			}
			else
			{
				str_copy(aName, s_apElementNames[i]);
			}
			PanelText(pUi, Name, aName, 7.0f, TEXTALIGN_ML, Visible ? (Selected ? 0.98f : 0.72f) : 0.32f);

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
			if(Contains(Row, pUi->MousePos()) && pUi->MouseButtonClicked(1))
			{
				m_Selected = i;
				m_ContextElement = i;
				m_ContextPos = pUi->MousePos();
				m_ContextOpen = true;
				Locate(i);
			}
		}
		m_ListScroll.End();
	}

	// ---------------------------------------------------------------- controls
	{
		CUIRect SelectedCard, Meta;
		Side.HSplitTop(44.0f, &SelectedCard, &Side);
		Side.HSplitTop(6.0f, nullptr, &Side);
		SelectedCard.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.24f), IGraphics::CORNER_ALL, 6.0f);
		SelectedCard.Margin(7.0f, &SelectedCard);
		SelectedCard.HSplitTop(14.0f, &Meta, &SelectedCard);
		PanelText(pUi, Meta, s_apElementNames[m_Selected], 8.5f, TEXTALIGN_ML, 0.92f);
		char aMeta[96];
		str_format(aMeta, sizeof(aMeta), Localize("x %.0f   y %.0f   %d%%"), m_aElements[m_Selected].m_OffsetX, m_aElements[m_Selected].m_OffsetY, m_aElements[m_Selected].m_Scale);
		PanelText(pUi, SelectedCard, aMeta, 7.0f, TEXTALIGN_ML, 0.48f);

		CUIRect ScaleRow;
		Side.HSplitTop(18.0f, &ScaleRow, &Side);
		Side.HSplitTop(5.0f, nullptr, &Side);
		DoStepper(pUi, &m_aScaleMinus[m_Selected], &m_aScalePlus[m_Selected], ScaleRow, Localize("Size"), &m_aElements[m_Selected].m_Scale, 50, 250);

		CUIRect AnchorRow, LinkRow;
		Side.HSplitTop(18.0f, &AnchorRow, &Side);
		Side.HSplitTop(4.0f, nullptr, &Side);
		Side.HSplitTop(18.0f, &LinkRow, &Side);
		Side.HSplitTop(6.0f, nullptr, &Side);
		char aAnchor[64], aLink[64];
		str_format(aAnchor, sizeof(aAnchor), Localize("Anchor: %s"), m_aElements[m_Selected].m_AnchorTo >= 0 ? s_apElementNames[m_aElements[m_Selected].m_AnchorTo] : Localize("none"));
		str_format(aLink, sizeof(aLink), Localize("Connect: %s"), m_aElements[m_Selected].m_LinkTo >= 0 ? s_apElementNames[m_aElements[m_Selected].m_LinkTo] : Localize("none"));
		if(DoSmallButton(pUi, &m_AnchorButton, AnchorRow, FontIcon::ARROWS_LEFT_RIGHT, aAnchor, m_aElements[m_Selected].m_AnchorTo >= 0))
		{
			m_PickMode = 1;
			m_PickSource = m_Selected;
		}
		if(DoSmallButton(pUi, &m_LinkButton, LinkRow, FontIcon::ARROWS_LEFT_RIGHT, aLink, m_aElements[m_Selected].m_LinkTo >= 0))
		{
			m_PickMode = 2;
			m_PickSource = m_Selected;
		}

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
		Side.HSplitTop(52.0f, &Note, &Side);
		PanelText(pUi, Note, Localize("Right-click an element for its background, colours and rounding. Anchored elements follow the one they point at; connected elements fuse their rounding."), 6.5f, TEXTALIGN_ML, 0.38f);
	}

	{
		CUIRect Hint = {Panel.x + 14.0f, Panel.y + Panel.h - 16.0f, Panel.w - 28.0f, 10.0f};
		PanelText(pUi, Hint, Localize("F2 or Escape closes · right-click for settings · drag an outlined element to move it · changes save immediately"), 6.5f, TEXTALIGN_ML, 0.35f);
	}

	DrawContextOverlay(pUi, Screen, Open);
	DrawLocator(pUi, Screen, Open);
}
