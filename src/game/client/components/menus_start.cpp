/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus_start.h"

#include <base/color.h>
#include <base/net.h>
#include <base/time.h>

#include <engine/client/updater.h>
#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/shared/config.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <generated/client_data.h>

#include <game/client/animstate.h>
#include <game/client/components/skins.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_theme.h>
#include <game/client/ui_widgets.h>
#include <game/localization.h>
#include <game/version.h>

#include <algorithm>
#include <cmath>

namespace
{
	constexpr float CARD_GAP = 10.0f;
	constexpr int WIDGET_CLOCK = 1 << 0;
	constexpr int WIDGET_PLAY = 1 << 1;
	constexpr int WIDGET_NEWS = 1 << 3;

	SLabelProperties LabelProps(ColorRGBA Color)
	{
		SLabelProperties Props;
		Props.SetColor(Color);
		return Props;
	}

	ColorRGBA AccentColor()
	{
		return color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiColor, true)).WithAlpha(1.0f);
	}

	const char *Icon(const char *pIcon)
	{
		return g_Config.m_ClShowStartMenuImages ? pIcon : nullptr;
	}

	CUIRect TakeTop(CUIRect *pRect, float Height, float Gap = CARD_GAP)
	{
		CUIRect Result;
		const float Cut = std::clamp(Height, 0.0f, std::max(pRect->h, 0.0f));
		pRect->HSplitTop(Cut, &Result, pRect);
		pRect->HSplitTop(std::clamp(Gap, 0.0f, std::max(pRect->h, 0.0f)), nullptr, pRect);
		return Result;
	}

	const char *BackgroundName(int Style)
	{
		switch(Style)
		{
		case 1: return Localize("Aurora");
		case 2: return Localize("Dusk");
		case 3: return Localize("Mint");
		case 4: return Localize("Accent");
		case 0:
		default: return Localize("Menu map");
		}
	}
} // namespace

bool CMenusStart::DoPlayerCard(CButtonContainer *pId, const CUIRect &Rect)
{
	if(Rect.w < 8.0f || Rect.h < 8.0f)
		return false;

	const bool Hovered = Ui()->HotItem() == pId;
	const bool Pressed = Hovered && Ui()->MouseButton(0);
	CAnimator &Animator = CAnimations::Animator(pId);
	Animator.Hover(Hovered);
	Animator.Press(Pressed);
	Animator.Reveal(1.0f);
	const bool Instant = CAnimations::ReducedMotion() || CAnimations::Off();
	const float Hover = Instant ? (Hovered ? 1.0f : 0.0f) : Animator.HoverValue();
	const float Press = Instant ? (Pressed ? 1.0f : 0.0f) : Animator.PressValue();
	const float Reveal = Instant ? 1.0f : Animator.RevealValue();

	CUIRect Surface = Rect;
	const float Scale = 1.0f + 0.005f * Hover - 0.008f * Press;
	Surface.w *= Scale;
	Surface.h *= Scale;
	Surface.x = Rect.x + (Rect.w - Surface.w) * 0.5f;
	Surface.y = Rect.y + (Rect.h - Surface.h) * 0.5f;

	Surface.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, (0.045f + 0.045f * Hover) * Reveal), IGraphics::CORNER_ALL, 10.0f);
	if(Hovered)
		Ui()->RenderFeXGlass(Surface, 10.0f, EUiGlassSurface::BUTTON);
	Ui()->RenderFeXButtonShine(Surface, 10.0f, pId, Hovered);

	CUIRect Inner;
	Surface.Margin(7.0f, &Inner);
	CUIRect Avatar, Chevron, Texts;
	Inner.VSplitLeft(Inner.h, &Avatar, &Texts);
	Texts.VSplitLeft(8.0f, nullptr, &Texts);
	Texts.VSplitRight(14.0f, &Texts, &Chevron);

	// The skin sits directly on the card. The old accent tile behind it read as a
	// green background block, so no plate is drawn here anymore.

	// The profile card shows the real skin instead of a generic user glyph, and
	// the eyes follow the pointer like the tee preview in the Tee settings.
	const CSkin *pSkin = GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin);
	if(pSkin != nullptr)
	{
		CTeeRenderInfo TeeInfo;
		TeeInfo.Apply(pSkin);
		TeeInfo.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
		TeeInfo.m_Size = Avatar.h * 1.05f;

		vec2 OffsetToMid;
		CRenderTools::GetRenderTeeOffsetToRenderedTee(CAnimState::GetIdle(), &TeeInfo, OffsetToMid);
		const vec2 TeePos = vec2(Avatar.Center().x, Avatar.Center().y + OffsetToMid.y);
		const vec2 Delta = Ui()->MousePos() - TeePos;
		const float Distance = length(Delta);
		const vec2 TeeDirection = Distance > 0.5f ? normalize(Delta) : vec2(1.0f, 0.0f);
		RenderTools()->RenderTee(CAnimState::GetIdle(), &TeeInfo, Distance < 22.0f ? EMOTE_HAPPY : EMOTE_NORMAL, TeeDirection, TeePos, Reveal);
	}
	else
	{
		Ui()->RenderFeXFontIcon(Avatar, FontIcon::USER, std::min(Avatar.h * 0.5f, 16.0f), ColorRGBA(1.0f, 1.0f, 1.0f, 0.9f * Reveal));
	}

	Chevron.x += Hover * 2.5f;
	Ui()->RenderFeXFontIcon(Chevron, FontIcon::CHEVRON_RIGHT, 8.0f, ColorRGBA(1.0f, 1.0f, 1.0f, (0.26f + 0.34f * Hover) * Reveal));

	CUIRect Name, Subtitle;
	Texts.HSplitMid(&Name, &Subtitle, 0.0f);

	const char *pName = g_Config.m_PlayerName[0] != '\0' ? g_Config.m_PlayerName : Localize("Player");
	const char *pSubtitle = g_Config.m_PlayerClan[0] != '\0' ? g_Config.m_PlayerClan : Localize("Edit profile");

	SLabelProperties NameProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f * Reveal));
	NameProps.m_MaxWidth = Name.w;
	NameProps.m_EllipsisAtEnd = true;
	NameProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Name, pName, 10.0f, TEXTALIGN_ML, NameProps);

	SLabelProperties ClanProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.52f * Reveal));
	ClanProps.m_MaxWidth = Subtitle.w;
	ClanProps.m_EllipsisAtEnd = true;
	ClanProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Subtitle, pSubtitle, 8.0f, TEXTALIGN_ML, ClanProps);

	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoNavItem(CButtonContainer *pId, CUIRect *pRect, const char *pIcon, const char *pText, bool Active, bool Small)
{
	const float Height = Small ? 23.0f : 29.0f;
	const float Gap = Small ? 2.0f : 3.0f;

	CUIRect Item, Rest;
	pRect->HSplitTop(Height, &Item, &Rest);
	Rest.HSplitTop(Gap, nullptr, &Rest);
	*pRect = Rest;

	const bool Hovered = Ui()->HotItem() == pId;
	CAnimator &Animator = CAnimations::Animator(pId);
	Animator.Hover(Hovered);
	Animator.Select(Active);
	Animator.Reveal(1.0f);
	const bool Instant = CAnimations::ReducedMotion() || CAnimations::Off();
	const float Hover = Instant ? (Hovered ? 1.0f : 0.0f) : Animator.HoverValue();
	const float Selected = Instant ? (Active ? 1.0f : 0.0f) : Animator.SelectValue();
	const float Reveal = Instant ? 1.0f : Animator.RevealValue();

	// Rows keep a quiet resting fill so they read as buttons, not just text.
	const float Fill = std::max(0.016f + Hover * 0.055f, Selected * 0.10f) * Reveal;
	if(Fill > 0.001f)
		Item.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, Fill), IGraphics::CORNER_ALL, 7.0f);
	if(Selected > 0.01f)
		Item.Draw(AccentColor().WithAlpha(0.055f * Selected * Reveal), IGraphics::CORNER_ALL, 7.0f);
	if(Hovered && Hover > 0.3f)
		Ui()->RenderFeXGlass(Item, 7.0f, EUiGlassSurface::BUTTON);

	if(Selected > 0.01f)
	{
		// The accent bar grows out of the row center instead of popping in.
		const float BarHeight = (Item.h - 8.0f) * (0.30f + 0.70f * Selected) * Reveal;
		CUIRect Bar;
		Bar.x = Item.x + 1.0f;
		Bar.y = Item.y + (Item.h - BarHeight) * 0.5f;
		Bar.w = 2.0f;
		Bar.h = BarHeight;
		Bar.Draw(AccentColor().WithAlpha(0.95f * Selected * Reveal), IGraphics::CORNER_ALL, 1.0f);
	}
	Ui()->RenderFeXButtonShine(Item, 7.0f, pId, Hovered);

	CUIRect IconRect, Label;
	Item.VSplitLeft(26.0f, &IconRect, &Label);
	IconRect.VSplitLeft(9.0f, nullptr, &IconRect);
	IconRect.x += Hover * 2.0f;
	Label.x += Hover * 4.0f;
	Label.w = std::max(0.0f, Label.w - Hover * 4.0f);
	ColorRGBA Color = Active ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f) : Hovered ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.86f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.56f);
	Color.a *= Reveal;
	if(pIcon != nullptr)
		Ui()->RenderFeXFontIcon(IconRect, pIcon, (Small ? 10.5f : 11.5f) * (1.0f + 0.10f * Hover), Color);
	SLabelProperties Props = LabelProps(Color);
	Props.m_MaxWidth = Label.w;
	Props.m_EllipsisAtEnd = true;
	Props.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Label, pText, (Small ? 8.5f : 9.5f) * (1.0f + 0.03f * Hover), TEXTALIGN_ML, Props);

	return Ui()->DoButtonLogic(pId, 0, &Item, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoLogo(CButtonContainer *pId, const CUIRect &HeaderRect)
{
	const bool Hovered = Ui()->HotItem() == pId;
	CAnimator &Animator = CAnimations::Animator(pId);
	Animator.Hover(Hovered);
	const bool NoMotion = CAnimations::ReducedMotion() || CAnimations::Off();
	const float Hover = NoMotion ? 0.0f : Animator.HoverValue();

	CUIRect Logo = HeaderRect;
	Logo.w = std::min(240.0f, HeaderRect.w * 0.55f);
	Logo.h = std::min(44.0f, HeaderRect.h);

	const float Scale = 1.0f + Hover * 0.035f;
	const float MarkSize = std::min(34.0f, Logo.h - 2.0f) * Scale;
	const float CenterY = Logo.y + Logo.h * 0.5f;
	CUIRect Mark;
	Mark.x = Logo.x;
	Mark.y = CenterY - MarkSize * 0.5f;
	Mark.w = MarkSize;
	Mark.h = MarkSize;

	if(Hover > 0.01f)
		Mark.Draw(AccentColor().WithAlpha(0.12f * Hover), IGraphics::CORNER_ALL, 12.0f);

	// The real FeX app icon, not a letter tile. The png carries its own rounded
	// shape and glow, so it only needs a quiet dark seat to sit on.
	Mark.Draw(ColorRGBA(0.0f, 0.0f, 0.0f, 0.16f), IGraphics::CORNER_ALL, 9.0f);
	static IGraphics::CTextureHandle s_FeXLogo = Graphics()->LoadTexture("fex_logo.png", IStorage::TYPE_ALL);
	if(s_FeXLogo.IsValid())
	{
		Graphics()->TextureSet(s_FeXLogo);
		Graphics()->QuadsBegin();
		Graphics()->SetColor(1.0f, 1.0f, 1.0f, 0.97f);
		IGraphics::CQuadItem LogoQuad(Mark.x, Mark.y, Mark.w, Mark.h);
		Graphics()->QuadsDrawTL(&LogoQuad, 1);
		Graphics()->QuadsEnd();
	}
	else
	{
		Ui()->DoLabel(&Mark, "F", 17.0f, TEXTALIGN_MC, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f)));
	}

	CUIRect Wordmark, Version;
	Wordmark.x = Mark.x + Mark.w + 9.0f;
	Wordmark.y = Logo.y + 3.0f;
	Wordmark.w = Logo.w - Mark.w - 9.0f;
	Wordmark.h = 25.0f;
	Version = Wordmark;
	Version.y += 23.0f;
	Version.h = 10.0f;

	Ui()->RenderFeXButtonShine(Logo, 10.0f, pId, Hovered);
	Ui()->DoLabel(&Wordmark, "FeX", 21.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.98f)));
	Ui()->DoLabel(&Version, CLIENT_RELEASE_VERSION, 8.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f)));

	return Ui()->DoButtonLogic(pId, 0, &Logo, BUTTONFLAG_LEFT) != 0;
}

bool CMenusStart::DoEditToggle(const void *pId, const CUIRect &Rect, const char *pLabel, bool &Value, float Alpha)
{
	if(Rect.w < 20.0f || Rect.h < 8.0f)
		return false;

	CAnimator &Animator = CAnimations::Animator(pId);
	Animator.Select(Value);
	const bool Hovered = Ui()->HotItem() == pId;
	Animator.Hover(Hovered);
	const float Hover = CAnimations::ReducedMotion() ? (Hovered ? 1.0f : 0.0f) : Animator.HoverValue();
	const float Selected = CAnimations::ReducedMotion() ? (Value ? 1.0f : 0.0f) : Animator.SelectValue();
	Ui()->RenderFeXButtonShine(Rect, 6.0f, pId, Hovered, Alpha);

	CUIRect Text = Rect;
	CUIRect Track;
	Text.VSplitRight(30.0f, &Text, &Track);
	Track.w = 24.0f;
	Track.h = 13.0f;
	Track.x = Rect.x + Rect.w - Track.w;
	Track.y = Rect.y + (Rect.h - Track.h) * 0.5f;

	Ui()->RenderFeXToggle(Track, Selected, Hover, Alpha);

	Ui()->DoLabel(&Text, pLabel, 9.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.76f * Alpha)));
	return Ui()->DoButtonLogic(pId, 0, &Rect, BUTTONFLAG_LEFT) != 0;
}

namespace
{
	/**
	 * Draws the turn: a soft accent crescent whose dot runs around a small circle
	 * above the band where the dashboard cards and the editor trade places. The
	 * dot leaves the twelve o'clock mark and travels counter clockwise to six
	 * o'clock, so the handover reads as one swing. It sits over the right rail
	 * only, where the outgoing card has already dropped out of the pointer's way.
	 */
	void DrawCardTurnArc(CUi *pUi, IGraphics *pGraphics, float CenterX, float CenterY, float Radius, float Turn)
	{
		if(Radius < 2.0f || Turn <= 0.001f || Turn >= 0.999f)
			return;

		const float Eased = Turn * Turn * (3.0f - 2.0f * Turn);
		const float Travel = 3.14159265f * Eased;
		const float HeadAngle = 1.57079633f + Travel;
		const float TailAngle = HeadAngle + 0.9f;
		const float Alpha = 0.85f * (1.0f - absolute(Turn * 2.0f - 1.0f));
		const ColorRGBA Head = AccentColor().WithAlpha(Alpha);
		const ColorRGBA Tail = AccentColor().WithAlpha(0.0f);

		pUi->MapScreen();
		pGraphics->TextureClear();
		pGraphics->TrianglesBegin();
		// A trail behind the head: the strip is thick and bright at the head and
		// fades out along the arc, which reads as one rotating sweep.
		constexpr int Segments = 12;
		for(int Segment = 0; Segment < Segments; ++Segment)
		{
			const float T0 = (float)Segment / (float)Segments;
			const float T1 = (float)(Segment + 1) / (float)Segments;
			const float A0 = HeadAngle + (TailAngle - HeadAngle) * T0;
			const float A1 = HeadAngle + (TailAngle - HeadAngle) * T1;
			const float W0 = Radius * (0.35f + 0.55f * (1.0f - T0));
			const float W1 = Radius * (0.35f + 0.55f * (1.0f - T1));
			const vec2 P0(CenterX + std::cos(A0) * Radius, CenterY - std::sin(A0) * Radius);
			const vec2 P1(CenterX + std::cos(A1) * Radius, CenterY - std::sin(A1) * Radius);
			const vec2 U0(P0.x - CenterX, P0.y - CenterY);
			const vec2 U1(P1.x - CenterX, P1.y - CenterY);
			const vec2 N0 = normalize(U0) * W0;
			const vec2 N1 = normalize(U1) * W1;
			IGraphics::CFreeformItem Item(P0.x - N0.x, P0.y - N0.y, P1.x - N1.x, P1.y - N1.y, P0.x + N0.x, P0.y + N0.y, P1.x + N1.x, P1.y + N1.y);
			pGraphics->SetColor4(Head, Head, Tail, Tail);
			pGraphics->QuadsDrawFreeform(&Item, 1);
		}
		pGraphics->TrianglesEnd();
	}
} // namespace

void CMenusStart::RenderMenuEditor(CUIRect Rect, float Alpha)
{
	// The editor fades on the same curve as the dashboard cards it replaces, so the
	// handover reads as one motion in both directions instead of a panel that pops
	// in and then vanishes at the end of its slide.
	Ui()->RenderFeXCard(Rect, 12.0f, Alpha);
	CUIRect Inner;
	Rect.Margin(12.0f, &Inner);

	CUIRect Title, Subtitle, Rows, Footer;
	Inner.HSplitTop(18.0f, &Title, &Inner);
	Ui()->DoLabel(&Title, Localize("Edit main menu"), 12.0f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.94f * Alpha)));
	Inner.HSplitTop(3.0f, nullptr, &Inner);
	Inner.HSplitTop(14.0f, &Subtitle, &Inner);
	SLabelProperties SubProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.48f * Alpha));
	SubProps.m_MaxWidth = Subtitle.w;
	SubProps.m_EllipsisAtEnd = true;
	SubProps.m_EnableWidthCheck = false;
	Ui()->DoLabel(&Subtitle, Localize("Make the dashboard yours."), 8.0f, TEXTALIGN_ML, SubProps);

	Inner.HSplitTop(6.0f, nullptr, &Inner);
	// The footer is reserved before the rows are laid out, so no control can
	// ever slide underneath the Reset/Done pair again.
	Inner.HSplitBottom(32.0f, &Rows, &Footer);

	static CButtonContainer s_aToggles[3];
	bool Clock = (g_Config.m_UiMenuWidgets & WIDGET_CLOCK) != 0;
	bool Play = (g_Config.m_UiMenuWidgets & WIDGET_PLAY) != 0;
	bool News = (g_Config.m_UiMenuWidgets & WIDGET_NEWS) != 0;

	CUIRect Toggle;
	Rows.HSplitTop(22.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[0], Toggle, Localize("Clock widget"), Clock, Alpha))
		g_Config.m_UiMenuWidgets ^= WIDGET_CLOCK;
	Rows.HSplitTop(3.0f, nullptr, &Rows);
	Rows.HSplitTop(22.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[1], Toggle, Localize("Play card"), Play, Alpha))
		g_Config.m_UiMenuWidgets ^= WIDGET_PLAY;
	Rows.HSplitTop(3.0f, nullptr, &Rows);
	Rows.HSplitTop(22.0f, &Toggle, &Rows);
	if(DoEditToggle(&s_aToggles[2], Toggle, Localize("News card"), News, Alpha))
		g_Config.m_UiMenuWidgets ^= WIDGET_NEWS;

	Rows.HSplitTop(5.0f, nullptr, &Rows);
	Rows.HSplitTop(12.0f, &Title, &Rows);
	Ui()->DoLabel(&Title, Localize("BACKGROUND"), 7.5f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Alpha)));
	Rows.HSplitTop(2.0f, nullptr, &Rows);
	static CButtonContainer s_aBackgroundButtons[5];
	for(int Row = 0; Row < 2; ++Row)
	{
		CUIRect Buttons;
		Rows.HSplitTop(21.0f, &Buttons, &Rows);
		if(Row == 0)
		{
			for(int i = 0; i < 3; ++i)
			{
				CUIRect Button;
				Buttons.VSplitLeft((Buttons.w - 8.0f) / 3.0f, &Button, &Buttons);
				if(i < 2)
					Buttons.VSplitLeft(4.0f, nullptr, &Buttons);
				if(Ui()->DoFeXButton(&s_aBackgroundButtons[i], Button, nullptr, BackgroundName(i), g_Config.m_UiMenuBackground == i, false, true, 7.6f, Alpha))
					g_Config.m_UiMenuBackground = i;
			}
		}
		else
		{
			for(int i = 3; i < 5; ++i)
			{
				CUIRect Button;
				Buttons.VSplitLeft((Buttons.w - 4.0f) / 2.0f, &Button, &Buttons);
				if(i == 3)
					Buttons.VSplitLeft(4.0f, nullptr, &Buttons);
				if(Ui()->DoFeXButton(&s_aBackgroundButtons[i], Button, nullptr, BackgroundName(i), g_Config.m_UiMenuBackground == i, false, true, 7.6f, Alpha))
					g_Config.m_UiMenuBackground = i;
			}
		}
		Rows.HSplitTop(2.0f, nullptr, &Rows);
	}

	CUIRect Dim;
	Rows.HSplitTop(18.0f, &Dim, &Rows);
	Ui()->DoScrollbarOption(&g_Config.m_UiMenuBackgroundDim, &g_Config.m_UiMenuBackgroundDim, &Dim, Localize("Background dim"), 0, 80, &CUi::ms_LinearScrollbarScale, 0, "%", Alpha);

	Rows.HSplitTop(3.0f, nullptr, &Rows);
	Rows.HSplitTop(12.0f, &Title, &Rows);
	Ui()->DoLabel(&Title, Localize("CLOCK SURFACE"), 7.5f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Alpha)));
	Rows.HSplitTop(2.0f, nullptr, &Rows);
	Rows.HSplitTop(21.0f, &Title, &Rows);
	static CButtonContainer s_aClockButtons[4];
	const char *apClockLabels[4] = {Localize("Auto"), Localize("Liquid"), Localize("Frost"), Localize("Solid")};
	for(int i = 0; i < 4; ++i)
	{
		CUIRect Button;
		Title.VSplitLeft((Title.w - 12.0f) / 4.0f, &Button, &Title);
		if(i < 3)
			Title.VSplitLeft(4.0f, nullptr, &Title);
		if(Ui()->DoFeXButton(&s_aClockButtons[i], Button, nullptr, apClockLabels[i], g_Config.m_UiWidgetClockTheme == i, false, true, 7.4f, Alpha))
			g_Config.m_UiWidgetClockTheme = i;
	}

	Rows.HSplitTop(3.0f, nullptr, &Rows);
	Rows.HSplitTop(12.0f, &Title, &Rows);
	Ui()->DoLabel(&Title, Localize("BUTTON STYLE"), 7.5f, TEXTALIGN_ML, LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.42f * Alpha)));
	Rows.HSplitTop(2.0f, nullptr, &Rows);
	Rows.HSplitTop(21.0f, &Title, &Rows);
	{
		const char *apStyleLabels[3] = {Localize("Soft"), Localize("Glass"), Localize("Outline")};
		static CButtonContainer s_aStyleButtons[3];
		for(int i = 0; i < 3; ++i)
		{
			CUIRect Button;
			Title.VSplitLeft((Title.w - 8.0f) / 3.0f, &Button, &Title);
			if(i < 2)
				Title.VSplitLeft(4.0f, nullptr, &Title);
			if(Ui()->DoFeXButton(&s_aStyleButtons[i], Button, nullptr, apStyleLabels[i], g_Config.m_UiButtonStyle == i, false, true, 7.6f, Alpha))
				g_Config.m_UiButtonStyle = i;
		}
	}

	CUIRect Reset, Done;
	Footer.VSplitMid(&Reset, &Done, 8.0f);
	static CButtonContainer s_ResetButton;
	static CButtonContainer s_DoneButton;
	if(Ui()->DoFeXButton(&s_ResetButton, Reset, nullptr, Localize("Reset"), false, false, true, 8.5f, Alpha))
	{
		g_Config.m_UiMenuWidgets = 11;
		g_Config.m_UiMenuBackground = 0;
		g_Config.m_UiMenuBackgroundDim = 12;
		g_Config.m_UiWidgetClockTheme = 0;
		g_Config.m_UiButtonStyle = 0;
	}
	if(Ui()->DoFeXButton(&s_DoneButton, Done, nullptr, Localize("Done"), true, false, true, 8.5f, Alpha))
		m_EditMenu = false;
}

void CMenusStart::RenderStartMenu(CUIRect MainView)
{
	GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);

	const ColorRGBA TextPrimary(1.0f, 1.0f, 1.0f, 0.95f);
	const ColorRGBA TextMuted(1.0f, 1.0f, 1.0f, 0.55f);
	const ColorRGBA TextFaint(1.0f, 1.0f, 1.0f, 0.38f);

	const bool HotkeyBrowser = CheckHotKey(KEY_P) || Ui()->ConsumeHotkey(CUi::HOTKEY_ENTER);
	const bool HotkeyDemos = CheckHotKey(KEY_D);
	const bool HotkeyEditor = CheckHotKey(KEY_E);
	const bool HotkeyServer = CheckHotKey(KEY_R);
	const bool HotkeySettings = CheckHotKey(KEY_S);
	const bool HotkeyNews = CheckHotKey(KEY_N);
	const bool HotkeyQuit = CheckHotKey(KEY_Q);

	bool BrowserAction = HotkeyBrowser;
	bool DemosAction = HotkeyDemos;
	bool EditorAction = HotkeyEditor;
	bool ServerAction = HotkeyServer;
	bool SettingsAction = HotkeySettings;
	bool NewsAction = HotkeyNews;
	bool QuitAction = HotkeyQuit;
	bool FeXAction = false;
	bool PlayerSettingsAction = false;

	int NewPage = -1;
	const bool EditorUnsaved = GameClient()->Editor()->HasUnsavedData();

	CUIRect View;
	MainView.Margin(std::clamp(MainView.w * 0.02f, 12.0f, 22.0f), &View);

	CUIRect Header, Body;
	View.HSplitTop(44.0f, &Header, &Body);
	Body.HSplitTop(12.0f, nullptr, &Body);

	// Keep every header control inside its own band. Without this, a stray
	// glass or shadow layer can paint a dark rectangle just below the buttons.
	Ui()->ClipEnable(&Header);
	{
		CUIRect Utilities, EditButton, ConsoleButton;
		Header.VSplitRight(std::min(140.0f, Header.w * 0.40f), &Header, &Utilities);
		Utilities.VSplitRight(32.0f, &Utilities, &ConsoleButton);
		Utilities.VSplitRight(6.0f, &Utilities, nullptr);
		Utilities.VSplitRight(96.0f, &Utilities, &EditButton);

		static CButtonContainer s_LogoButton;
		if(DoLogo(&s_LogoButton, Header))
			FeXAction = true;

		static CButtonContainer s_EditButton;
		if(Ui()->DoFeXButton(&s_EditButton, EditButton, FontIcon::PEN_TO_SQUARE, m_EditMenu ? Localize("Done") : Localize("Edit menu"), m_EditMenu, false, false, 8.5f))
			m_EditMenu = !m_EditMenu;

		static CButtonContainer s_ConsoleButton;
		if(Ui()->DoFeXButton(&s_ConsoleButton, ConsoleButton, FontIcon::TERMINAL, nullptr, false, false, true, 11.0f))
			GameClient()->m_GameConsole.Toggle(CGameConsole::CONSOLETYPE_LOCAL);
	}
	Ui()->ClipDisable();

	// Left rail: quiet navigation rows on the background, no enclosing card.
	CUIRect Rail, Content;
	Body.VSplitLeft(std::clamp(Body.w * 0.16f, 148.0f, 178.0f), &Rail, &Content);
	Content.VSplitLeft(16.0f, nullptr, &Content);

	CUIRect PlayerCard;
	Rail.HSplitTop(44.0f, &PlayerCard, &Rail);
	Rail.HSplitTop(12.0f, nullptr, &Rail);

	CUIRect QuitButton, RailMain;
	Rail.HSplitBottom(28.0f, &RailMain, &QuitButton);
	RailMain.HSplitBottom(7.0f, &RailMain, nullptr);

	static CButtonContainer s_PlayerButton;
	if(DoPlayerCard(&s_PlayerButton, PlayerCard))
		PlayerSettingsAction = true;

	static CButtonContainer s_PlayNav;
	if(DoNavItem(&s_PlayNav, &RailMain, FontIcon::PLAY, Localize("Play", "Start menu"), true))
		BrowserAction = true;

	static CButtonContainer s_DemosNav;
	if(DoNavItem(&s_DemosNav, &RailMain, FontIcon::CLAPPERBOARD, Localize("Demos")))
		DemosAction = true;

	static CButtonContainer s_EditorNav;
	if(DoNavItem(&s_EditorNav, &RailMain, FontIcon::PEN_TO_SQUARE, Localize("Editor"), EditorUnsaved))
		EditorAction = true;

	const bool LocalServerRunning = GameClient()->m_LocalServer.IsServerRunning();
	static CButtonContainer s_ServerNav;
	if(DoNavItem(&s_ServerNav, &RailMain, FontIcon::NETWORK_WIRED, LocalServerRunning ? Localize("Stop server") : Localize("Run server"), LocalServerRunning))
		ServerAction = true;

	static CButtonContainer s_SettingsNav;
	if(DoNavItem(&s_SettingsNav, &RailMain, FontIcon::GEAR, Localize("Settings")))
		SettingsAction = true;

	RailMain.HSplitTop(8.0f, nullptr, &RailMain);
	CUIRect Divider;
	RailMain.HSplitTop(1.0f, &Divider, &RailMain);
	Divider.VMargin(2.0f, &Divider);
	Divider.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.09f), IGraphics::CORNER_NONE, 0.0f);
	RailMain.HSplitTop(8.0f, nullptr, &RailMain);

	const bool UnreadNews = g_Config.m_UiUnreadNews != 0;
	static CButtonContainer s_FeXNav;
	if(DoNavItem(&s_FeXNav, &RailMain, FontIcon::HEART, Localize("FeX"), false, true))
		FeXAction = true;

	static CButtonContainer s_NewsNav;
	if(DoNavItem(&s_NewsNav, &RailMain, FontIcon::NEWSPAPER, Localize("News"), UnreadNews, true))
		NewsAction = true;

	static CButtonContainer s_WebsiteNav;
	if(DoNavItem(&s_WebsiteNav, &RailMain, FontIcon::EARTH_AMERICAS, Localize("Website"), false, true))
		Client()->ViewLink(Localize("https://ddnet.org/"));

	static CButtonContainer s_TutorialNav;
	if(DoNavItem(&s_TutorialNav, &RailMain, FontIcon::CIRCLE_PLAY, Localize("Tutorial"), false, true))
		GameClient()->m_Menus.JoinTutorial();

	static CButtonContainer s_LearnNav;
	if(DoNavItem(&s_LearnNav, &RailMain, FontIcon::BOOKMARK, Localize("Learn"), false, true))
		Client()->ViewLink(Localize("https://wiki.ddnet.org/"));

	static CButtonContainer s_DiscordNav;
	if(DoNavItem(&s_DiscordNav, &RailMain, FontIcon::COMMENT, Localize("Join Discord"), false, true))
		Client()->ViewLink("https://discord.gg/gH4Qhgjtah");

	static CButtonContainer s_QuitButton;
	if(Ui()->DoFeXButton(&s_QuitButton, QuitButton, Icon(FontIcon::POWER_OFF), Localize("Quit"), false, false, false, 9.0f))
		QuitAction = true;

	// Right rail: state and controls live here, the center stays map-only.
	CUIRect RightRail, Center;
	Content.VSplitRight(std::clamp(Content.w * 0.33f, 276.0f, 330.0f), &Center, &RightRail);
	Center.VSplitRight(14.0f, &Center, nullptr);

	CUIRect Cursor = RightRail;
	if(g_Config.m_UiMenuWidgets & WIDGET_CLOCK)
	{
		CUIRect Clock = TakeTop(&Cursor, 96.0f);
		CUiWidgets::Clock(Ui(), Clock, g_Config.m_UiWidgetClockTheme);
	}

	// The dashboard cards and the editor take turns in the right rail, turning
	// over like a light swing: whatever leaves rotates up and out to the left,
	// what arrives comes up from below on the right, and the news card follows
	// the swing instead of jumping when the rail is measured again. Every card
	// reads the one swing value, so they stay exactly apart and a half-finished
	// turn reverses smoothly.
	const CUIRect RevealArea = Cursor;
	CSwing &Swing = CAnimations::CardsSwing(m_EditMenu ? 1.0f : 0.0f);
	const float Turn = Swing.Value();
	const float CardsPosition = std::clamp(1.0f - Turn, 0.0f, 1.0f);
	const float EditorPosition = std::clamp(Turn, 0.0f, 1.0f);
	// The editor takes the same rail space as the cards, so the cards only have to
	// leave: they drop in from above while the editor slides in from the right,
	// and both reverse on the way back. Nothing is offset by the editor height;
	// that pushed Ready to play straight out of view.
	const float CardsDrop = (1.0f - CardsPosition) * 14.0f;
	const float EditorSlide = (1.0f - EditorPosition) * 46.0f;
	// The cards fade instead of blinking out under the editor. They share one rail
	// surface, so a hard cut read as them disappearing; alpha rides the same swing
	// curve, so the drop and the fade finish together in both directions.
	const float CardsAlpha = CardsPosition;

	if(CardsPosition > 0.001f)
	{
		// No shrinking clip any more: the cards used to be cropped away band by band,
		// which read as them vanishing. They fade and drop inside the full rail now.
		Ui()->ClipEnable(&RevealArea);
		if(g_Config.m_UiMenuWidgets & WIDGET_PLAY)
		{
			CUIRect PlayCard = TakeTop(&Cursor, 118.0f);
			PlayCard.y -= CardsDrop;
			Ui()->RenderFeXCard(PlayCard, 13.0f, CardsAlpha);
			CUIRect PlayInner;
			PlayCard.Margin(12.0f, &PlayInner);
			CUIRect PlayTitle, PlayMeta, PlayButton;
			PlayInner.HSplitTop(20.0f, &PlayTitle, &PlayInner);
			PlayInner.HSplitTop(3.0f, nullptr, &PlayInner);
			PlayInner.HSplitTop(24.0f, &PlayMeta, &PlayInner);
			PlayInner.HSplitBottom(38.0f, &PlayInner, &PlayButton);
			Ui()->DoLabel(&PlayTitle, Localize("Ready to play?"), 14.0f, TEXTALIGN_ML, LabelProps(TextPrimary.WithAlpha(TextPrimary.a * CardsAlpha)));

			CUIRect PlayTime, PlayLaunch;
			PlayMeta.HSplitMid(&PlayTime, &PlayLaunch, 0.0f);
			char aTotal[32], aGame[32], aFirst[32];
			CPlayStats::FormatDuration(GameClient()->m_PlayStats.TotalSeconds(), aTotal, sizeof(aTotal));
			CPlayStats::FormatDuration(GameClient()->m_PlayStats.GameSeconds(), aGame, sizeof(aGame));
			GameClient()->m_PlayStats.FormatFirstLaunch(aFirst, sizeof(aFirst));

			SLabelProperties StatsProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.68f * CardsAlpha));
			StatsProps.m_MaxWidth = PlayTime.w;
			StatsProps.m_EllipsisAtEnd = true;
			StatsProps.m_EnableWidthCheck = false;
			char aPlayTime[96];
			str_format(aPlayTime, sizeof(aPlayTime), Localize("%s total · %s in game"), aTotal, aGame);
			Ui()->DoLabel(&PlayTime, aPlayTime, 8.2f, TEXTALIGN_ML, StatsProps);

			SLabelProperties LaunchProps = LabelProps(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f * CardsAlpha));
			LaunchProps.m_MaxWidth = PlayLaunch.w;
			LaunchProps.m_EllipsisAtEnd = true;
			LaunchProps.m_EnableWidthCheck = false;
			char aLaunch[96];
			str_format(aLaunch, sizeof(aLaunch), Localize("Launch #%llu · first played %s"), (unsigned long long)GameClient()->m_PlayStats.Launches(), aFirst);
			Ui()->DoLabel(&PlayLaunch, aLaunch, 7.2f, TEXTALIGN_ML, LaunchProps);

			// A slow accent pulse makes the primary action feel alive without
			// moving its hit rectangle.
			const bool Animated = !CAnimations::ReducedMotion() && !CAnimations::Off();
			const float Pulse = Animated ? 0.5f + 0.5f * std::sin((float)((double)time_get() / (double)time_freq()) * 2.6f) : 0.5f;
			CUIRect Glow = PlayButton;
			Glow.Margin(-2.0f, &Glow);
			Glow.Draw(AccentColor().WithAlpha((0.09f + 0.06f * Pulse) * CardsAlpha), IGraphics::CORNER_ALL, 12.0f);

			static CButtonContainer s_PlayButton;
			if(Ui()->DoFeXButton(&s_PlayButton, PlayButton, FontIcon::PLAY, Localize("PLAY"), false, true, true, 15.0f, CardsAlpha))
				BrowserAction = true;
		}

		if(g_Config.m_UiMenuWidgets & WIDGET_NEWS)
		{
			CUIRect NewsCard = TakeTop(&Cursor, std::clamp(Cursor.h, 0.0f, 48.0f));
			NewsCard.y -= CardsDrop;
			Ui()->RenderFeXCard(NewsCard, 13.0f, CardsAlpha);
			CUIRect NewsInner;
			NewsCard.Margin(11.0f, &NewsInner);
			CUIRect NewsText, NewsButton;
			NewsInner.VSplitRight(76.0f, &NewsText, &NewsButton);
			NewsText.VSplitRight(8.0f, &NewsText, nullptr);
			CUIRect NewsTitle, NewsSub;
			NewsText.HSplitMid(&NewsTitle, &NewsSub, 0.0f);
			char aNewsTitle[128];
			str_format(aNewsTitle, sizeof(aNewsTitle), Localize("FeX %s is out"), CLIENT_RELEASE_VERSION);
			Ui()->DoLabel(&NewsTitle, aNewsTitle, 9.0f, TEXTALIGN_ML, LabelProps(TextPrimary.WithAlpha(TextPrimary.a * CardsAlpha)));
			Ui()->DoLabel(&NewsSub, Localize("Client and community news."), 7.5f, TEXTALIGN_ML, LabelProps(TextFaint.WithAlpha(TextFaint.a * CardsAlpha)));

			// The card is only 48 px tall; 8 px margins left a 10 px tall button that
			// looked broken. Keep a real 20 px control instead.
			NewsButton.HMargin(3.0f, &NewsButton);
			static CButtonContainer s_ReadNewsButton;
			if(Ui()->DoFeXButton(&s_ReadNewsButton, NewsButton, nullptr, Localize("Read"), false, false, true, 8.0f, CardsAlpha))
				NewsAction = true;
		}
		Ui()->ClipDisable();
	}

	if(EditorPosition > 0.001f)
	{
		CUIRect Editor = RevealArea;
		Editor.x += EditorSlide;
		Ui()->ClipEnable(&RevealArea);
		RenderMenuEditor(Editor, EditorPosition);
		Ui()->ClipDisable();
	}

	// The turn itself: the arc sits just above the band where the two panels hand
	// over, its dot running from the clock's twelve around to six. The cards have
	// already moved by the same eased value, so both read as one swing.
	if(Turn > 0.001f && Turn < 0.999f)
		DrawCardTurnArc(Ui(), Graphics(), RevealArea.x + RevealArea.w - 14.0f, RevealArea.y + 96.0f + CARD_GAP - 9.0f, 6.0f, Turn);

	// Center: deliberately empty. The background scene is the content.
	(void)Center;

	// Apply actions once, so hotkeys and buttons cannot run an action twice.
	if(BrowserAction)
		NewPage = CMenus::PAGE_INTERNET;
	if(DemosAction)
		NewPage = CMenus::PAGE_DEMOS;
	if(SettingsAction)
		NewPage = CMenus::PAGE_SETTINGS;
	if(NewsAction)
		NewPage = CMenus::PAGE_NEWS;
	if(FeXAction)
	{
		g_Config.m_UiSettingsPage = CMenus::SETTINGS_FEX;
		NewPage = CMenus::PAGE_SETTINGS;
	}
	if(PlayerSettingsAction)
	{
		g_Config.m_UiSettingsPage = CMenus::SETTINGS_PLAYER;
		NewPage = CMenus::PAGE_SETTINGS;
	}
	if(EditorAction)
	{
		g_Config.m_ClEditor = 1;
		Input()->MouseModeRelative();
	}
	if(ServerAction)
	{
		if(LocalServerRunning)
			GameClient()->m_LocalServer.KillServer();
		else
			GameClient()->m_LocalServer.RunServer({});
	}

	bool UsedEscape = false;
	if(QuitAction || (UsedEscape = Ui()->ConsumeHotkey(CUi::HOTKEY_ESCAPE)))
	{
		if(UsedEscape || GameClient()->Editor()->HasUnsavedData() || (GameClient()->CurrentRaceTime() / 60 >= g_Config.m_ClConfirmQuitTime && g_Config.m_ClConfirmQuitTime >= 0))
			GameClient()->m_Menus.ShowQuitPopup();
		else
			Client()->Quit();
	}

	if(NewPage != -1)
	{
		GameClient()->m_Menus.SetShowStart(false);
		GameClient()->m_Menus.SetMenuPage(NewPage);
	}
}

bool CMenusStart::CheckHotKey(int Key) const
{
	return !Input()->ShiftIsPressed() && !Input()->ModifierIsPressed() && !Input()->AltIsPressed() &&
	       Input()->KeyPress(Key) &&
	       !GameClient()->m_GameConsole.IsActive();
}
