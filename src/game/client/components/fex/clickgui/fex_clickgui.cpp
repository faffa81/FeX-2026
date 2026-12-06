// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "fex_clickgui.h"

#include <base/time.h>

#include <game/client/components/fex/passwords.h>
#include <game/client/gameclient.h>

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/textrender.h>

#include <game/client/ui_anim.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>

namespace
{
	// The panel is sized relative to the 600-unit UI space, so it keeps the same
	// proportions at every resolution instead of filling the screen.
	constexpr float PANEL_WIDTH_RATIO = 0.60f;
	constexpr float PANEL_HEIGHT_RATIO = 0.70f;
	constexpr float PANEL_MIN_WIDTH = 500.0f;
	constexpr float PANEL_MIN_HEIGHT = 340.0f;
	constexpr float PANEL_MAX_WIDTH = 720.0f;
	constexpr float PANEL_MAX_HEIGHT = 470.0f;
	constexpr float PANEL_MARGIN = 32.0f;

	constexpr float HEADER_HEIGHT = 60.0f;
	constexpr float FOOTER_HEIGHT = 26.0f;
	constexpr float RAIL_WIDTH = 152.0f;
	constexpr float ROW_GAP = 6.0f;

	// Entries of the header menu, in drawing order.
	enum
	{
		MENU_ITEM_SETTINGS = 0,
		MENU_ITEM_QUICKACTIONS,
		MENU_ITEM_PASSWORDS,
		MENU_ITEM_BINDS,
		MENU_ITEM_DISCORD,
		MENU_ITEM_GITHUB,
		MENU_ITEM_CHANGELOG,
		MENU_ITEM_CLOSE,
		NUM_MENU_ITEMS,
	};

	ColorRGBA Red() { return ColorRGBA(0.91f, 0.16f, 0.22f, 1.0f); }
	ColorRGBA RedDeep() { return ColorRGBA(0.52f, 0.04f, 0.10f, 1.0f); }

	SFeXText TextStyle(ColorRGBA Color, float Size, int Align, float MaxWidth = -1.0f, bool Ellipsis = false)
	{
		SFeXText Style;
		Style.Color = Color;
		Style.Size = Size;
		Style.Align = Align;
		if(MaxWidth > 0.0f)
		{
			Style.MaxWidth = MaxWidth;
			Style.Ellipsis = Ellipsis;
		}
		return Style;
	}

	SFeXText GlassStyle(ColorRGBA Color, float Size, int Align, ETextGlassStyle Glass, float Strength = 1.0f)
	{
		SFeXText Style;
		Style.Color = Color;
		Style.Size = Size;
		Style.Align = Align;
		Style.Glass = Glass;
		Style.GlassStrength = Strength;
		return Style;
	}

	float OpenAmount(const void *pId, bool Open)
	{
		CAnimator &Animator = CAnimations::Animator(pId);
		Animator.Reveal(Open ? 1.0f : 0.0f);
		if(CAnimations::ReducedMotion() || CAnimations::Off())
			return Open ? 1.0f : 0.0f;
		return std::clamp(Animator.RevealValue(), 0.0f, 1.0f);
	}

	/**
	 * Horizontal inset of a rounded rectangle's outline at height `Y`.
	 *
	 * The scissor only knows rectangles, so an overlay that spans the panel
	 * paints over the glass corner arcs and reads as square corners. Insetting
	 * each row by the arc's own curve keeps the overlay inside the rounded shape.
	 */
	float RoundedInset(float Y, float Top, float Bottom, float Radius)
	{
		float Inset = 0.0f;
		const float FromTop = Y - Top;
		if(FromTop < Radius)
		{
			const float Arm = Radius - std::max(0.0f, FromTop);
			Inset = std::max(Inset, Radius - std::sqrt(std::max(0.0f, Radius * Radius - Arm * Arm)));
		}
		const float FromBottom = Bottom - Y;
		if(FromBottom < Radius)
		{
			const float Arm = Radius - std::max(0.0f, FromBottom);
			Inset = std::max(Inset, Radius - std::sqrt(std::max(0.0f, Radius * Radius - Arm * Arm)));
		}
		return Inset;
	}

	/**
	 * The default ClickGUI look: a red gradient that drifts.
	 *
	 * The wash and the travelling sheen are painted row by row, each row inset by
	 * the panel's corner arcs, so nothing is painted outside the rounded glass.
	 * Clipping one panel-sized rectangle instead would square off the top left
	 * and top right corners.
	 */
	void DrawDynamicGradient(CFeXUi &Ui, const SFeXRect &Panel, float Rounding, float Reveal, float Time)
	{
		IGraphics *pGraphics = Ui.Graphics();
		if(pGraphics == nullptr || Reveal <= 0.001f)
			return;

		const bool Dynamics = g_Config.m_FexClickGuiDynamics != 0 && CAnimations::Enabled() && !CAnimations::ReducedMotion() && !CAnimations::Off();
		const float Radius = std::clamp(Rounding, 0.0f, std::min(Panel.w, Panel.h) * 0.5f);

		SFeXRect Lower = Panel;
		SFeXRect Upper = Lower.TakeTop(Panel.h * 0.58f);
		Ui.Fill(Upper, ColorRGBA(Red().r, Red().g, Red().b, 0.16f * Reveal), Rounding, IGraphics::CORNER_T);
		Ui.Fill(Lower, ColorRGBA(RedDeep().r, RedDeep().g, RedDeep().b, 0.12f * Reveal), Rounding, IGraphics::CORNER_B);

		// A soft red wash across the top that breathes slowly, and one slanted
		// sheen that travels across the panel every few seconds.
		const float Pulse = Dynamics ? 0.5f + 0.5f * std::sin(Time * 0.9f) : 0.5f;
		const float WashHeight = Panel.h * 0.40f;
		const float Phase = Dynamics ? (float)std::fmod(Time * 0.18f, 1.0f) : 0.0f;
		const float BandWidth = Panel.w * 0.30f;
		const float Skew = Panel.h * 0.55f;
		const float SheenX = Panel.x - BandWidth + (Panel.w + BandWidth * 2.0f) * Phase;

		pGraphics->TextureClear();
		pGraphics->QuadsBegin();

		auto DrawRow = [&](float XA, float XB, float YA, float YB, const ColorRGBA &Left, const ColorRGBA &Right) {
			if(XB - XA < 0.05f || YB - YA < 0.01f)
				return;
			pGraphics->SetColor4(Left, Right, Left, Right);
			const IGraphics::CFreeformItem Item(XA, YA, XB, YA, XA, YB, XB, YB);
			pGraphics->QuadsDrawFreeform(&Item, 1);
		};

		const float Bottom = Panel.Bottom();
		for(float Y = Panel.y; Y < Bottom - 0.01f;)
		{
			// One pixel rows inside the corner arcs, where the inset changes from
			// row to row, and four pixel rows everywhere else.
			const bool InCorner = Y < Panel.y + Radius || Y > Bottom - Radius;
			const float Step = std::min(InCorner ? 1.0f : 4.0f, Bottom - Y);
			const float Y1 = Y + Step;
			const float MidY = Y + Step * 0.5f;
			const float Inset = std::max(RoundedInset(Y, Panel.y, Bottom, Radius), RoundedInset(Y1, Panel.y, Bottom, Radius));
			const float XA = Panel.x + Inset;
			const float XB = Panel.Right() - Inset;

			const float WashT = WashHeight > 0.0f ? (MidY - Panel.y) / WashHeight : 1.0f;
			if(WashT < 1.0f)
			{
				const ColorRGBA Wash(Red().r, Red().g, Red().b, 0.075f * (1.0f - WashT) * (0.85f + 0.15f * Pulse) * Reveal);
				DrawRow(XA, XB, Y, Y1, Wash, Wash);
			}

			if(Dynamics)
			{
				const float RowT = std::clamp((MidY - Panel.y) / std::max(1.0f, Panel.h), 0.0f, 1.0f);
				const float SheenLeft = SheenX - Skew * RowT;
				const float SheenRight = SheenLeft + BandWidth * 0.7f;
				const float From = std::max(XA, SheenLeft);
				const float To = std::min(XB, SheenRight);
				if(To > From)
				{
					// The sheen is a soft horizontal ramp, so a clipped end keeps the
					// alpha it would have had at that point.
					const float Span = std::max(0.001f, SheenRight - SheenLeft);
					const float Peak = 0.055f + (0.02f - 0.055f) * RowT;
					const ColorRGBA FromColor(1.0f, 1.0f, 1.0f, Peak * std::clamp((From - SheenLeft) / Span, 0.0f, 1.0f) * Reveal);
					const ColorRGBA ToColor(1.0f, 1.0f, 1.0f, Peak * std::clamp((To - SheenLeft) / Span, 0.0f, 1.0f) * Reveal);
					DrawRow(From, To, Y, Y1, FromColor, ToColor);
				}
			}

			Y = Y1;
		}

		pGraphics->QuadsEnd();

		// One lit hairline on top, like the glass cards.
		Ui.Fill(SFeXRect(Panel.x + Rounding, Panel.y, std::max(0.0f, Panel.w - 2.0f * Rounding), 1.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.22f * Reveal));
	}

	void DrawChevron(CFeXUi &Ui, const SFeXRect &Rect, bool Open, ColorRGBA Color)
	{
		Ui.Icon(Rect, Open ? FontIcon::CHEVRON_DOWN : FontIcon::CHEVRON_RIGHT, std::min(Rect.h, 9.0f), Color);
	}
} // namespace

void CFeXClickGui::SyncConfig()
{
	if(g_Config.m_FexClickGui != 0)
		Open();
	else
		Close();
}

void CFeXClickGui::Open()
{
	if(m_Open)
		return;
	m_Open = true;
	g_Config.m_FexClickGui = 1;
	m_Ui.ResetScroll();
	// Restart the reveal so a reopened panel fades in again instead of popping.
	CAnimations::Reset(&m_CloseButton, 0.0f);
	if(!m_Initialised)
	{
		for(int i = 0; i < FeXModules::Count(); i++)
			m_aModuleOpen[i] = FeXModules::Get(i).m_DefaultExpanded;
		m_Initialised = true;
	}
}

void CFeXClickGui::Toggle()
{
	if(m_Open)
		Close();
	else
		Open();
}

void CFeXClickGui::Close()
{
	if(!m_Open)
		return;
	m_Open = false;
	m_MenuOpen = false;
	g_Config.m_FexClickGui = 0;
	m_Search.Clear();
	m_Search.Deactivate();
}

bool CFeXClickGui::IsAnimating()
{
	// Only the close animation: while the panel is open, IsOpen() already
	// tells the menu to keep drawing it.
	return !m_Open && CAnimations::Animator(&m_CloseButton).RevealValue() > 0.001f;
}

bool CFeXClickGui::ConsumeOpenSettingsRequest()
{
	const bool Requested = m_OpenSettingsRequested;
	m_OpenSettingsRequested = false;
	return Requested;
}

bool CFeXClickGui::ConsumeOpenDuelRequest()
{
	const bool Requested = m_OpenDuelRequested;
	m_OpenDuelRequested = false;
	return Requested;
}

bool CFeXClickGui::ConsumeOpenHudEditorRequest()
{
	const bool Requested = m_OpenHudEditorRequested;
	m_OpenHudEditorRequested = false;
	return Requested;
}

bool CFeXClickGui::ConsumeOpenQuickActionsRequest()
{
	const bool Requested = m_OpenQuickActionsRequested;
	m_OpenQuickActionsRequested = false;
	return Requested;
}

const char *CFeXClickGui::BindActionName(int Action) const
{
	switch(Action)
	{
	case BIND_TOGGLE_GUI: return Localize("Toggle ClickGUI");
	case BIND_PASSWORDS: return Localize("Password manager");
	case BIND_QUICK_ACTIONS: return Localize("Quick actions");
	case BIND_HUD_EDITOR: return Localize("HUD editor");
	case BIND_DUEL: return Localize("1v1 panel");
	default: return "";
	}
}

void CFeXClickGui::LoadBinds()
{
	for(int &Key : m_aBindKeys)
		Key = 0;
	char aBuf[512];
	str_copy(aBuf, g_Config.m_FexClickGuiBinds);
	char *pEntry = aBuf;
	while(pEntry && *pEntry)
	{
		char *pNext = const_cast<char *>(str_find(pEntry, ";"));
		if(pNext)
			*pNext++ = '\0';
		int Action = -1, Key = 0;
		if(sscanf(pEntry, "%d:%d", &Action, &Key) == 2 && Action >= 0 && Action < BIND_NUM)
			m_aBindKeys[Action] = Key;
		pEntry = pNext;
	}
}

void CFeXClickGui::SaveBinds() const
{
	char aBuf[512] = "";
	int Length = 0;
	for(int i = 0; i < BIND_NUM; i++)
	{
		if(m_aBindKeys[i] == 0)
			continue;
		const int Written = str_format(aBuf + Length, sizeof(aBuf) - Length, "%d:%d;", i, m_aBindKeys[i]);
		if(Written <= 0 || Length + Written >= (int)sizeof(aBuf))
			break;
		Length += Written;
	}
	str_copy(g_Config.m_FexClickGuiBinds, aBuf);
}

bool CFeXClickGui::OnKeyPressed(int Key)
{
	if(!m_BindsLoaded)
	{
		LoadBinds();
		m_BindsLoaded = true;
	}
	if(m_BindCapture >= 0)
	{
		if(Key != KEY_ESCAPE)
			m_aBindKeys[m_BindCapture] = Key;
		m_BindCapture = -1;
		SaveBinds();
		return true;
	}
	for(int i = 0; i < BIND_NUM; i++)
	{
		if(m_aBindKeys[i] == 0 || m_aBindKeys[i] != Key)
			continue;
		switch(i)
		{
		case BIND_TOGGLE_GUI:
			Toggle();
			break;
		case BIND_PASSWORDS:
			Open();
			m_ShowBinds = false;
			m_ShowPasswords = true;
			m_MenuOpen = false;
			break;
		case BIND_QUICK_ACTIONS:
			m_OpenQuickActionsRequested = true;
			Close();
			break;
		case BIND_HUD_EDITOR:
			m_OpenHudEditorRequested = true;
			Close();
			break;
		case BIND_DUEL:
			m_OpenDuelRequested = true;
			Close();
			break;
		default:
			break;
		}
		return true;
	}
	return false;
}

void CFeXClickGui::RenderBinds(CUi *pUi, float Reveal)
{
	if(Reveal <= 0.001f)
		return;
	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	const float WidgetScale = 0.94f + 0.06f * Reveal;
	const float Width = 460.0f * WidgetScale, Height = 330.0f * WidgetScale;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Reveal) * 10.0f, Width, Height};

	CUIRect Scrim = Screen;
	Scrim.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.45f), IGraphics::CORNER_NONE, 0.0f);

	pUi->RenderFeXGlass(Panel, 14.0f, EUiGlassSurface::PANEL);
	CUIRect Tint = Panel;
	Tint.HSplitTop(Panel.h * 0.5f, &Tint, nullptr);
	Tint.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.12f), IGraphics::CORNER_T, 14.0f);

	CUIRect Content = Panel;
	Content.Margin(12.0f, &Content);
	CUIRect Header, Body;
	Content.HSplitTop(22.0f, &Header, &Body);
	Body.HSplitTop(8.0f, nullptr, &Body);

	SLabelProperties Props;
	Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
	Props.m_EnableWidthCheck = false;
	CUIRect Title = Header, Close;
	Header.VSplitRight(18.0f, &Title, &Close);
	pUi->DoLabel(&Title, Localize("ClickGUI hotkeys"), 11.0f, TEXTALIGN_ML, Props);
	Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_BindsCloseButton ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
	pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
	if(pUi->DoButtonLogic(&m_BindsCloseButton, 0, &Close, BUTTONFLAG_LEFT))
		m_ShowBinds = false;

	SLabelProperties HintProps;
	HintProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f));
	HintProps.m_MaxWidth = Body.w;
	HintProps.m_EnableWidthCheck = false;
	CUIRect Hint;
	Body.HSplitTop(14.0f, &Hint, &Body);
	pUi->DoLabel(&Hint, Localize("Click a key to rebind it. Escape cancels. Binds work in game and in the menu."), 7.5f, TEXTALIGN_ML, HintProps);
	Body.HSplitTop(8.0f, nullptr, &Body);

	for(int i = 0; i < BIND_NUM; i++)
	{
		CUIRect Row, KeyButton, Clear;
		Body.HSplitTop(26.0f, &Row, &Body);
		Body.HSplitTop(6.0f, nullptr, &Body);
		Row.VSplitRight(54.0f, &Row, &Clear);
		Clear.VSplitLeft(6.0f, nullptr, &Clear);
		Row.VSplitRight(110.0f, &Row, &KeyButton);

		pUi->DoLabel(&Row, BindActionName(i), 9.5f, TEXTALIGN_ML, Props);
		KeyButton.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_aBindKeyButtons[i] ? 0.16f : 0.08f), IGraphics::CORNER_ALL, 5.0f);
		const char *pKey = m_BindCapture == i ? Localize("press a key...") : (m_aBindKeys[i] != 0 ? pUi->Input()->KeyName(m_aBindKeys[i]) : Localize("unbound"));
		SLabelProperties KeyProps;
		KeyProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, m_BindCapture == i ? 0.95f : 0.78f));
		KeyProps.m_EnableWidthCheck = false;
		pUi->DoLabel(&KeyButton, pKey, 8.0f, TEXTALIGN_MC, KeyProps);
		if(pUi->DoButtonLogic(&m_aBindKeyButtons[i], 0, &KeyButton, BUTTONFLAG_LEFT))
			m_BindCapture = i;

		Clear.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_aBindClearButtons[i] ? 0.12f : 0.05f), IGraphics::CORNER_ALL, 5.0f);
		pUi->DoLabel(&Clear, Localize("Clear"), 7.5f, TEXTALIGN_MC, KeyProps);
		if(pUi->DoButtonLogic(&m_aBindClearButtons[i], 0, &Clear, BUTTONFLAG_LEFT))
		{
			m_aBindKeys[i] = 0;
			SaveBinds();
		}
	}

	CUIRect Footer;
	Body.HSplitTop(10.0f, nullptr, &Body);
	Body.HSplitTop(14.0f, &Footer, &Body);
	SLabelProperties FooterProps;
	FooterProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.32f));
	FooterProps.m_MaxWidth = Footer.w;
	FooterProps.m_EnableWidthCheck = false;
	pUi->DoLabel(&Footer, Localize("Saved to fex_clickgui_binds in the FeX settings file."), 7.0f, TEXTALIGN_ML, FooterProps);
}

void CFeXClickGui::RenderPasswords(CUi *pUi, CGameClient *pGameClient, float Reveal)
{
	if(Reveal <= 0.001f)
		return;
	CGameClient *const pGame = pGameClient;
	pUi->MapScreen();
	const CUIRect Screen = *pUi->Screen();
	// Same scale-from-centre as the panel behind it, so the page grows out of
	// the ClickGUI instead of being pasted on at full size.
	const float WidgetScale = 0.94f + 0.06f * Reveal;
	const float Width = 500.0f * WidgetScale, Height = 412.0f * WidgetScale;
	CUIRect Panel = {Screen.Center().x - Width / 2.0f, Screen.Center().y - Height / 2.0f + (1.0f - Reveal) * 10.0f, Width, Height};

	// Scrim: eats clicks and dims the module list behind the manager.
	CUIRect Scrim = Screen;
	Scrim.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.45f), IGraphics::CORNER_NONE, 0.0f);

	pUi->RenderFeXGlass(Panel, 14.0f, EUiGlassSurface::PANEL);
	CUIRect Tint = Panel;
	Tint.HSplitTop(Panel.h * 0.5f, &Tint, nullptr);
	Tint.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.12f), IGraphics::CORNER_T, 14.0f);

	CUIRect Content = Panel;
	Content.Margin(12.0f, &Content);
	CUIRect Header, Body;
	Content.HSplitTop(22.0f, &Header, &Body);
	Body.HSplitTop(6.0f, nullptr, &Body);

	SLabelProperties Props;
	Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
	Props.m_EnableWidthCheck = false;
	{
		CUIRect Title = Header, Close;
		Header.VSplitRight(18.0f, &Title, &Close);
		pUi->DoLabel(&Title, Localize("Password manager"), 11.0f, TEXTALIGN_ML, Props);
		Close.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_PasswordCloseButton ? 0.14f : 0.06f), IGraphics::CORNER_ALL, 5.0f);
		pUi->RenderFeXFontIcon(Close, FontIcon::XMARK, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f));
		if(pUi->DoButtonLogic(&m_PasswordCloseButton, 0, &Close, BUTTONFLAG_LEFT))
			m_ShowPasswords = false;
	}

	const std::vector<CPasswords::SEntry> &vEntries = pGame->m_Passwords.Entries();
	m_PasswordSelected = std::clamp(m_PasswordSelected, 0, std::max(0, (int)vEntries.size() - 1));

	// The form for a new entry sits under the list, so adding a login never
	// means leaving the game or typing the console syntax by hand.
	CUIRect Form = Body;
	Body.h = std::max(40.0f, Body.h - 88.0f);
	Form.y = Body.y + Body.h + 8.0f;
	Form.h = 80.0f;

	CUIRect List, Detail;
	Body.VSplitLeft(206.0f, &List, &Detail);
	Detail.VSplitLeft(10.0f, nullptr, &Detail);

	CUIRect ListView = List;
	ListView.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.18f), IGraphics::CORNER_ALL, 6.0f);
	ListView.Margin(4.0f, &ListView);
	CScrollRegionParams ListParams;
	ListParams.m_ScrollUnit = 44.0f;
	ListParams.m_DirectInput = true;
	ListParams.m_RailBgColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
	ListParams.m_RailColorTop = ColorRGBA(Red().r, Red().g, Red().b, 0.90f);
	ListParams.m_RailColorBottom = ColorRGBA(RedDeep().r, RedDeep().g, RedDeep().b, 0.55f);
	ListParams.m_SliderColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.90f);
	m_PasswordScroll.Begin(&ListView, &ListParams);
	ListView.h = std::max(ListView.h, (float)vEntries.size() * 21.0f);

	for(int i = 0; i < (int)vEntries.size() && i < CPasswords::MAX_ENTRIES; i++)
	{
		CUIRect Row;
		ListView.HSplitTop(19.0f, &Row, &ListView);
		ListView.HSplitTop(2.0f, nullptr, &ListView);
		if(!m_PasswordScroll.AddRect(Row))
			continue;
		if(i == m_PasswordSelected)
			Row.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.28f), IGraphics::CORNER_ALL, 4.0f);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, i == m_PasswordSelected ? 1.0f : 0.70f));
		pUi->DoLabel(&Row, vEntries[i].m_aLabel, 8.5f, TEXTALIGN_ML, Props);
		if(pUi->DoButtonLogic(&m_aPasswordRows[i], 0, &Row, BUTTONFLAG_LEFT))
			m_PasswordSelected = i;
	}
	if(vEntries.empty())
	{
		CUIRect Empty;
		ListView.HSplitTop(40.0f, &Empty, &ListView);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f));
		pUi->DoLabel(&Empty, Localize("No saved logins yet. Add one below."), 8.0f, TEXTALIGN_TL, Props);
	}
	m_PasswordScroll.End();

	if(!vEntries.empty())
	{
		const CPasswords::SEntry &Entry = vEntries[m_PasswordSelected];
		char aBuf[CPasswords::MAX_NAME + CPasswords::MAX_PASSWORD + 64];
		CUIRect Name, Pass, Buttons;
		Detail.HSplitTop(20.0f, &Name, &Detail);
		Detail.HSplitTop(20.0f, &Pass, &Detail);
		Detail.HSplitTop(8.0f, nullptr, &Detail);
		Detail.HSplitTop(22.0f, &Buttons, &Detail);
		Detail.HSplitTop(6.0f, nullptr, &Detail);

		str_format(aBuf, sizeof(aBuf), "%s (%s)", Entry.m_aName, Entry.m_aLabel);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));
		pUi->DoLabel(&Name, aBuf, 9.5f, TEXTALIGN_ML, Props);
		str_format(aBuf, sizeof(aBuf), Localize("password: %s"), Entry.m_aPassword);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.62f));
		pUi->DoLabel(&Pass, aBuf, 8.0f, TEXTALIGN_ML, Props);

		CUIRect Login, Register, Copy;
		Buttons.VSplitLeft(64.0f, &Login, &Buttons);
		Buttons.VSplitLeft(4.0f, nullptr, &Buttons);
		Buttons.VSplitLeft(64.0f, &Register, &Buttons);
		Buttons.VSplitLeft(4.0f, nullptr, &Buttons);
		Buttons.VSplitLeft(64.0f, &Copy, &Buttons);
		const char *apLabels[3] = {Localize("Login"), Localize("Register"), Localize("Login only")};
		CUIRect *apRects[3] = {&Login, &Register, &Copy};
		for(int i = 0; i < 3; i++)
		{
			apRects[i]->Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_aPasswordActions[i] ? 0.14f : 0.07f), IGraphics::CORNER_ALL, 4.0f);
			Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f));
			pUi->DoLabel(apRects[i], apLabels[i], 8.0f, TEXTALIGN_MC, Props);
			if(pUi->DoButtonLogic(&m_aPasswordActions[i], 0, apRects[i], BUTTONFLAG_LEFT))
			{
				if(i == 0)
					pGame->m_Passwords.Send(m_PasswordSelected, CPasswords::MODE_LOGIN);
				else if(i == 1)
					pGame->m_Passwords.Send(m_PasswordSelected, CPasswords::MODE_REGISTER);
				else
					pGame->m_Passwords.Send(m_PasswordSelected, CPasswords::MODE_LOGIN_ONLY);
			}
		}

		CUIRect Remove;
		Detail.HSplitTop(20.0f, &Remove, &Detail);
		Remove.w = 100.0f;
		Remove.Draw(ColorRGBA(0.55f, 0.08f, 0.10f, pUi->HotItem() == &m_aPasswordActions[3] ? 0.85f : 0.62f), IGraphics::CORNER_ALL, 4.0f);
		Props.SetColor(ColorRGBA(1.0f, 0.85f, 0.85f, 0.95f));
		pUi->DoLabel(&Remove, Localize("Remove"), 8.0f, TEXTALIGN_MC, Props);
		if(pUi->DoButtonLogic(&m_aPasswordActions[3], 0, &Remove, BUTTONFLAG_LEFT))
			pGame->m_Passwords.Remove(m_PasswordSelected);
	}

	// ------------------------------------------------------------ new entry
	{
		static const CFeXInputColorFunction s_InputColor;
		CUIRect Title, Fields, Actions;
		Form.HSplitTop(11.0f, &Title, &Form);
		Form.HSplitTop(3.0f, nullptr, &Form);
		Form.HSplitTop(20.0f, &Fields, &Form);
		Form.HSplitTop(5.0f, nullptr, &Form);
		Form.HSplitTop(20.0f, &Actions, &Form);

		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.48f));
		pUi->DoLabel(&Title, Localize("New entry"), 7.0f, TEXTALIGN_ML, Props);

		const float FieldWidth = (Fields.w - 12.0f) / 3.0f;
		CUIRect LabelField, NameField, PasswordField;
		Fields.VSplitLeft(FieldWidth, &LabelField, &Fields);
		Fields.VSplitLeft(6.0f, nullptr, &Fields);
		Fields.VSplitLeft(FieldWidth, &NameField, &Fields);
		Fields.VSplitLeft(6.0f, nullptr, &Fields);
		Fields.VSplitLeft(FieldWidth, &PasswordField, &Fields);

		// Placeholders are drawn under the edit boxes so an empty field still
		// says what it is for.
		auto Field = [&](CUIRect &Rect, CLineInput *pInput, const char *pPlaceholder) {
			pUi->DoEditBox(pInput, &Rect, 8.0f, IGraphics::CORNER_ALL, {}, &s_InputColor);
			if(pInput->GetString()[0] == '\0')
			{
				CUIRect Copy = Rect;
				Copy.x += 5.0f;
				Copy.w -= 10.0f;
				SLabelProperties PlaceholderProps;
				PlaceholderProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.28f));
				PlaceholderProps.m_EnableWidthCheck = false;
				pUi->DoLabel(&Copy, pPlaceholder, 8.0f, TEXTALIGN_ML, PlaceholderProps);
			}
		};
		Field(LabelField, &m_NewLabel, Localize("Label, e.g. ddnet.org"));
		Field(NameField, &m_NewName, Localize("Player name"));
		Field(PasswordField, &m_NewPassword, Localize("Password"));

		CUIRect Add, Suggest;
		Actions.VSplitLeft(70.0f, &Add, &Actions);
		Actions.VSplitLeft(6.0f, nullptr, &Actions);
		Actions.VSplitLeft(70.0f, &Suggest, &Actions);

		Add.Draw(ColorRGBA(Red().r, Red().g, Red().b, pUi->HotItem() == &m_NewAddButton ? 0.84f : 0.66f), IGraphics::CORNER_ALL, 4.0f);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f));
		pUi->DoLabel(&Add, Localize("Add"), 8.0f, TEXTALIGN_MC, Props);
		if(pUi->DoButtonLogic(&m_NewAddButton, 0, &Add, BUTTONFLAG_LEFT))
		{
			if(pGame->m_Passwords.Add(m_NewLabel.GetString(), m_NewName.GetString(), m_NewPassword.GetString()))
			{
				m_PasswordSelected = (int)pGame->m_Passwords.Entries().size() - 1;
				m_NewLabel.Clear();
				m_NewName.Clear();
				m_NewPassword.Clear();
			}
		}

		Suggest.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, pUi->HotItem() == &m_NewSuggestButton ? 0.14f : 0.07f), IGraphics::CORNER_ALL, 4.0f);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f));
		pUi->DoLabel(&Suggest, Localize("Generate"), 8.0f, TEXTALIGN_MC, Props);
		if(pUi->DoButtonLogic(&m_NewSuggestButton, 0, &Suggest, BUTTONFLAG_LEFT))
		{
			char aSuggested[CPasswords::MAX_PASSWORD];
			CPasswords::SuggestPassword(aSuggested, sizeof(aSuggested));
			m_NewPassword.Set(aSuggested);
		}

		CUIRect Hint;
		Panel.HSplitTop(Panel.h - 18.0f, nullptr, &Hint);
		Props.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.35f));
		pUi->DoLabel(&Hint, Localize("Stored on this computer only. /password_add also works."), 7.0f, TEXTALIGN_MC, Props);
	}
}

void CFeXClickGui::DoCategoryRail(CFeXUi &Ui, const SFeXRect &Rail, float Alpha)
{
	const float RowHeight = 38.0f;
	SFeXRect Column = Rail;
	for(int Category = 0; Category < (int)EFeXCategory::NUM; Category++)
	{
		const SFeXRect Row = Column.TakeTop(RowHeight);
		Column.TakeTop(ROW_GAP);

		const bool Selected = m_SelectedCategory == Category;
		const bool Hovered = Ui.HotItem() == &m_aCategoryButtons[Category];

		if(Selected)
			Ui.Fill(Row, ColorRGBA(Red().r, Red().g, Red().b, 0.20f * Alpha), 9.0f);
		else if(Hovered)
			Ui.Fill(Row, ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f * Alpha), 9.0f);

		// Accent bar on the selected category, the same marker the dashboard uses.
		if(Selected)
			Ui.Fill(SFeXRect(Row.x + 2.0f, Row.y + 9.0f, 3.0f, Row.h - 18.0f), ColorRGBA(Red().r, Red().g, Red().b, 0.95f * Alpha), 1.5f);

		SFeXRect Inner = Row.Shrunk(9.0f, 0.0f);
		const SFeXRect Icon = Inner.TakeLeft(16.0f);
		const SFeXRect Chevron = Inner.TakeRight(12.0f);
		// The count sits left of the chevron, not under it, so the two never
		// overlap on narrow rails.
		const SFeXRect Count = Inner.TakeRight(20.0f);
		const SFeXRect Label = Inner;

		const ColorRGBA Color = Selected ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f * Alpha) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.62f * Alpha);
		Ui.Icon(Icon, FeXModules::CategoryIcon((EFeXCategory)Category), 12.0f, Color);
		Ui.Text(Label, Localize(FeXModules::CategoryName((EFeXCategory)Category)), TextStyle(Color, 9.0f, TEXTALIGN_ML, Label.w, true));

		char aCount[16];
		str_format(aCount, sizeof(aCount), "%d", FeXModules::CountInCategory((EFeXCategory)Category));
		Ui.Text(Count, aCount, TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.34f * Alpha), 8.0f, TEXTALIGN_MR));

		if(Ui.Button(&m_aCategoryButtons[Category], Row))
		{
			if(Selected)
				m_aCategoryOpen[Category] = !m_aCategoryOpen[Category];
			else
			{
				m_SelectedCategory = Category;
				m_aCategoryOpen[Category] = true;
			}
			m_Ui.ResetScroll();
		}

		const bool Open = m_aCategoryOpen[Category];
		DrawChevron(Ui, SFeXRect(Chevron.x + (Chevron.w - 9.0f) * 0.5f, Chevron.y + (Chevron.h - 9.0f) * 0.5f, 9.0f, 9.0f), Open, ColorRGBA(1.0f, 1.0f, 1.0f, (Selected ? 0.65f : 0.35f) * Alpha));
	}
}

bool CFeXClickGui::DoSettingRow(CFeXUi &Ui, const SFeXRect &Row, const SFeXSetting &Setting, int UniqueIndex)
{
	if(Row.w < 60.0f || Row.h < 10.0f)
		return false;

	bool Changed = false;
	const void *pId = &m_aSettingButtons[UniqueIndex];

	if(Setting.m_Type == EFeXSettingType::TOGGLE)
	{
		SFeXRect Content = Row;
		const SFeXRect Control = Content.TakeRight(48.0f);
		const SFeXRect Label = Content;
		const SFeXRect Track(Control.x + (Control.w - 32.0f) * 0.5f, Row.y + (Row.h - 16.0f) * 0.5f, 32.0f, 16.0f);

		CAnimator &Animator = CAnimations::Animator(pId);
		Animator.Select(*Setting.m_pValue != 0);
		Animator.Hover(Ui.HotItem() == pId);
		const bool Instant = CAnimations::ReducedMotion() || CAnimations::Off();
		const float Selected = Instant ? (*Setting.m_pValue != 0 ? 1.0f : 0.0f) : Animator.SelectValue();
		const float Hover = Instant ? (Ui.HotItem() == pId ? 1.0f : 0.0f) : Animator.HoverValue();

		Ui.Toggle(Track, Selected, Hover, 1.0f);
		Ui.Text(Label, Localize(Setting.m_pLabel), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), 9.0f, TEXTALIGN_ML, Label.w, true));

		if(m_Open && Ui.Button(pId, Row))
		{
			*Setting.m_pValue = *Setting.m_pValue ? 0 : 1;
			Changed = true;
		}
		return Changed;
	}

			if(Setting.m_Type == EFeXSettingType::ACTION)
	{
		const bool Hovered = Ui.HotItem() == pId;
		// The secret entry stays visible once found, but it only does anything
		// inside a match: in the main menu it is a labelled dead button.
		const bool Locked = Setting.m_Action == EFeXAction::CELEBRATE && !m_CelebrateAvailable;
		const char *pLabel = Locked ? Localize("In game only") : Localize(Setting.m_pLabel);
		Ui.Fill(Row, ColorRGBA(Red().r, Red().g, Red().b, (Hovered ? 0.62f : 0.42f) * (Locked ? 0.35f : 1.0f)), 6.0f);
		Ui.Text(Row, pLabel, TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * (Locked ? 0.45f : 1.0f)), 9.0f, TEXTALIGN_MC, Row.w, true));
		if(m_Open && Ui.Button(pId, Row))
		{
			if(Setting.m_Action == EFeXAction::OPEN_DUEL)
				m_OpenDuelRequested = true;
			else if(Setting.m_Action == EFeXAction::OPEN_HUD_EDITOR)
				m_OpenHudEditorRequested = true;
			else if(Setting.m_Action == EFeXAction::OPEN_PASSWORDS)
				m_ShowPasswords = !m_ShowPasswords;
			else if(Setting.m_Action == EFeXAction::OPEN_QUICK_ACTIONS)
				m_OpenQuickActionsRequested = true;
			else if(Setting.m_Action == EFeXAction::CELEBRATE && m_CelebrateAvailable)
				m_CelebrateRequested = true;
			Changed = true;
		}
		return Changed;
	}

	if(Setting.m_Type == EFeXSettingType::CHOICE)
	{
		SFeXRect Content = Row;
		const SFeXRect Label = Content.TakeLeft(Row.w * 0.42f);
		Ui.Text(Label, Localize(Setting.m_pLabel), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), 9.0f, TEXTALIGN_ML, Label.w, true));

		const int Count = std::max(1, Setting.m_NumChoices);
		const float Gap = 4.0f;
		const float Width = (Content.w - Gap * (Count - 1)) / Count;
		SFeXRect Remaining = Content;
		for(int i = 0; i < Count; i++)
		{
			const SFeXRect Choice = Remaining.TakeLeft(Width);
			if(i < Count - 1)
				Remaining.TakeLeft(Gap);
			const bool Active = *Setting.m_pValue == i;
			const ColorRGBA Fill = Active ? ColorRGBA(Red().r, Red().g, Red().b, 0.62f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.07f);
			Ui.Fill(Choice, Fill, 6.0f);
			Ui.Text(Choice, Localize(Setting.m_apChoices[i]), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f), 8.0f, TEXTALIGN_MC, Choice.w, true));
			if(m_Open && Ui.Button(&m_aChoiceButtons[UniqueIndex * 4 + i], Choice))
			{
				*Setting.m_pValue = i;
				Changed = true;
			}
		}
		return Changed;
	}

	// Sliders and tick values share the same geometry: label and value on the
	// first line, the track on the second, so a long label can never overlap the
	// track or the value.
	SFeXRect TrackRow = Row;
	const SFeXRect LabelRow = TrackRow.TakeTop(Row.h * 0.55f);
	SFeXRect LabelPart = LabelRow;
	const SFeXRect Value = LabelPart.TakeRight(90.0f);
	Ui.Text(LabelPart, Localize(Setting.m_pLabel), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), 9.0f, TEXTALIGN_ML, LabelPart.w, true));

	char aValue[32];
	if(Setting.m_Type == EFeXSettingType::TICKS)
		str_format(aValue, sizeof(aValue), Localize("%.2f ticks"), *Setting.m_pValue / 100.0f);
	else
		str_format(aValue, sizeof(aValue), "%d%s", *Setting.m_pValue, Setting.m_pSuffix != nullptr ? Setting.m_pSuffix : "");
	Ui.Text(Value, aValue, TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f), 8.0f, TEXTALIGN_MR));

	const SFeXRect Track = TrackRow.Shrunk(0.0f, std::max(0.0f, TrackRow.h * 0.5f - 2.0f));
	Ui.Fill(Track, ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f), 2.0f);

	const float Range = (float)std::max(1, Setting.m_Max - Setting.m_Min);
	const float Value01 = std::clamp((*Setting.m_pValue - Setting.m_Min) / Range, 0.0f, 1.0f);

	SFeXRect FillRect = Track;
	// The fill and knob ease to a new value, but stay under the pointer while it
	// is being dragged so the slider never feels laggy.
	CAnimator &SliderAnimator = CAnimations::Animator(pId);
	SliderAnimator.Reveal(Value01);
	const bool Dragging = m_Open && Ui.MouseHovered(Track) && Ui.MouseButton(0);
	const bool InstantSlider = !CAnimations::Enabled() || CAnimations::ReducedMotion() || CAnimations::Off() || Dragging;
	const float Shown01 = InstantSlider ? Value01 : std::clamp(SliderAnimator.RevealValue(), 0.0f, 1.0f);
	FillRect.w = Track.w * Shown01;
	if(FillRect.w > 0.5f)
		Ui.Fill(FillRect, ColorRGBA(Red().r, Red().g, Red().b, 0.92f), 2.0f);

	const SFeXRect Knob(Track.x + (Track.w - 9.0f) * Shown01, Track.y + (Track.h - 9.0f) * 0.5f, 9.0f, 9.0f);
	Ui.Fill(Knob, ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f), 4.5f);

	// Mouse-wheel support on the track itself: scrolling a value is the natural
	// gesture in a list of settings, and consuming the hotkey stops the list from
	// scrolling behind it at the same time.
	if(m_Open && Ui.MouseHovered(Track))
	{
		const bool WheelUp = Ui.Base()->Input()->KeyPress(KEY_MOUSE_WHEEL_UP);
		const bool WheelDown = Ui.Base()->Input()->KeyPress(KEY_MOUSE_WHEEL_DOWN);
		if(WheelUp || WheelDown)
		{
			const int Step = Setting.m_Type == EFeXSettingType::TICKS ? 5 : std::max(1, (Setting.m_Max - Setting.m_Min) / 35);
			const int NewValue = std::clamp(*Setting.m_pValue + (WheelUp ? Step : -Step), Setting.m_Min, Setting.m_Max);
			if(NewValue != *Setting.m_pValue)
			{
				*Setting.m_pValue = NewValue;
				Changed = true;
			}
			Ui.Base()->ConsumeHotkey(WheelUp ? CUi::HOTKEY_SCROLL_UP : CUi::HOTKEY_SCROLL_DOWN);
		}
	}

	// MouseHovered also respects the scroll clip, so a track scrolled under the
	// footer cannot be dragged through it.
	if(m_Open && Ui.MouseHovered(Track) && Ui.MouseButton(0))
	{
		const float Mouse01 = std::clamp((Ui.MouseX() - Track.x) / std::max(1.0f, Track.w), 0.0f, 1.0f);
		int NewValue = Setting.m_Min + (int)std::lround(Mouse01 * Range);
		if(Setting.m_Type == EFeXSettingType::TICKS)
			NewValue = Setting.m_Min + (int)std::lround((Mouse01 * Range) / 5.0f) * 5;
		NewValue = std::clamp(NewValue, Setting.m_Min, Setting.m_Max);
		if(NewValue != *Setting.m_pValue)
		{
			*Setting.m_pValue = NewValue;
			Changed = true;
		}
	}
	return Changed;
}

void CFeXClickGui::DoModule(CFeXUi &Ui, SFeXRect &Content, const SFeXModule &Module, int ModuleIndex, float Alpha)
{
	const float HeaderHeight = 42.0f;
	const bool Searching = !m_Search.IsEmpty();
	const bool Open = m_aModuleOpen[ModuleIndex] || Searching;

	// The dropdown grows and shrinks with its settings instead of snapping. The
	// animated height also feeds the scroll region, so the list around it moves
	// smoothly while the rows are revealed by the card clip below.
	const float Expand = OpenAmount(&m_aModuleButtons[ModuleIndex], Open);
	const float SettingsHeight = 12.0f + Module.m_NumSettings * 32.0f;
	const float CardHeight = HeaderHeight + SettingsHeight * Expand;
	const SFeXRect Card = Content.TakeTop(CardHeight);
	Content.TakeTop(ROW_GAP);

	if(!Ui.AddScrollItem(Card))
		return;

	const bool Hovered = Ui.HotItem() == &m_aModuleButtons[ModuleIndex];
	Ui.Fill(Card, ColorRGBA(1.0f, 1.0f, 1.0f, (0.035f + 0.02f * (Hovered ? 1.0f : 0.0f)) * Alpha), 10.0f);
	Ui.Fill(Card, ColorRGBA(Red().r, Red().g, Red().b, 0.015f * Alpha), 10.0f);

	SFeXRect Header = Card;
	Header.h = HeaderHeight;
	// The whole header is the hit target, including the chevron and the padding.
	const SFeXRect HeaderHit = Header;
	SFeXRect HeaderInner = Header.Shrunk(11.0f, 0.0f);
	const SFeXRect Chevron = HeaderInner.TakeRight(14.0f);
	SFeXRect Title = HeaderInner;
	const SFeXRect Name = Title.TakeTop(Title.h * 0.55f);
	const SFeXRect Description = Title;

	Ui.Text(Name, Localize(Module.m_pName), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Alpha), 10.5f, TEXTALIGN_ML, Name.w, true));
	Ui.Text(Description, Localize(Module.m_pDescription), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f * Alpha), 8.0f, TEXTALIGN_ML, Description.w, true));
	DrawChevron(Ui, SFeXRect(Chevron.x + (Chevron.w - 9.0f) * 0.5f, Chevron.y + (Chevron.h - 9.0f) * 0.5f, 9.0f, 9.0f), Open, ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f * Alpha));

	if(m_Open && Ui.Button(&m_aModuleButtons[ModuleIndex], HeaderHit))
		m_aModuleOpen[ModuleIndex] = !m_aModuleOpen[ModuleIndex];

	if(Expand <= 0.001f)
		return;

	// The card is already the animated height: clipping the rows to it turns
	// the height change into a reveal instead of rows spilling over the card.
	Ui.Clip(Card);
	SFeXRect Settings = Card;
	Settings.TakeTop(HeaderHeight);
	Settings = Settings.Shrunk(11.0f, 0.0f);
	Settings.TakeTop(2.0f);

	for(int SettingIndex = 0; SettingIndex < Module.m_NumSettings; SettingIndex++)
	{
		const SFeXRect Row = Settings.TakeTop(28.0f);
		Settings.TakeTop(4.0f);
		const int UniqueIndex = ModuleIndex * FeXModules::MAX_SETTINGS + SettingIndex;
		DoSettingRow(Ui, Row, Module.m_pSettings[SettingIndex], UniqueIndex);
	}
	Ui.Unclip();
}

void CFeXClickGui::Render(CUi *pUi, const SFeXRect &Screen, IClient *pClient, CGameClient *pGameClient)
{
	// In game the HUD leaves its own world-space screen mapping behind, while
	// the UI measures and hit-tests in its 600-high space. Restore that mapping
	// before anything is drawn or clicked.
	pUi->MapScreen();
	m_Ui.SetBase(pUi);
	CFeXUi &Ui = m_Ui;

	// The reveal is also the close animation: CMenus keeps calling Render while
	// the value is non-zero, and every widget below only reacts when m_Open.
	const float Reveal = OpenAmount(&m_CloseButton, m_Open);
	if(Reveal <= 0.001f)
		return;

	m_CelebrateAvailable = pGameClient != nullptr && pGameClient->Client()->State() == IClient::STATE_ONLINE;

	if(!m_BindsLoaded)
	{
		LoadBinds();
		m_BindsLoaded = true;
	}

	if(!m_Initialised)
	{
		for(int i = 0; i < FeXModules::Count(); i++)
			m_aModuleOpen[i] = FeXModules::Get(i).m_DefaultExpanded;
		m_Initialised = true;
	}

	if(Screen.w < 360.0f || Screen.h < 260.0f)
		return;

	const float Time = (float)((double)time_get() / (double)time_freq());

	// Dim the scene behind the panel. Drawn from the screen rect, so the GUI
	// reads as one overlay on top of the menu or the game.
	Ui.Fill(Screen, ColorRGBA(0.02f, 0.01f, 0.02f, 0.52f * Reveal), 0.0f, IGraphics::CORNER_NONE);

	// Proportions of the UI space, clamped and centered, so the panel is the
	// same size relative to the window on every resolution.
	float PanelWidth = std::clamp(Screen.w * PANEL_WIDTH_RATIO, PANEL_MIN_WIDTH, PANEL_MAX_WIDTH);
	float PanelHeight = std::clamp(Screen.h * PANEL_HEIGHT_RATIO, PANEL_MIN_HEIGHT, PANEL_MAX_HEIGHT);
	PanelWidth = std::min(PanelWidth, Screen.w - 2.0f * PANEL_MARGIN);
	PanelHeight = std::min(PanelHeight, Screen.h - 2.0f * PANEL_MARGIN);
	// The frame grows into place: every inner rect is computed from the panel,
	// so the header, rail and cards open together instead of appearing at full
	// size behind a fading backdrop.
	const float PanelScale = 0.94f + 0.06f * Reveal;
	PanelWidth *= PanelScale;
	PanelHeight *= PanelScale;
	const SFeXRect Panel(
		Screen.x + (Screen.w - PanelWidth) * 0.5f,
		Screen.y + (Screen.h - PanelHeight) * 0.5f + (1.0f - Reveal) * 8.0f,
		PanelWidth, PanelHeight);

	const int GlassOverride = g_Config.m_FexClickGuiGlass == 0 ? 1 : g_Config.m_FexClickGuiGlass == 1 ? 2 : 3;
	Ui.Glass(Panel, 16.0f, EUiGlassSurface::PANEL, GlassOverride, Reveal);
	DrawDynamicGradient(Ui, Panel, 16.0f, Reveal, Time);

	SFeXRect Body = Panel;
	const SFeXRect Header = Body.TakeTop(HEADER_HEIGHT);
	const SFeXRect Footer = Body.TakeBottom(FOOTER_HEIGHT);

	SFeXRect MenuBox(0.0f, 0.0f, 0.0f, 0.0f);
	int MenuAction = -1;

	// ------------------------------------------------------------------ header
	{
		SFeXRect HeaderInner = Header.Shrunk(14.0f, 0.0f);
		const SFeXRect MarkBox = HeaderInner.TakeLeft(32.0f);
		const SFeXRect Mark = MarkBox.Centered(32.0f, 32.0f);
		Ui.Fill(Mark, ColorRGBA(Red().r, Red().g, Red().b, 0.92f * Reveal), 9.0f);
		Ui.GlassText(Mark, "F", 19.0f, TEXTALIGN_MC, ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f * Reveal), ETextGlassStyle::LIQUID_GLASS);

		HeaderInner.TakeLeft(10.0f);
		const SFeXRect CloseArea = HeaderInner.TakeRight(28.0f);
		const SFeXRect Search = HeaderInner.TakeRight(200.0f);
		HeaderInner.TakeRight(8.0f);
		const SFeXRect MenuArea = HeaderInner.TakeRight(26.0f);
		HeaderInner.TakeRight(8.0f);

		SFeXRect TitleBox = HeaderInner;
		const SFeXRect Title = TitleBox.TakeTop(HeaderInner.h * 0.58f);
		const SFeXRect Subtitle = TitleBox;
		Ui.GlassText(Title, "FeX ClickGUI", 15.0f, TEXTALIGN_ML, ColorRGBA(1.0f, 1.0f, 1.0f, 0.97f * Reveal), ETextGlassStyle::FROSTED_GLASS, 0.7f);
		Ui.Text(Subtitle, Localize("Every FeX feature in one place"), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Reveal), 7.5f, TEXTALIGN_ML, Subtitle.w, true));

		// The search field is part of the red surface, not a grey pill on top of
		// it: a dark inset, a red accent edge and a red magnifier. The old light
		// fill read as an unstyled browser input in the middle of the header.
		const SFeXRect SearchBox = Search.Centered(Search.w, 26.0f);
		const bool SearchHot = m_Search.IsActive();
		Ui.Fill(SFeXRect(SearchBox.x, SearchBox.y + 5.0f, 2.0f, SearchBox.h - 10.0f), ColorRGBA(Red().r, Red().g, Red().b, (SearchHot ? 0.95f : 0.55f) * Reveal), 1.0f);
		if(m_Open)
			Ui.EditBox(&m_Search, SearchBox.Shrunk(4.0f, 0.0f), 8.5f);

		MenuBox = MenuArea.Centered(26.0f, 26.0f);
		const bool MenuHot = Ui.HotItem() == &m_MenuButton;
		Ui.Fill(MenuBox, ColorRGBA(1.0f, 1.0f, 1.0f, (m_MenuOpen ? 0.18f : MenuHot ? 0.12f : 0.06f) * Reveal), 7.0f);
		Ui.Icon(MenuBox, FontIcon::ELLIPSIS, 11.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.80f * Reveal));
		if(m_Open && Ui.Button(&m_MenuButton, MenuBox))
			m_MenuOpen = !m_MenuOpen;

		const SFeXRect CloseBox = CloseArea.Centered(22.0f, 22.0f);
		Ui.Fill(CloseBox, ColorRGBA(1.0f, 1.0f, 1.0f, (Ui.HotItem() == &m_CloseButton ? 0.14f : 0.06f) * Reveal), 6.0f);
		Ui.Icon(CloseBox, FontIcon::XMARK, 9.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f * Reveal));
		if(m_Open && Ui.Button(&m_CloseButton, CloseBox))
			Close();
	}

	// ---------------------------------------------------------------- dropdown
	const float MenuReveal = OpenAmount(&m_MenuButton, m_MenuOpen);
	constexpr float MENU_ROW_HEIGHT = 24.0f;
	constexpr float MENU_PADDING = 5.0f;
	constexpr float MENU_WIDTH = 190.0f;
	const float MenuFullHeight = MENU_PADDING * 2.0f + MENU_ROW_HEIGHT * NUM_MENU_ITEMS;
	SFeXRect Menu(0.0f, 0.0f, 0.0f, 0.0f);
	if(MenuReveal > 0.001f)
	{
		const float MenuWidth = MENU_WIDTH * (0.90f + 0.10f * MenuReveal);
		const float MenuX = std::clamp(MenuBox.x + MenuBox.w - MenuWidth, Panel.x + 10.0f, Panel.x + Panel.w - MenuWidth - 10.0f);
		const float MenuY = std::min(MenuBox.y + MenuBox.h + 6.0f, Panel.y + Panel.h - MenuFullHeight - 10.0f);
		Menu = SFeXRect(MenuX, MenuY, MenuWidth, MenuFullHeight);
	}

	// Hit-tested before the content so a row wins a click against the card under
	// it; the full-screen backdrop then closes the menu on a click anywhere else.
	if(m_Open && m_MenuOpen && MenuReveal > 0.5f)
	{
		for(int i = 0; i < NUM_MENU_ITEMS; i++)
		{
			const SFeXRect Row(Menu.x + MENU_PADDING, Menu.y + MENU_PADDING + MENU_ROW_HEIGHT * i, Menu.w - MENU_PADDING * 2.0f, MENU_ROW_HEIGHT);
			if(Ui.Button(&m_aMenuButtons[i], Row))
				MenuAction = i;
		}
		if(Ui.Button(&m_MenuBackdrop, Screen))
			m_MenuOpen = false;
	}

	// -------------------------------------------------------------------- body
	{
		SFeXRect BodyInner = Body.Shrunk(14.0f, 0.0f);
		const SFeXRect Rail = BodyInner.TakeLeft(RAIL_WIDTH);
		BodyInner.TakeLeft(14.0f);
		SFeXRect Content = BodyInner;

		Ui.Fill(Rail, ColorRGBA(0.0f, 0.0f, 0.0f, 0.16f * Reveal), 12.0f);
		DoCategoryRail(Ui, Rail.Shrunk(7.0f), Reveal);

		// Content header: the selected category is itself collapsible, which is
		// what makes the categories expandable and closeable.
		if(m_LastCategory != m_SelectedCategory)
		{
			CAnimations::Reset(&m_CategoryHeaderButton);
			m_LastCategory = m_SelectedCategory;
		}
		const EFeXCategory Category = (EFeXCategory)m_SelectedCategory;
		const bool CategoryOpen = m_aCategoryOpen[m_SelectedCategory];
		const float CategoryReveal = OpenAmount(&m_CategoryHeaderButton, CategoryOpen);
		const SFeXRect CategoryHeader = Content.TakeTop(26.0f);
		Content.TakeTop(6.0f);

		SFeXRect CategoryInner = CategoryHeader;
		const SFeXRect CategoryChevron = CategoryInner.TakeRight(16.0f);
		const SFeXRect CategoryMeta = CategoryInner.TakeRight(76.0f);
		const SFeXRect CategoryTitle = CategoryInner;
		Ui.GlassText(CategoryTitle, Localize(FeXModules::CategoryName(Category)), 14.0f, TEXTALIGN_ML, ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Reveal), ETextGlassStyle::LIQUID_GLASS, 0.55f);

		char aCount[48];
		str_format(aCount, sizeof(aCount), Localize("%d modules"), FeXModules::CountInCategory(Category));
		Ui.Text(CategoryMeta, aCount, TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f * Reveal), 8.0f, TEXTALIGN_MR));
		DrawChevron(Ui, SFeXRect(CategoryChevron.x + (CategoryChevron.w - 9.0f) * 0.5f, CategoryChevron.y + (CategoryChevron.h - 9.0f) * 0.5f, 9.0f, 9.0f), CategoryOpen, ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f * Reveal));
		if(m_Open && Ui.Button(&m_CategoryHeaderButton, CategoryHeader))
			m_aCategoryOpen[m_SelectedCategory] = !m_aCategoryOpen[m_SelectedCategory];

		SFeXRect ScrollContent = Ui.BeginScroll(Content, 40.0f);
		const bool Searching = !m_Search.IsEmpty();
		bool AnyShown = false;
		for(int i = 0; i < FeXModules::Count(); i++)
		{
			const SFeXModule &Module = FeXModules::Get(i);
			if(Searching)
			{
				if(!FeXModules::Matches(Module, m_Search.GetString()))
					continue;
				DoModule(Ui, ScrollContent, Module, i, Reveal);
				AnyShown = true;
				continue;
			}
			if(Module.m_Category != Category)
				continue;
			// A collapsing category fades its modules out instead of removing
			// them in one frame, so the change reads as a close.
			if(!CategoryOpen && CategoryReveal <= 0.001f)
				continue;
			DoModule(Ui, ScrollContent, Module, i, Reveal * CategoryReveal);
			AnyShown = true;
		}

		if(!AnyShown && (Searching || CategoryReveal <= 0.001f || FeXModules::CountInCategory(Category) == 0))
		{
			const SFeXRect Empty = ScrollContent.TakeTop(60.0f);
			if(Ui.AddScrollItem(Empty))
			{
				const char *pText = Searching ? Localize("No module matches your search.") : (!CategoryOpen ? Localize("This category is collapsed.") : Localize("No FeX feature in this category yet."));
				Ui.Text(Empty, pText, TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.38f * Reveal), 9.0f, TEXTALIGN_MC));
			}
		}
		Ui.EndScroll();
	}

	// ------------------------------------------------------------------ footer
	{
		SFeXRect FooterInner = Footer.Shrunk(14.0f, 0.0f);
		const SFeXRect Path = FooterInner.TakeRight(250.0f);
		const SFeXRect Hint = FooterInner;
		char aDate[8];
		str_timestamp_format(aDate, sizeof(aDate), "%m-%d");
		const bool FirstOfApril = str_comp(aDate, "04-01") == 0;
		Ui.Text(Hint, FirstOfApril ? Localize("Right shift opens and closes the ClickGUI. Today the modules may be lying.") : Localize("Right shift opens and closes the ClickGUI. Search filters every module."), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.34f * Reveal), 7.5f, TEXTALIGN_ML, Hint.w, true));
		Ui.Text(Path, Localize("Saved to FeX/configs/settings_fex.cfg"), TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.28f * Reveal), 7.5f, TEXTALIGN_MR, Path.w, true));
	}

	// ---------------------------------------------------------- dropdown draw
	if(MenuReveal > 0.001f && Menu.h > 0.0f)
	{
		// The panel is clipped to its animated height, so the rows are uncovered
		// from the top as it opens and covered again while it closes.
		SFeXRect Shown = Menu;
		Shown.h = Menu.h * MenuReveal;
		Ui.Clip(Shown);
		Ui.Fill(Menu, ColorRGBA(0.05f, 0.02f, 0.04f, 0.97f * Reveal), 9.0f);
		Ui.Fill(Menu, ColorRGBA(Red().r, Red().g, Red().b, 0.10f * Reveal), 9.0f);

		const char *apLabels[NUM_MENU_ITEMS] = {Localize("FeX settings"), Localize("Quick actions"), Localize("Passwords"), Localize("ClickGUI hotkeys"), Localize("Discord"), Localize("GitHub"), Localize("Changelog"), Localize("Close")};
		const char *apIcons[NUM_MENU_ITEMS] = {FontIcon::GEAR, FontIcon::LIST_UL, FontIcon::KEY, FontIcon::KEYBOARD, FontIcon::COMMENT, FontIcon::ARROW_UP_RIGHT_FROM_SQUARE, FontIcon::NEWSPAPER, FontIcon::POWER_OFF};
		for(int i = 0; i < NUM_MENU_ITEMS; i++)
		{
			const SFeXRect Row(Menu.x + MENU_PADDING, Menu.y + MENU_PADDING + MENU_ROW_HEIGHT * i, Menu.w - MENU_PADDING * 2.0f, MENU_ROW_HEIGHT);
			if(i == MENU_ITEM_CLOSE)
				Ui.Fill(SFeXRect(Row.x + 2.0f, Row.y - 2.0f, Row.w - 4.0f, 1.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.08f * Reveal));
			if(Ui.MouseHovered(Row))
				Ui.Fill(Row, ColorRGBA(1.0f, 1.0f, 1.0f, 0.08f * Reveal), 6.0f);
			const SFeXRect Icon(Row.x + 7.0f, Row.y + (Row.h - 10.0f) * 0.5f, 10.0f, 10.0f);
			Ui.Icon(Icon, apIcons[i], 8.5f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.62f * Reveal));
			Ui.Text(SFeXRect(Row.x + 24.0f, Row.y, Row.w - 30.0f, Row.h), apLabels[i], TextStyle(ColorRGBA(1.0f, 1.0f, 1.0f, 0.88f * Reveal), 9.0f, TEXTALIGN_ML, Row.w - 30.0f, true));
		}
		Ui.Unclip();
	}

	if(MenuAction == MENU_ITEM_SETTINGS)
	{
		m_OpenSettingsRequested = true;
		Close();
	}
	else if(MenuAction == MENU_ITEM_QUICKACTIONS)
	{
		m_OpenQuickActionsRequested = true;
		Close();
	}
	else if(MenuAction == MENU_ITEM_PASSWORDS)
	{
		m_MenuOpen = false;
		m_ShowBinds = false;
		m_ShowPasswords = true;
	}
	else if(MenuAction == MENU_ITEM_BINDS)
	{
		m_MenuOpen = false;
		m_ShowPasswords = false;
		m_ShowBinds = true;
	}
	else if(MenuAction == MENU_ITEM_DISCORD)
	{
		pClient->ViewLink("https://discord.gg/gH4Qhgjtah");
		m_MenuOpen = false;
	}
	else if(MenuAction == MENU_ITEM_GITHUB)
	{
		pClient->ViewLink("https://github.com/faffa81/FeX-2026");
		m_MenuOpen = false;
	}
	else if(MenuAction == MENU_ITEM_CHANGELOG)
	{
		pClient->ViewLink("https://faffa81.github.io/FeXSite/changelog");
		m_MenuOpen = false;
	}
	else if(MenuAction == MENU_ITEM_CLOSE)
	{
		Close();
	}

	if(m_CelebrateRequested)
	{
		m_CelebrateRequested = false;
		pGameClient->m_EasterEggs.Celebrate();
		Close();
	}

	const float PasswordReveal = OpenAmount(&m_PasswordCloseButton, m_ShowPasswords);
	if(m_ShowPasswords || PasswordReveal > 0.001f)
		RenderPasswords(pUi, pGameClient, PasswordReveal);

	const float BindsReveal = OpenAmount(&m_BindsCloseButton, m_ShowBinds);
	if(m_ShowBinds || BindsReveal > 0.001f)
		RenderBinds(pUi, BindsReveal);
}
