#include "fex_clickgui.h"

#include <base/str.h>
#include <base/time.h>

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
	constexpr float PANEL_MAX_WIDTH = 880.0f;
	constexpr float PANEL_MAX_HEIGHT = 580.0f;
	constexpr float HEADER_HEIGHT = 66.0f;
	constexpr float FOOTER_HEIGHT = 30.0f;
	constexpr float RAIL_WIDTH = 172.0f;
	constexpr float ROW_GAP = 6.0f;

	ColorRGBA Red() { return ColorRGBA(0.91f, 0.16f, 0.22f, 1.0f); }
	ColorRGBA RedDeep() { return ColorRGBA(0.52f, 0.04f, 0.10f, 1.0f); }

	SLabelProperties TextProps(ColorRGBA Color, float MaxWidth = -1.0f, bool Ellipsis = false)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		if(MaxWidth > 0.0f)
		{
			Props.m_MaxWidth = MaxWidth;
			Props.m_EnableWidthCheck = false;
			Props.m_EllipsisAtEnd = Ellipsis;
		}
		return Props;
	}

	SLabelProperties GlassProps(ColorRGBA Color, ETextGlassStyle Style, float Strength = 1.0f)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		Props.m_GlassStyle = Style;
		Props.m_GlassStrength = Strength;
		return Props;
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
	 * The default ClickGUI look: a red gradient that drifts. The bands are drawn
	 * with the existing rounded rect primitive instead of a shader, so it works
	 * on every backend and in the fallback path without glass support.
	 */
	void DrawDynamicGradient(CUi *pUi, const CUIRect &Panel, float Rounding, float Reveal, float Time)
	{
		IGraphics *pGraphics = pUi->Graphics();
		if(pGraphics == nullptr || Reveal <= 0.001f)
			return;

		const bool Dynamics = g_Config.m_FexClickGuiDynamics != 0 && !CAnimations::ReducedMotion() && !CAnimations::Off();

		CUIRect Upper, Lower;
		Panel.HSplitTop(Panel.h * 0.58f, &Upper, &Lower);
		Upper.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.16f * Reveal), IGraphics::CORNER_T, Rounding);
		Lower.Draw(ColorRGBA(RedDeep().r, RedDeep().g, RedDeep().b, 0.12f * Reveal), IGraphics::CORNER_B, Rounding);

		// A soft glow in the top-left corner that breathes slowly. This is the
		// part that keeps the panel from reading as a flat red rectangle.
		const float Pulse = Dynamics ? 0.5f + 0.5f * std::sin(Time * 0.9f) : 0.5f;
		CUIRect Glow;
		Glow.x = Panel.x + Panel.w * 0.04f;
		Glow.y = Panel.y + Panel.h * 0.02f;
		Glow.w = Panel.w * 0.42f;
		Glow.h = Panel.h * 0.34f;
		Glow.Draw(ColorRGBA(Red().r, Red().g, Red().b, (0.06f + 0.05f * Pulse) * Reveal), IGraphics::CORNER_ALL, 80.0f);

		// Moving sheen: one slanted band that travels across the header once every
		// few seconds. It is clipped to the panel, so the rounded corners stay.
		if(Dynamics)
		{
			const float Phase = (float)(std::fmod(Time * 0.18f, 1.0f));
			const float BandWidth = Panel.w * 0.30f;
			const float X = Panel.x - BandWidth + (Panel.w + BandWidth * 2.0f) * Phase;
			const float Skew = Panel.h * 0.55f;

			CUIRect Clip;
			Clip.x = Panel.x + 1.0f;
			Clip.y = Panel.y + 1.0f;
			Clip.w = Panel.w - 2.0f;
			Clip.h = Panel.h - 2.0f;
			pUi->ClipEnable(&Clip);

			pGraphics->TextureClear();
			pGraphics->TrianglesBegin();
			pGraphics->SetColor4(ColorRGBA(1.0f, 1.0f, 1.0f, 0.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f * Reveal), ColorRGBA(1.0f, 1.0f, 1.0f, 0.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.02f * Reveal));
			IGraphics::CFreeformItem Item(
				X, Panel.y,
				X + BandWidth * 0.7f, Panel.y,
				X - Skew, Panel.y + Panel.h,
				X + BandWidth * 0.7f - Skew, Panel.y + Panel.h);
			pGraphics->QuadsDrawFreeform(&Item, 1);
			pGraphics->TrianglesEnd();
			pUi->ClipDisable();
		}

		// One lit hairline on top, like the glass cards.
		CUIRect Line;
		Line.x = Panel.x + Rounding;
		Line.y = Panel.y;
		Line.w = std::max(0.0f, Panel.w - 2.0f * Rounding);
		Line.h = 1.0f;
		Line.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.22f * Reveal), IGraphics::CORNER_NONE, 0.0f);
	}

	void DrawChevron(CUi *pUi, const CUIRect &Rect, bool Open, ColorRGBA Color)
	{
		pUi->RenderFeXFontIcon(Rect, Open ? FontIcon::CHEVRON_DOWN : FontIcon::CHEVRON_RIGHT, std::min(Rect.h, 9.0f), Color);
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
	m_Scroll.Reset();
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
	g_Config.m_FexClickGui = 0;
	m_Search.Clear();
	m_Search.Deactivate();
}

void CFeXClickGui::DoCategoryRail(CUi *pUi, const CUIRect &Rail, float Alpha)
{
	const float RowHeight = 40.0f;
	CUIRect Column = Rail;
	for(int Category = 0; Category < (int)EFeXCategory::NUM; Category++)
	{
		CUIRect Row;
		Column.HSplitTop(RowHeight, &Row, &Column);
		Column.HSplitTop(ROW_GAP, nullptr, &Column);

		const bool Selected = m_SelectedCategory == Category;
		const bool Hovered = pUi->HotItem() == &m_aCategoryButtons[Category];

		if(Selected)
			Row.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.20f * Alpha), IGraphics::CORNER_ALL, 9.0f);
		else if(Hovered)
			Row.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.05f * Alpha), IGraphics::CORNER_ALL, 9.0f);

		// Accent bar on the selected category, the same marker the dashboard uses.
		if(Selected)
		{
			CUIRect Bar;
			Bar.x = Row.x + 2.0f;
			Bar.y = Row.y + 10.0f;
			Bar.w = 3.0f;
			Bar.h = Row.h - 20.0f;
			Bar.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.95f * Alpha), IGraphics::CORNER_ALL, 1.5f);
		}

		CUIRect Icon, Label, Chevron;
		Row.Margin(10.0f, &Row);
		Row.VSplitLeft(18.0f, &Icon, &Row);
		Row.VSplitRight(14.0f, &Row, &Chevron);
		// The count sits left of the chevron, not under it, so the two never
		// overlap on narrow rails.
		CUIRect Count;
		Row.VSplitRight(22.0f, &Row, &Count);
		Label = Row;

		const ColorRGBA Color = Selected ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f * Alpha) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.62f * Alpha);
		pUi->RenderFeXFontIcon(Icon, FeXModules::CategoryIcon((EFeXCategory)Category), 12.0f, Color);
		pUi->DoLabel(&Label, Localize(FeXModules::CategoryName((EFeXCategory)Category)), 9.5f, TEXTALIGN_ML, TextProps(Color, Label.w, true));

		char aCount[16];
		str_format(aCount, sizeof(aCount), "%d", FeXModules::CountInCategory((EFeXCategory)Category));
		pUi->DoLabel(&Count, aCount, 8.0f, TEXTALIGN_MR, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.34f * Alpha)));

		if(pUi->DoButtonLogic(&m_aCategoryButtons[Category], 0, &Row, BUTTONFLAG_LEFT))
		{
			if(Selected)
				m_aCategoryOpen[Category] = !m_aCategoryOpen[Category];
			else
			{
				m_SelectedCategory = Category;
				m_aCategoryOpen[Category] = true;
			}
			m_Scroll.Reset();
		}

		const bool Open = m_aCategoryOpen[Category];
		CUIRect Arrow;
		Arrow.x = Chevron.x;
		Arrow.y = Chevron.y + (Chevron.h - 9.0f) * 0.5f;
		Arrow.w = 9.0f;
		Arrow.h = 9.0f;
		DrawChevron(pUi, Arrow, Open, ColorRGBA(1.0f, 1.0f, 1.0f, (Selected ? 0.65f : 0.35f) * Alpha));
	}
}

bool CFeXClickGui::DoSettingRow(CUi *pUi, const CUIRect &Row, const SFeXSetting &Setting, int UniqueIndex)
{
	if(Row.w < 60.0f || Row.h < 10.0f)
		return false;

	bool Changed = false;
	const void *pId = &m_aSettingButtons[UniqueIndex];

	if(Setting.m_Type == EFeXSettingType::TOGGLE)
	{
		CUIRect Label, Control;
		Row.VSplitRight(48.0f, &Label, &Control);
		CUIRect Track;
		Track.w = 32.0f;
		Track.h = 16.0f;
		Track.x = Control.x + (Control.w - Track.w) * 0.5f;
		Track.y = Row.y + (Row.h - Track.h) * 0.5f;

		CAnimator &Animator = CAnimations::Animator(pId);
		Animator.Select(*Setting.m_pValue != 0);
		Animator.Hover(pUi->HotItem() == pId);
		const bool Instant = CAnimations::ReducedMotion() || CAnimations::Off();
		const float Selected = Instant ? (*Setting.m_pValue != 0 ? 1.0f : 0.0f) : Animator.SelectValue();
		const float Hover = Instant ? (pUi->HotItem() == pId ? 1.0f : 0.0f) : Animator.HoverValue();

		pUi->RenderFeXToggle(Track, Selected, Hover, 1.0f);
		pUi->DoLabel(&Label, Localize(Setting.m_pLabel), 9.0f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), Label.w, true));

		if(pUi->DoButtonLogic(pId, 0, &Row, BUTTONFLAG_LEFT))
		{
			*Setting.m_pValue = *Setting.m_pValue ? 0 : 1;
			Changed = true;
		}
		return Changed;
	}

	if(Setting.m_Type == EFeXSettingType::CHOICE)
	{
		CUIRect Label, Control;
		Row.VSplitLeft(Row.w * 0.42f, &Label, &Control);
		pUi->DoLabel(&Label, Localize(Setting.m_pLabel), 9.0f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), Label.w, true));

		const int Count = std::max(1, Setting.m_NumChoices);
		const float Gap = 4.0f;
		const float Width = (Control.w - Gap * (Count - 1)) / Count;
		CUIRect Remaining = Control;
		for(int i = 0; i < Count; i++)
		{
			CUIRect Choice;
			Remaining.VSplitLeft(Width, &Choice, &Remaining);
			if(i < Count - 1)
				Remaining.VSplitLeft(Gap, nullptr, &Remaining);
			const bool Active = *Setting.m_pValue == i;
			const ColorRGBA Fill = Active ? ColorRGBA(Red().r, Red().g, Red().b, 0.62f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.07f);
			Choice.Draw(Fill, IGraphics::CORNER_ALL, 6.0f);
			pUi->DoLabel(&Choice, Localize(Setting.m_apChoices[i]), 8.0f, TEXTALIGN_MC, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f), Choice.w, true));
			if(pUi->DoButtonLogic(&m_aChoiceButtons[UniqueIndex * 4 + i], 0, &Choice, BUTTONFLAG_LEFT))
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
	CUIRect LabelRow, TrackRow;
	Row.HSplitTop(Row.h * 0.55f, &LabelRow, &TrackRow);
	CUIRect Label, Value;
	LabelRow.VSplitRight(90.0f, &Label, &Value);
	pUi->DoLabel(&Label, Localize(Setting.m_pLabel), 9.0f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.82f), Label.w, true));

	char aValue[32];
	if(Setting.m_Type == EFeXSettingType::TICKS)
		str_format(aValue, sizeof(aValue), "%.2f ticks", *Setting.m_pValue / 100.0f);
	else
		str_format(aValue, sizeof(aValue), "%d%s", *Setting.m_pValue, Setting.m_pSuffix != nullptr ? Setting.m_pSuffix : "");
	pUi->DoLabel(&Value, aValue, 8.0f, TEXTALIGN_MR, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f)));

	CUIRect Track = TrackRow;
	Track.HMargin(std::max(0.0f, TrackRow.h * 0.5f - 2.0f), &Track);
	Track.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f), IGraphics::CORNER_ALL, 2.0f);

	const float Range = (float)std::max(1, Setting.m_Max - Setting.m_Min);
	const float Value01 = std::clamp((*Setting.m_pValue - Setting.m_Min) / Range, 0.0f, 1.0f);

	CUIRect Fill = Track;
	Fill.w = Track.w * Value01;
	if(Fill.w > 0.5f)
		Fill.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.92f), IGraphics::CORNER_ALL, 2.0f);

	CUIRect Knob;
	Knob.w = 9.0f;
	Knob.h = 9.0f;
	Knob.x = Track.x + (Track.w - Knob.w) * Value01;
	Knob.y = Track.y + (Track.h - Knob.h) * 0.5f;
	Knob.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f), IGraphics::CORNER_ALL, 4.5f);

	// MouseHovered also respects the scroll clip, so a track scrolled under the
	// footer cannot be dragged through it.
	if(pUi->MouseHovered(&Track) && pUi->MouseButton(0))
	{
		const float Mouse01 = std::clamp((pUi->MouseX() - Track.x) / std::max(1.0f, Track.w), 0.0f, 1.0f);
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

void CFeXClickGui::DoModule(CUi *pUi, CScrollRegion &Scroll, CUIRect &Content, const SFeXModule &Module, int ModuleIndex, float Alpha)
{
	const float HeaderHeight = 44.0f;
	const bool Searching = !m_Search.IsEmpty();
	const bool Open = m_aModuleOpen[ModuleIndex] || Searching;

	const float CardHeight = HeaderHeight + (Open ? 14.0f + Module.m_NumSettings * 34.0f : 0.0f);
	CUIRect Card;
	Content.HSplitTop(CardHeight, &Card, &Content);
	Content.HSplitTop(ROW_GAP, nullptr, &Content);

	if(!Scroll.AddRect(Card))
		return;

	const bool Hovered = pUi->HotItem() == &m_aModuleButtons[ModuleIndex];
	Card.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, (0.035f + 0.02f * (Hovered ? 1.0f : 0.0f)) * Alpha), IGraphics::CORNER_ALL, 10.0f);
	Card.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.015f * Alpha), IGraphics::CORNER_ALL, 10.0f);

	CUIRect Header = Card;
	Header.h = HeaderHeight;
	// The whole header is the hit target, including the chevron and the padding.
	CUIRect HeaderHit = Header;
	CUIRect Title, Chevron;
	Header.Margin(12.0f, &Header);
	Header.VSplitRight(16.0f, &Header, &Chevron);
	Title = Header;

	CUIRect Name, Description;
	Title.HSplitTop(Title.h * 0.55f, &Name, &Description);
	CUIRect Mark;
	Name.VSplitLeft(4.0f, &Mark, &Name);
	Name.VSplitLeft(6.0f, nullptr, &Name);
	pUi->DoLabel(&Name, Localize(Module.m_pName), 10.5f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Alpha), Name.w, true));
	pUi->DoLabel(&Description, Localize(Module.m_pDescription), 8.0f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f * Alpha), Description.w, true));

	CUIRect Arrow;
	Arrow.x = Chevron.x;
	Arrow.y = Chevron.y + (Chevron.h - 10.0f) * 0.5f;
	Arrow.w = 10.0f;
	Arrow.h = 10.0f;
	DrawChevron(pUi, Arrow, Open, ColorRGBA(1.0f, 1.0f, 1.0f, 0.45f * Alpha));

	if(pUi->DoButtonLogic(&m_aModuleButtons[ModuleIndex], 0, &HeaderHit, BUTTONFLAG_LEFT))
		m_aModuleOpen[ModuleIndex] = !m_aModuleOpen[ModuleIndex];

	if(!Open)
		return;

	CUIRect Settings = Card;
	Settings.HSplitTop(HeaderHeight, nullptr, &Settings);
	Settings.Margin(12.0f, &Settings);
	Settings.HSplitTop(2.0f, nullptr, &Settings);

	for(int SettingIndex = 0; SettingIndex < Module.m_NumSettings; SettingIndex++)
	{
		CUIRect Row;
		Settings.HSplitTop(30.0f, &Row, &Settings);
		Settings.HSplitTop(4.0f, nullptr, &Settings);
		const int UniqueIndex = ModuleIndex * FeXModules::MAX_SETTINGS + SettingIndex;
		DoSettingRow(pUi, Row, Module.m_pSettings[SettingIndex], UniqueIndex);
	}
}

void CFeXClickGui::Render(CUi *pUi, const CUIRect &Screen)
{
	// In game the HUD leaves its own world-space screen mapping behind, while
	// the UI measures and hit-tests in its 600-high space. Restore that mapping
	// before anything is drawn or clicked.
	pUi->MapScreen();

	const float Reveal = OpenAmount(&m_CloseButton, m_Open);
	if(Reveal <= 0.001f)
		return;
	if(!m_Open)
		return;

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
	Screen.Draw(ColorRGBA(0.02f, 0.01f, 0.02f, 0.52f * Reveal), IGraphics::CORNER_NONE, 0.0f);

	CUIRect Panel;
	Panel.w = std::min(PANEL_MAX_WIDTH, Screen.w - 48.0f);
	Panel.h = std::min(PANEL_MAX_HEIGHT, Screen.h - 48.0f);
	Panel.x = Screen.x + (Screen.w - Panel.w) * 0.5f;
	Panel.y = Screen.y + (Screen.h - Panel.h) * 0.5f + (1.0f - Reveal) * 16.0f;

	const int GlassOverride = g_Config.m_FexClickGuiGlass == 0 ? 1 : g_Config.m_FexClickGuiGlass == 1 ? 2 : 3;
	pUi->RenderFeXGlass(Panel, 16.0f, EUiGlassSurface::PANEL, false, GlassOverride, Reveal);
	DrawDynamicGradient(pUi, Panel, 16.0f, Reveal, Time);

	CUIRect Header, Body, Footer;
	Panel.HSplitTop(HEADER_HEIGHT, &Header, &Body);
	Body.HSplitBottom(FOOTER_HEIGHT, &Body, &Footer);

	// ------------------------------------------------------------------ header
	{
		CUIRect Mark, Title, Subtitle, Search, CloseArea;
		Header.Margin(16.0f, &Header);
		Header.VSplitLeft(34.0f, &Mark, &Header);
		Mark.h = 34.0f;
		Mark.y = Header.y + (Header.h - Mark.h) * 0.5f;
		Mark.Draw(ColorRGBA(Red().r, Red().g, Red().b, 0.92f * Reveal), IGraphics::CORNER_ALL, 9.0f);
		pUi->DoLabel(&Mark, "F", 19.0f, TEXTALIGN_MC, GlassProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f * Reveal), ETextGlassStyle::LIQUID_GLASS));

		Header.VSplitLeft(10.0f, nullptr, &Header);
		Header.VSplitRight(30.0f, &Header, &CloseArea);
		Header.VSplitRight(220.0f, &Header, &Search);
		Header.VSplitRight(10.0f, &Header, nullptr);

		Title = Header;
		Subtitle = Header;
		Title.h = Header.h * 0.58f;
		Subtitle.HSplitTop(Header.h * 0.58f, nullptr, &Subtitle);
		pUi->DoLabel(&Title, "FeX ClickGUI", 15.0f, TEXTALIGN_ML, GlassProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.97f * Reveal), ETextGlassStyle::FROSTED_GLASS, 0.7f));
		pUi->DoLabel(&Subtitle, Localize("Every FeX feature in one place"), 7.5f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Reveal), Subtitle.w, true));

		CUIRect SearchBox = Search;
		SearchBox.h = 28.0f;
		SearchBox.y = Search.y + (Search.h - SearchBox.h) * 0.5f;
		SearchBox.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.06f * Reveal), IGraphics::CORNER_ALL, 7.0f);
		CUIRect Icon, Edit;
		SearchBox.Margin(8.0f, &SearchBox);
		SearchBox.VSplitLeft(12.0f, &Icon, &Edit);
		SearchBox.VSplitLeft(6.0f, nullptr, &Edit);
		pUi->RenderFeXFontIcon(Icon, FontIcon::MAGNIFYING_GLASS, 8.5f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Reveal));
		m_Search.SetEmptyText(Localize("Search modules"));
		pUi->DoEditBox_Search(&m_Search, &Edit, 8.5f, false);

		CUIRect CloseBox;
		CloseBox.w = 22.0f;
		CloseBox.h = 22.0f;
		CloseBox.x = CloseArea.x + (CloseArea.w - CloseBox.w) * 0.5f;
		CloseBox.y = CloseArea.y + (CloseArea.h - CloseBox.h) * 0.5f;
		CloseBox.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, (pUi->HotItem() == &m_CloseButton ? 0.14f : 0.06f) * Reveal), IGraphics::CORNER_ALL, 6.0f);
		pUi->RenderFeXFontIcon(CloseBox, FontIcon::XMARK, 9.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.72f * Reveal));
		if(pUi->DoButtonLogic(&m_CloseButton, 0, &CloseBox, BUTTONFLAG_LEFT))
			Close();
	}

	// -------------------------------------------------------------------- body
	{
		CUIRect Rail, Content;
		Body.Margin(16.0f, &Body);
		Body.VSplitLeft(RAIL_WIDTH, &Rail, &Content);
		Body.VSplitLeft(18.0f, nullptr, &Content);

		Rail.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.16f * Reveal), IGraphics::CORNER_ALL, 12.0f);
		CUIRect RailInner = Rail;
		RailInner.Margin(8.0f, &RailInner);
		DoCategoryRail(pUi, RailInner, Reveal);

		// Content header: the selected category is itself collapsible, which is
		// what makes the categories expandable and closeable.
		const EFeXCategory Category = (EFeXCategory)m_SelectedCategory;
		CUIRect CategoryHeader;
		Content.HSplitTop(30.0f, &CategoryHeader, &Content);
		Content.HSplitTop(6.0f, nullptr, &Content);

		CUIRect CategoryTitle, CategoryMeta, CategoryChevron;
		CategoryHeader.VSplitRight(18.0f, &CategoryHeader, &CategoryChevron);
		CategoryHeader.VSplitRight(80.0f, &CategoryTitle, &CategoryMeta);
		pUi->DoLabel(&CategoryTitle, Localize(FeXModules::CategoryName(Category)), 14.0f, TEXTALIGN_ML, GlassProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Reveal), ETextGlassStyle::LIQUID_GLASS, 0.55f));

		char aCount[48];
		str_format(aCount, sizeof(aCount), Localize("%d modules"), FeXModules::CountInCategory(Category));
		pUi->DoLabel(&CategoryMeta, aCount, 8.0f, TEXTALIGN_MR, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f * Reveal)));

		CUIRect CategoryArrow;
		CategoryArrow.x = CategoryChevron.x;
		CategoryArrow.y = CategoryChevron.y + (CategoryChevron.h - 10.0f) * 0.5f;
		CategoryArrow.w = 10.0f;
		CategoryArrow.h = 10.0f;
		DrawChevron(pUi, CategoryArrow, m_aCategoryOpen[m_SelectedCategory], ColorRGBA(1.0f, 1.0f, 1.0f, 0.55f * Reveal));
		if(pUi->DoButtonLogic(&m_CategoryHeaderButton, 0, &CategoryHeader, BUTTONFLAG_LEFT))
			m_aCategoryOpen[m_SelectedCategory] = !m_aCategoryOpen[m_SelectedCategory];

		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 44.0f;
		ScrollParams.m_ScrollbarMargin = 3.0f;
		ScrollParams.m_SliderMinSize = 26.0f;
		ScrollParams.m_RailBgColor = ColorRGBA(1.0f, 1.0f, 1.0f, 0.10f);
		ScrollParams.m_SliderColor = ColorRGBA(Red().r, Red().g, Red().b, 0.75f);
		ScrollParams.m_SliderColorHover = ColorRGBA(Red().r, Red().g, Red().b, 0.95f);
		ScrollParams.m_SliderColorGrabbed = ColorRGBA(1.0f, 1.0f, 1.0f, 0.85f);
		m_Scroll.Begin(&Content, &ScrollParams);
		const bool Searching = !m_Search.IsEmpty();
		bool AnyShown = false;
		for(int i = 0; i < FeXModules::Count(); i++)
		{
			const SFeXModule &Module = FeXModules::Get(i);
			if(Searching)
			{
				if(!FeXModules::Matches(Module, m_Search.GetString()))
					continue;
				DoModule(pUi, m_Scroll, Content, Module, i, Reveal);
				AnyShown = true;
				continue;
			}
			if(Module.m_Category != Category || !m_aCategoryOpen[m_SelectedCategory])
				continue;
			DoModule(pUi, m_Scroll, Content, Module, i, Reveal);
			AnyShown = true;
		}

		if(!AnyShown)
		{
			CUIRect Empty;
			Content.HSplitTop(60.0f, &Empty, &Content);
			if(m_Scroll.AddRect(Empty))
				pUi->DoLabel(&Empty, Searching ? Localize("No module matches your search.") : Localize("This category is collapsed."), 9.0f, TEXTALIGN_MC, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.38f * Reveal)));
		}
		m_Scroll.End();
	}

	// ------------------------------------------------------------------ footer
	{
		Footer.Margin(16.0f, &Footer);
		CUIRect Hint, Path;
		Footer.VSplitRight(250.0f, &Hint, &Path);
		pUi->DoLabel(&Hint, Localize("F7 opens and closes the ClickGUI. Search filters every module."), 7.5f, TEXTALIGN_ML, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.34f * Reveal), Hint.w, true));
		pUi->DoLabel(&Path, Localize("Saved to FeX/configs/settings_fex.cfg"), 7.5f, TEXTALIGN_MR, TextProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.28f * Reveal), Path.w, true));
	}
}
