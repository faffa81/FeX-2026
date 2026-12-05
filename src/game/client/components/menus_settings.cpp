/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "menus.h"

#include <base/dbg.h>
#include <base/math.h>
#include <base/str.h>

#include <engine/font_icons.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>

#include <game/client/components/menu_background.h>
#include <game/client/gameclient.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_anim_draw.h>
#include <game/client/ui_scrollregion.h>
#include <game/client/ui_theme.h>
#include <game/localization.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

namespace
{
	constexpr int SETTINGS_CATEGORY_COUNT = 4;
	constexpr float SETTINGS_CATEGORY_ROW_HEIGHT = 31.0f;
	constexpr float SETTINGS_CATEGORY_ROW_GAP = 3.0f;
	constexpr float SETTINGS_CATEGORY_PADDING = 5.0f;
	constexpr float SETTINGS_CATEGORY_POPUP_HEIGHT = SETTINGS_CATEGORY_COUNT * SETTINGS_CATEGORY_ROW_HEIGHT +
							  (SETTINGS_CATEGORY_COUNT - 1) * SETTINGS_CATEGORY_ROW_GAP +
							  2.0f * SETTINGS_CATEGORY_PADDING;

	static const int s_SettingsCategoryPopupAnimId = 2; // unique address; values only distinguish folded constants
	static const int s_SettingsCategoryChevronAnimId = 3;
	static const int s_SettingsTabPillAnimId = 4;

	// The page enum stays stable; only the tab order inside each category lives
	// here. Saved pages therefore keep pointing at the same page.
	constexpr int s_aPlayerPages[] = {
		CMenus::SETTINGS_PLAYER,
		CMenus::SETTINGS_TEE,
		CMenus::SETTINGS_APPEARANCE,
		CMenus::SETTINGS_GENERAL,
		CMenus::SETTINGS_LANGUAGE,
		CMenus::SETTINGS_CONTROLS,
	};
	constexpr int s_aDdnetPages[] = {
		CMenus::SETTINGS_GRAPHICS,
		CMenus::SETTINGS_SOUND,
		CMenus::SETTINGS_DDNET,
		CMenus::SETTINGS_ASSETS,
	};
	constexpr int s_aTClientPages[] = {
		CMenus::SETTINGS_TCLIENT,
		CMenus::SETTINGS_PROFILES,
		CMenus::SETTINGS_CONFIGS,
	};
	constexpr int s_aFeXPages[] = {
		CMenus::SETTINGS_FEX,
		CMenus::SETTINGS_FEX_THEME,
		CMenus::SETTINGS_FEX_INFO,
		CMenus::SETTINGS_CREDITS,
	};

	struct SSettingsCategoryInfo
	{
		const char *m_pName;
		const char *m_pDescription;
		const int *m_pPages;
		int m_PageCount;
	};

	const SSettingsCategoryInfo s_aCategories[SETTINGS_CATEGORY_COUNT] = {
		{"Player", "Your profile, skin, language and controls.", s_aPlayerPages, (int)std::size(s_aPlayerPages)},
		{"DDNet", "Video, audio, assets and the DDNet options.", s_aDdnetPages, (int)std::size(s_aDdnetPages)},
		{"TClient", "TClient features, profiles and config files.", s_aTClientPages, (int)std::size(s_aTClientPages)},
		{"FeX", "Menu layout, surfaces, motion and client info.", s_aFeXPages, (int)std::size(s_aFeXPages)},
	};

	int SettingsCategoryClamped(int Category)
	{
		return std::clamp(Category, 0, SETTINGS_CATEGORY_COUNT - 1);
	}

	int SettingsCategoryPageCount(int Category)
	{
		return s_aCategories[SettingsCategoryClamped(Category)].m_PageCount;
	}

	int SettingsCategoryPage(int Category, int Index)
	{
		const SSettingsCategoryInfo &Info = s_aCategories[SettingsCategoryClamped(Category)];
		if(Index < 0 || Index >= Info.m_PageCount)
			return Info.m_pPages[0];
		return Info.m_pPages[Index];
	}

	const char *SettingsCategoryName(int Category)
	{
		return Localize(s_aCategories[SettingsCategoryClamped(Category)].m_pName);
	}

	const char *SettingsCategoryDescription(int Category)
	{
		return Localize(s_aCategories[SettingsCategoryClamped(Category)].m_pDescription);
	}

	int SettingsCategoryForPage(int Page)
	{
		for(int Category = 0; Category < SETTINGS_CATEGORY_COUNT; ++Category)
		{
			for(int i = 0; i < s_aCategories[Category].m_PageCount; ++i)
			{
				if(s_aCategories[Category].m_pPages[i] == Page)
					return Category;
			}
		}
		return 0;
	}

	int SettingsCategoryPageIndex(int Category, int Page)
	{
		const SSettingsCategoryInfo &Info = s_aCategories[SettingsCategoryClamped(Category)];
		for(int i = 0; i < Info.m_PageCount; ++i)
		{
			if(Info.m_pPages[i] == Page)
				return i;
		}
		return 0;
	}

	const char *SettingsPageName(int Page, bool Sixup)
	{
		switch(Page)
		{
		case CMenus::SETTINGS_LANGUAGE: return Localize("Language");
		case CMenus::SETTINGS_GENERAL: return Localize("General");
		case CMenus::SETTINGS_PLAYER: return Localize("Player");
		case CMenus::SETTINGS_TEE: return Sixup ? "Tee 0.7" : Localize("Tee");
		case CMenus::SETTINGS_APPEARANCE: return Localize("Appearance");
		case CMenus::SETTINGS_CONTROLS: return Localize("Controls");
		case CMenus::SETTINGS_GRAPHICS: return Localize("Graphics");
		case CMenus::SETTINGS_SOUND: return Localize("Sound");
		case CMenus::SETTINGS_DDNET: return Localize("DDNet");
		case CMenus::SETTINGS_ASSETS: return Localize("Assets");
		case CMenus::SETTINGS_TCLIENT: return TCLocalize("TClient");
		case CMenus::SETTINGS_PROFILES: return Localize("Profiles");
		case CMenus::SETTINGS_CONFIGS: return Localize("Configs");
		case CMenus::SETTINGS_FEX: return Localize("FeX");
		case CMenus::SETTINGS_FEX_THEME: return Localize("Theme");
		case CMenus::SETTINGS_FEX_INFO: return Localize("Info");
		case CMenus::SETTINGS_CREDITS: return Localize("Credits");
		default: return "";
		}
	}

	const char *SettingsPageIcon(int Page)
	{
		switch(Page)
		{
		case CMenus::SETTINGS_LANGUAGE: return FontIcon::EARTH_AMERICAS;
		case CMenus::SETTINGS_GENERAL: return FontIcon::HOUSE;
		case CMenus::SETTINGS_PLAYER: return FontIcon::USER;
		case CMenus::SETTINGS_TEE: return FontIcon::IMAGE;
		case CMenus::SETTINGS_APPEARANCE: return FontIcon::EYE;
		case CMenus::SETTINGS_CONTROLS: return FontIcon::KEYBOARD;
		case CMenus::SETTINGS_GRAPHICS: return FontIcon::CAMERA;
		case CMenus::SETTINGS_SOUND: return FontIcon::MUSIC;
		case CMenus::SETTINGS_DDNET: return FontIcon::NETWORK_WIRED;
		case CMenus::SETTINGS_ASSETS: return FontIcon::FOLDER;
		case CMenus::SETTINGS_TCLIENT: return FontIcon::TERMINAL;
		case CMenus::SETTINGS_PROFILES: return FontIcon::LAYER_GROUP;
		case CMenus::SETTINGS_CONFIGS: return FontIcon::FILE;
		case CMenus::SETTINGS_FEX: return FontIcon::HEART;
		case CMenus::SETTINGS_FEX_THEME: return FontIcon::EYE_DROPPER;
		case CMenus::SETTINGS_FEX_INFO: return FontIcon::INFO;
		case CMenus::SETTINGS_CREDITS: return FontIcon::BOOKMARK;
		default: return FontIcon::CIRCLE;
		}
	}

	const char *SettingsPageKeywords(int Page)
	{
		switch(Page)
		{
		case CMenus::SETTINGS_LANGUAGE: return "language english translation";
		case CMenus::SETTINGS_GENERAL: return "general ui menu interface hints";
		case CMenus::SETTINGS_PLAYER: return "player name clan flag country";
		case CMenus::SETTINGS_TEE: return "tee skin colors emote";
		case CMenus::SETTINGS_APPEARANCE: return "appearance theme hud laser particles";
		case CMenus::SETTINGS_CONTROLS: return "controls binds keyboard mouse controller sensitivity";
		case CMenus::SETTINGS_GRAPHICS: return "graphics display resolution vsync fullscreen window";
		case CMenus::SETTINGS_SOUND: return "sound audio volume music";
		case CMenus::SETTINGS_DDNET: return "ddnet network browser server";
		case CMenus::SETTINGS_ASSETS: return "assets entities games emoticons particles hud extras";
		case CMenus::SETTINGS_TCLIENT: return "tclient translation chat bind wheel rainbow trail";
		case CMenus::SETTINGS_PROFILES: return "profiles presets player";
		case CMenus::SETTINGS_CONFIGS: return "configs cfg files settings";
		case CMenus::SETTINGS_FEX: return "fex menu background motion animations widgets tee";
		case CMenus::SETTINGS_FEX_THEME: return "theme glass liquid frosted button style shine opacity color";
		case CMenus::SETTINGS_FEX_INFO: return "info about version github discord credits links";
		case CMenus::SETTINGS_CREDITS: return "credits contributors thanks";
		default: return "";
		}
	}

	bool SettingsPageMatchesSearch(int Page, bool Sixup, const char *pQuery)
	{
		if(pQuery[0] == '\0')
			return true;
		if(str_utf8_find_nocase(SettingsPageName(Page, Sixup), pQuery) != nullptr)
			return true;
		return str_utf8_find_nocase(SettingsPageKeywords(Page), pQuery) != nullptr;
	}

	// Two thin rotated strokes instead of a font icon, so the chevron can rotate
	// smoothly between closed and open instead of swapping glyphs.
	void DrawSettingsChevron(CUi *pUi, const CUIRect &Rect, float RotationDegrees, ColorRGBA Color)
	{
		const vec2 Center = Rect.Center();
		const float Half = std::max(2.0f, std::min(Rect.w, Rect.h) * 0.24f);
		const float Angle = RotationDegrees * (pi / 180.0f);
		const float Cos = std::cos(Angle);
		const float Sin = std::sin(Angle);
		auto Rotate = [&](const vec2 &Point) {
			return vec2(Center.x + Point.x * Cos - Point.y * Sin, Center.y + Point.x * Sin + Point.y * Cos);
		};
		const vec2 Start = Rotate(vec2(-Half, -Half * 0.45f));
		const vec2 Middle = Rotate(vec2(0.0f, Half * 0.45f));
		const vec2 End = Rotate(vec2(Half, -Half * 0.45f));
		const float Thickness = std::max(1.2f, Rect.h * 0.075f);

		IGraphics *pGraphics = pUi->Graphics();
		pGraphics->TextureClear();
		pGraphics->TrianglesBegin();
		auto Stroke = [&](const vec2 &From, const vec2 &To) {
			const vec2 Direction = normalize(To - From);
			const vec2 Normal = vec2(-Direction.y, Direction.x) * (Thickness * 0.5f);
			pGraphics->SetColor4(Color, Color, Color, Color);
			IGraphics::CFreeformItem Item(
				From.x + Normal.x, From.y + Normal.y,
				To.x + Normal.x, To.y + Normal.y,
				To.x - Normal.x, To.y - Normal.y,
				From.x - Normal.x, From.y - Normal.y);
			pGraphics->QuadsDrawFreeform(&Item, 1);
		};
		Stroke(Start, Middle);
		Stroke(Middle, End);
		pGraphics->TrianglesEnd();
	}

	struct SSettingsCategoryPopupContext
	{
		CMenus *m_pMenus;
		CUi *m_pUi;
		int m_Current;
	};

	CUi::EPopupMenuFunctionResult SettingsCategoryPopup(void *pContext, CUIRect View, bool Active)
	{
		SSettingsCategoryPopupContext *pPopup = static_cast<SSettingsCategoryPopupContext *>(pContext);
		CMenus *pMenus = pPopup->m_pMenus;
		CUi *pUi = pPopup->m_pUi;
		if(pMenus == nullptr || pUi == nullptr)
			return CUi::POPUP_CLOSE_CURRENT;

		CAnimator &PopupAnimator = CAnimations::Animator(&s_SettingsCategoryPopupAnimId);
		PopupAnimator.Reveal(1.0f);
		const bool Instant = CAnimations::Off() || CAnimations::ReducedMotion();
		const float Reveal = Instant ? 1.0f : PopupAnimator.RevealValue();

		// The popup window keeps its full size; the card grows from the trigger and
		// clips the rows, so it reads like an iOS menu unfolding downwards.
		const float CardHeight = View.h * std::clamp(Reveal, 0.0f, 1.0f);
		CUIRect Card = View;
		Card.h = CardHeight;
		if(CardHeight > 2.0f)
		{
			UiAnimDraw::DrawSoftShadow(pUi->Graphics(), Card, 10.0f, 0.35f);
			Card.Draw(ColorRGBA(0.02f, 0.025f, 0.035f, 0.84f), IGraphics::CORNER_ALL, 10.0f);
			pUi->RenderFeXCard(Card, 10.0f);
			pUi->ClipEnable(&Card);
		}

		static CButtonContainer s_aButtons[SETTINGS_CATEGORY_COUNT];
		int Selected = -1;
		for(int i = 0; i < SETTINGS_CATEGORY_COUNT && CardHeight > 2.0f; ++i)
		{
			const float RowTop = SETTINGS_CATEGORY_PADDING + i * (SETTINGS_CATEGORY_ROW_HEIGHT + SETTINGS_CATEGORY_ROW_GAP);
			const float Progress = std::clamp((CardHeight - RowTop) / SETTINGS_CATEGORY_ROW_HEIGHT, 0.0f, 1.0f);
			if(Progress <= 0.01f)
				continue;

			CUIRect Row;
			Row.x = View.x + SETTINGS_CATEGORY_PADDING + (1.0f - Progress) * 7.0f;
			Row.y = View.y + RowTop + (1.0f - Progress) * 5.0f;
			Row.w = View.w - 2.0f * SETTINGS_CATEGORY_PADDING;
			Row.h = SETTINGS_CATEGORY_ROW_HEIGHT * (0.92f + 0.08f * Progress);
			if(pUi->DoFeXButton(&s_aButtons[i], Row, nullptr, SettingsCategoryName(i), pPopup->m_Current == i, false, false, 9.0f))
				Selected = i;
		}
		if(CardHeight > 2.0f)
			pUi->ClipDisable();

		if(Selected >= 0)
		{
			g_Config.m_UiSettingsCategory = Selected;
			pMenus->SetSettingsPage(SettingsCategoryPage(Selected, 0));
			return CUi::POPUP_CLOSE_CURRENT;
		}
		(void)Active;
		return CUi::POPUP_KEEP_OPEN;
	}
} // namespace

void CMenus::SetNeedSendInfo()
{
	if(m_Dummy)
		m_NeedSendDummyinfo = true;
	else
		m_NeedSendinfo = true;
}

void CMenus::RenderSettings(CUIRect MainView)
{
	const bool NeedRestart = m_NeedRestartGraphics || m_NeedRestartSound || m_NeedRestartUpdate;
	const bool Sixup = Client()->IsSixup();

	// The config value can be stale after a page is removed. Fall back to the
	// player page instead of a random index.
	int ActivePage = g_Config.m_UiSettingsPage;
	if(ActivePage < 0 || ActivePage >= SETTINGS_LENGTH)
	{
		ActivePage = SETTINGS_PLAYER;
		g_Config.m_UiSettingsPage = ActivePage;
	}

	int Category = std::clamp(g_Config.m_UiSettingsCategory, 0, SETTINGS_CATEGORY_COUNT - 1);
	if(SettingsCategoryForPage(ActivePage) != Category)
	{
		Category = SettingsCategoryForPage(ActivePage);
		g_Config.m_UiSettingsCategory = Category;
	}

	CUIRect View;
	MainView.Margin(std::clamp(MainView.w * 0.01f, 8.0f, 10.0f), &View);

	// Category rail on the left, page tabs and the page itself on the right.
	CUIRect RailPanel, ContentPanel;
	View.VSplitLeft(std::clamp(View.w * 0.20f, 160.0f, 208.0f), &RailPanel, &ContentPanel);
	ContentPanel.VSplitLeft(14.0f, nullptr, &ContentPanel);

	Ui()->RenderFeXCard(RailPanel);
	Ui()->RenderFeXCard(ContentPanel);

	CUIRect Rail;
	RailPanel.Margin(10.0f, &Rail);

	SLabelProperties TitleProps;
	TitleProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.95f));

	CUIRect RailTitle;
	Rail.HSplitTop(28.0f, &RailTitle, &Rail);
	Ui()->DoLabel(&RailTitle, Localize("Settings"), 18.0f, TEXTALIGN_ML, TitleProps);

	// Quick search across every page, not only the active category.
	CUIRect Search;
	Rail.HSplitTop(4.0f, nullptr, &Rail);
	Rail.HSplitTop(24.0f, &Search, &Rail);
	Ui()->DoEditBox_Search(&m_SettingsSearchInput, &Search, 8.5f, !Ui()->IsPopupOpen() && !GameClient()->m_GameConsole.IsActive() && !GameClient()->m_KeyBinder.IsActive());
	const bool HasQuery = !m_SettingsSearchInput.IsEmpty();

	static SPopupMenuId s_CategoryPopupId;
	CUIRect CategoryButton;
	Rail.HSplitTop(5.0f, nullptr, &Rail);
	if(!HasQuery)
	{
		Rail.HSplitTop(27.0f, &CategoryButton, &Rail);

		static CButtonContainer s_CategoryButton;
		if(Ui()->DoFeXButton(&s_CategoryButton, CategoryButton, FontIcon::LAYER_GROUP, SettingsCategoryName(Category), false, false, false, 9.0f))
		{
			if(Ui()->IsPopupOpen(&s_CategoryPopupId))
				Ui()->ClosePopupMenu(&s_CategoryPopupId);
			else
			{
				static SSettingsCategoryPopupContext s_PopupContext;
				s_PopupContext.m_pMenus = this;
				s_PopupContext.m_pUi = Ui();
				s_PopupContext.m_Current = Category;
				CAnimations::Reset(&s_SettingsCategoryPopupAnimId);
				SPopupMenuProperties Props;
				Props.m_BorderColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
				Props.m_BackgroundColor = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);
				Ui()->DoPopupMenu(&s_CategoryPopupId, CategoryButton.x, CategoryButton.y + CategoryButton.h + 4.0f,
					CategoryButton.w, SETTINGS_CATEGORY_POPUP_HEIGHT, &s_PopupContext, SettingsCategoryPopup, Props);
			}
		}

		const bool Open = Ui()->IsPopupOpen(&s_CategoryPopupId);
		CAnimator &ChevronAnimator = CAnimations::Animator(&s_SettingsCategoryChevronAnimId);
		ChevronAnimator.Select(Open);
		const bool Instant = CAnimations::Off() || CAnimations::ReducedMotion();
		const float Chevron = Instant ? (Open ? 1.0f : 0.0f) : ChevronAnimator.SelectValue();

		CUIRect ChevronRect = CategoryButton;
		ChevronRect.x = CategoryButton.x + CategoryButton.w - 22.0f;
		ChevronRect.w = 13.0f;
		DrawSettingsChevron(Ui(), ChevronRect, Chevron * 180.0f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.48f + 0.25f * Chevron));
	}

	Rail.HSplitTop(8.0f, nullptr, &Rail);

	CUIRect BackButton, RailBody;
	Rail.HSplitBottom(30.0f, &RailBody, &BackButton);
	RailBody.HSplitBottom(8.0f, &RailBody, nullptr);

	if(NeedRestart)
	{
		CUIRect RestartButton, WarningRect;
		RailBody.HSplitBottom(28.0f, &RailBody, &RestartButton);
		RailBody.HSplitBottom(4.0f, nullptr, &RailBody);
		RailBody.HSplitBottom(14.0f, &RailBody, &WarningRect);
		RailBody.HSplitBottom(8.0f, nullptr, &RailBody);

		SLabelProperties WarnProps;
		if(m_NeedRestartUpdate)
		{
			WarnProps.SetColor(ColorRGBA(1.0f, 0.4f, 0.4f, 1.0f));
			Ui()->DoLabel(&WarningRect, Localize("Restart to update"), 8.5f, TEXTALIGN_ML, WarnProps);
		}
		else
		{
			WarnProps.SetColor(ColorRGBA(1.0f, 0.72f, 0.35f, 1.0f));
			Ui()->DoLabel(&WarningRect, Localize("Restart required"), 8.5f, TEXTALIGN_ML, WarnProps);
		}

		static CButtonContainer s_RestartButton;
		if(Ui()->DoFeXButton(&s_RestartButton, RestartButton, FontIcon::ARROWS_ROTATE, Localize("Restart"), false, true, false, 9.5f))
		{
			if(Client()->State() == IClient::STATE_ONLINE || GameClient()->Editor()->HasUnsavedData())
			{
				m_Popup = POPUP_RESTART;
			}
			else
			{
				Client()->Restart();
			}
		}
		GameClient()->m_Tooltips.DoToolTip(&s_RestartButton, &RestartButton, m_NeedRestartUpdate ? Localize("DDNet Client needs to be restarted to complete update!") : Localize("You must restart the game for all settings to take effect."));
	}

	if(!HasQuery)
	{
		SLabelProperties SectionProps;
		SectionProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.38f));
		SLabelProperties NameProps;
		NameProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.86f));
		SLabelProperties DescriptionProps;
		DescriptionProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f));
		DescriptionProps.m_MaxWidth = RailBody.w;
		DescriptionProps.m_EllipsisAtEnd = true;
		DescriptionProps.m_EnableWidthCheck = false;

		CUIRect Label, CategoryName;
		RailBody.HSplitTop(15.0f, &Label, &RailBody);
		Ui()->DoLabel(&Label, Localize("CATEGORY"), 7.5f, TEXTALIGN_ML, SectionProps);
		RailBody.HSplitTop(3.0f, nullptr, &RailBody);
		RailBody.HSplitTop(20.0f, &CategoryName, &RailBody);
		Ui()->DoLabel(&CategoryName, SettingsCategoryName(Category), 12.0f, TEXTALIGN_ML, NameProps);
		RailBody.HSplitTop(3.0f, nullptr, &RailBody);
		RailBody.HSplitTop(14.0f, &Label, &RailBody);
		Ui()->DoLabel(&Label, SettingsCategoryDescription(Category), 8.5f, TEXTALIGN_ML, DescriptionProps);

		RailBody.HSplitTop(12.0f, nullptr, &RailBody);
		RailBody.HSplitTop(14.0f, &Label, &RailBody);
		char aPageCount[96];
		str_format(aPageCount, sizeof(aPageCount), Localize("%d pages in this category"), SettingsCategoryPageCount(Category));
		SLabelProperties FaintProps;
		FaintProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.32f));
		FaintProps.m_MaxWidth = RailBody.w;
		FaintProps.m_EllipsisAtEnd = true;
		FaintProps.m_EnableWidthCheck = false;
		Ui()->DoLabel(&Label, aPageCount, 8.0f, TEXTALIGN_ML, FaintProps);

		RailBody.HSplitTop(10.0f, nullptr, &RailBody);
		static CButtonContainer s_SearchHintButton;
		if(Ui()->DoFeXButton(&s_SearchHintButton, CUIRect{RailBody.x, RailBody.y, RailBody.w, 26.0f}, FontIcon::MAGNIFYING_GLASS, Localize("Search pages"), false, false, false, 8.5f))
		{
			Ui()->SetActiveItem(&m_SettingsSearchInput);
			m_SettingsSearchInput.SelectAll();
		}
	}
	else
	{
		SLabelProperties SectionProps;
		SectionProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.38f));
		CUIRect Label;
		RailBody.HSplitTop(14.0f, &Label, &RailBody);
		Ui()->DoLabel(&Label, Localize("SEARCH RESULTS"), 7.5f, TEXTALIGN_ML, SectionProps);
		RailBody.HSplitTop(4.0f, nullptr, &RailBody);

		static CScrollRegion s_SearchScrollRegion;
		CScrollRegionParams ScrollParams;
		ScrollParams.m_ScrollUnit = 54.0f;
		ScrollParams.m_ScrollbarMargin = 2.0f;
		ScrollParams.m_SliderMinSize = 20.0f;
		s_SearchScrollRegion.Begin(&RailBody, &ScrollParams);

		static CButtonContainer s_aSearchButtons[SETTINGS_LENGTH];
		int Matches = 0;
		for(int MatchCategory = 0; MatchCategory < SETTINGS_CATEGORY_COUNT; ++MatchCategory)
		{
			bool HeaderDrawn = false;
			for(int i = 0; i < SettingsCategoryPageCount(MatchCategory); ++i)
			{
				const int Page = SettingsCategoryPage(MatchCategory, i);
				if(!SettingsPageMatchesSearch(Page, Sixup, m_SettingsSearchInput.GetString()))
					continue;

				if(!HeaderDrawn)
				{
					CUIRect Header;
					RailBody.HSplitTop(13.0f, &Header, &RailBody);
					RailBody.HSplitTop(2.0f, nullptr, &RailBody);
					if(s_SearchScrollRegion.AddRect(Header))
					{
						SLabelProperties HeaderProps;
						HeaderProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.34f));
						Ui()->DoLabel(&Header, SettingsCategoryName(MatchCategory), 7.5f, TEXTALIGN_ML, HeaderProps);
					}
					HeaderDrawn = true;
				}

				CUIRect Row;
				RailBody.HSplitTop(23.0f, &Row, &RailBody);
				RailBody.HSplitTop(2.0f, nullptr, &RailBody);
				++Matches;
				if(s_SearchScrollRegion.AddRect(Row) && Ui()->DoFeXButton(&s_aSearchButtons[Page], Row, SettingsPageIcon(Page), SettingsPageName(Page, Sixup), Page == ActivePage, false, false, 8.5f))
				{
					g_Config.m_UiSettingsCategory = MatchCategory;
					SetSettingsPage(Page);
				}
			}
		}

		if(Matches == 0)
		{
			CUIRect Empty;
			RailBody.HSplitTop(20.0f, &Empty, &RailBody);
			s_SearchScrollRegion.AddRect(Empty);
			SLabelProperties EmptyProps;
			EmptyProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.46f));
			EmptyProps.m_MaxWidth = Empty.w;
			EmptyProps.m_EllipsisAtEnd = true;
			EmptyProps.m_EnableWidthCheck = false;
			Ui()->DoLabel(&Empty, Localize("No pages match your search."), 8.5f, TEXTALIGN_ML, EmptyProps);
		}
		s_SearchScrollRegion.End();
	}

	static CButtonContainer s_BackButton;
	if(Ui()->DoFeXButton(&s_BackButton, BackButton, FontIcon::CHEVRON_LEFT, Localize("Back"), false, false, false, 9.5f))
	{
		if(Client()->State() == IClient::STATE_OFFLINE)
			SetShowStart(true);
		else
			m_GamePage = PAGE_GAME;
	}

	// The settings page itself: page tabs first, then the scrollable content.
	CUIRect Tabs, Page;
	ContentPanel.Margin(8.0f, &Page);
	Page.HSplitTop(32.0f, &Tabs, &Page);
	Page.HSplitTop(10.0f, nullptr, &Page);

	ActivePage = std::clamp(g_Config.m_UiSettingsPage, 0, SETTINGS_LENGTH - 1);
	if(SettingsCategoryForPage(ActivePage) != Category)
	{
		Category = SettingsCategoryForPage(ActivePage);
		g_Config.m_UiSettingsCategory = Category;
	}

	const int TabCount = SettingsCategoryPageCount(Category);
	const int ActiveIndex = SettingsCategoryPageIndex(Category, ActivePage);
	const float TabGap = 4.0f;
	const float TabWidth = (Tabs.w - TabGap * (TabCount - 1)) / std::max(1, TabCount);

	Tabs.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.035f), IGraphics::CORNER_ALL, 9.0f);

	CAnimator &PillAnimator = CAnimations::Animator(&s_SettingsTabPillAnimId);
	PillAnimator.Reveal((float)ActiveIndex);
	const bool InstantTab = CAnimations::Off() || CAnimations::ReducedMotion();
	const float PillIndex = std::clamp(InstantTab ? (float)ActiveIndex : PillAnimator.RevealValue(), 0.0f, (float)(TabCount - 1));
	CUIRect Pill;
	Pill.x = Tabs.x + PillIndex * (TabWidth + TabGap);
	Pill.y = Tabs.y;
	Pill.w = TabWidth;
	Pill.h = Tabs.h;
	const SUiThemeStyle TabTheme = CUiTheme::Style();
	Pill.Draw(TabTheme.m_Accent.WithAlpha(0.22f), IGraphics::CORNER_ALL, 8.0f);
	Pill.Draw(ColorRGBA(1.0f, 1.0f, 1.0f, 0.055f), IGraphics::CORNER_ALL, 8.0f);

	SLabelProperties TabTextProps;
	TabTextProps.m_EnableWidthCheck = false;
	TabTextProps.m_EllipsisAtEnd = true;
	static CButtonContainer s_aTabButtons[SETTINGS_LENGTH];
	for(int i = 0; i < TabCount; ++i)
	{
		const int PageIndex = SettingsCategoryPage(Category, i);
		CUIRect Tab;
		Tab.x = Tabs.x + i * (TabWidth + TabGap);
		Tab.y = Tabs.y;
		Tab.w = TabWidth;
		Tab.h = Tabs.h;

		const bool Hovered = Ui()->HotItem() == &s_aTabButtons[PageIndex];
		CAnimator &TabAnimator = CAnimations::Animator(&s_aTabButtons[PageIndex]);
		TabAnimator.Hover(Hovered);
		const float Hover = InstantTab ? (Hovered ? 1.0f : 0.0f) : TabAnimator.HoverValue();

		const bool Selected = PageIndex == ActivePage;
		const ColorRGBA TextColor = Selected ? ColorRGBA(1.0f, 1.0f, 1.0f, 0.96f) : ColorRGBA(1.0f, 1.0f, 1.0f, 0.48f + 0.22f * Hover);
		const char *pIcon = SettingsPageIcon(PageIndex);
		const char *pName = SettingsPageName(PageIndex, Sixup);

		const float IconWidth = std::min(12.0f, Tab.h * 0.42f);
		const float NameWidth = TextRender()->TextWidth(9.0f, pName);
		const float GroupWidth = std::min(Tab.w - 8.0f, IconWidth + 4.0f + NameWidth);
		CUIRect IconRect, NameRect;
		IconRect.x = Tab.x + (Tab.w - GroupWidth) * 0.5f;
		IconRect.y = Tab.y;
		IconRect.w = IconWidth;
		IconRect.h = Tab.h;
		NameRect.x = IconRect.x + IconWidth + 4.0f;
		NameRect.y = Tab.y;
		NameRect.w = Tab.w - (NameRect.x - Tab.x) - 4.0f;
		NameRect.h = Tab.h;

		Ui()->RenderFeXFontIcon(IconRect, pIcon, IconWidth, TextColor);
		TabTextProps.SetColor(TextColor);
		TabTextProps.m_MaxWidth = NameRect.w;
		Ui()->DoLabel(&NameRect, pName, 9.0f, TEXTALIGN_ML, TabTextProps);

		if(Ui()->DoButtonLogic(&s_aTabButtons[PageIndex], 0, &Tab, BUTTONFLAG_LEFT))
			SetSettingsPage(PageIndex);
	}

	ActivePage = std::clamp(g_Config.m_UiSettingsPage, 0, SETTINGS_LENGTH - 1);

	if(ActivePage == SETTINGS_LANGUAGE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_LANGUAGE);
		RenderLanguageSettings(Page);
	}
	else if(ActivePage == SETTINGS_GENERAL)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GENERAL);
		RenderSettingsGeneral(Page);
	}
	else if(ActivePage == SETTINGS_PLAYER)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_PLAYER);
		RenderSettingsPlayer(Page);
	}
	else if(ActivePage == SETTINGS_TEE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_TEE);
		if(Client()->IsSixup())
			RenderSettingsTee7(Page);
		else
			RenderSettingsTee(Page);
	}
	else if(ActivePage == SETTINGS_APPEARANCE)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_APPEARANCE);
		RenderSettingsAppearance(Page);
	}
	else if(ActivePage == SETTINGS_CONTROLS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CONTROLS);
		m_MenusSettingsControls.Render(Page);
	}
	else if(ActivePage == SETTINGS_GRAPHICS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GRAPHICS);
		RenderSettingsGraphics(Page);
	}
	else if(ActivePage == SETTINGS_SOUND)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_SOUND);
		RenderSettingsSound(Page);
	}
	else if(ActivePage == SETTINGS_DDNET)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_DDNET);
		RenderSettingsDDNet(Page);
	}
	else if(ActivePage == SETTINGS_ASSETS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_ASSETS);
		RenderSettingsAssets(Page);
	}
	else if(ActivePage == SETTINGS_TCLIENT)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_LANGUAGE);
		RenderSettingsTClient(Page);
	}
	else if(ActivePage == SETTINGS_PROFILES)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_GENERAL);
		RenderSettingsTClientProfiles(Page);
	}
	else if(ActivePage == SETTINGS_CONFIGS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_PLAYER);
		RenderSettingsTClientConfigs(Page);
	}
	else if(ActivePage == SETTINGS_FEX)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		RenderSettingsFeX(Page);
	}
	else if(ActivePage == SETTINGS_FEX_THEME)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		RenderSettingsFeXTheme(Page);
	}
	else if(ActivePage == SETTINGS_FEX_INFO)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		RenderSettingsFeXInfo(Page);
	}
	else if(ActivePage == SETTINGS_CREDITS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_SETTINGS_CREDITS);
		RenderSettingsCredits(Page);
	}
	else
	{
		dbg_assert_failed("ui_settings_page invalid");
	}
}


bool CMenus::RenderHslaScrollbars(CUIRect *pRect, unsigned int *pColor, bool Alpha, float DarkestLight)
{
	const unsigned PrevPackedColor = *pColor;
	ColorHSLA Color(*pColor, Alpha);
	const ColorHSLA OriginalColor = Color;
	const char *apLabels[] = {Localize("Hue"), Localize("Sat."), Localize("Lht."), Localize("Alpha")};
	const float SizePerEntry = 20.0f;
	const float MarginPerEntry = 5.0f;
	const float PreviewMargin = 2.5f;
	const float PreviewHeight = 40.0f + 2 * PreviewMargin;
	const float OffY = (SizePerEntry + MarginPerEntry) * (3 + (Alpha ? 1 : 0)) - PreviewHeight;

	CUIRect Preview;
	pRect->VSplitLeft(PreviewHeight, &Preview, pRect);
	Preview.HSplitTop(OffY / 2.0f, nullptr, &Preview);
	Preview.HSplitTop(PreviewHeight, &Preview, nullptr);

	Preview.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);
	Preview.Margin(PreviewMargin, &Preview);
	Preview.Draw(color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight)), IGraphics::CORNER_ALL, 4.0f + PreviewMargin);

	auto &&RenderHueRect = [&](CUIRect *pColorRect) {
		float CurXOff = pColorRect->x;
		const float SizeColor = pColorRect->w / 6;

		// red to yellow
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(1, 0, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		// yellow to green
		CurXOff += SizeColor;
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(1, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// green to turquoise
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 0, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 1, 0, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// turquoise to blue
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 1, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(0, 1, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// blue to purple
		{
			Graphics()->SetColor4(
				ColorRGBA(0, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(0, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}

		CurXOff += SizeColor;
		// purple to red
		{
			Graphics()->SetColor4(
				ColorRGBA(1, 0, 1, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 0, 1),
				ColorRGBA(1, 0, 1, 1));

			IGraphics::CFreeformItem Freeform(
				CurXOff, pColorRect->y,
				CurXOff + SizeColor, pColorRect->y,
				CurXOff, pColorRect->y + pColorRect->h,
				CurXOff + SizeColor, pColorRect->y + pColorRect->h);
			Graphics()->QuadsDrawFreeform(&Freeform, 1);
		}
	};

	auto &&RenderSaturationRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.s = 0.0f;
		RightColor.s = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderLightingRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColor) {
		ColorHSLA LeftColor = color_cast<ColorHSLA>(CurColor);
		ColorHSLA RightColor = color_cast<ColorHSLA>(CurColor);

		LeftColor.l = DarkestLight;
		RightColor.l = 1.0f;

		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(LeftColor);
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(RightColor);

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	auto &&RenderAlphaRect = [&](CUIRect *pColorRect, const ColorRGBA &CurColorFull) {
		const ColorRGBA LeftColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(0.0f));
		const ColorRGBA RightColorRGBA = color_cast<ColorRGBA>(color_cast<ColorHSLA>(CurColorFull).WithAlpha(1.0f));

		Graphics()->SetColor4(LeftColorRGBA, RightColorRGBA, RightColorRGBA, LeftColorRGBA);

		IGraphics::CFreeformItem Freeform(
			pColorRect->x, pColorRect->y,
			pColorRect->x + pColorRect->w, pColorRect->y,
			pColorRect->x, pColorRect->y + pColorRect->h,
			pColorRect->x + pColorRect->w, pColorRect->y + pColorRect->h);
		Graphics()->QuadsDrawFreeform(&Freeform, 1);
	};

	for(int i = 0; i < 3 + Alpha; i++)
	{
		CUIRect Button, Label;
		pRect->HSplitTop(SizePerEntry, &Button, pRect);
		pRect->HSplitTop(MarginPerEntry, nullptr, pRect);
		Button.VSplitLeft(140.0f, &Label, &Button);
		Label.VMargin(10.0f, &Label);

		Button.Draw(ColorRGBA(0.15f, 0.15f, 0.15f, 1.0f), IGraphics::CORNER_ALL, 1.0f);

		CUIRect Rail;
		Button.Margin(2.0f, &Rail);

		char aBuf[32];

		// Hue
		if(i == 0)
			str_format(aBuf, sizeof(aBuf), "%s: %.1f° (%03d)", apLabels[i], Color[i] * 360.0f, round_to_int(Color[i] * 255.0f));
		// Lht
		else if(i == 2)
		{
			// handle internal light clamping, see `UnclampLighting`
			float Lht = DarkestLight + Color[i] * (1.0f - DarkestLight);
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Lht * 100.0f, round_to_int(Color[i] * 255.0f));
		}
		// Sat and Alpha
		else
			str_format(aBuf, sizeof(aBuf), "%s: %.1f%% (%03d)", apLabels[i], Color[i] * 100.0f, round_to_int(Color[i] * 255.0f));
		Ui()->DoLabel(&Label, aBuf, 12.0f, TEXTALIGN_ML);

		ColorRGBA HandleColor;
		Graphics()->TextureClear();
		Graphics()->TrianglesBegin();
		if(i == 0)
		{
			RenderHueRect(&Rail);
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f));
		}
		else if(i == 1)
		{
			RenderSaturationRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, 1.0f, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f));
		}
		else if(i == 2)
		{
			RenderLightingRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, 0.5f, 1.0f)));
			HandleColor = color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight));
		}
		else if(i == 3)
		{
			RenderAlphaRect(&Rail, color_cast<ColorRGBA>(ColorHSLA(Color.h, Color.s, Color.l, 1.0f).UnclampLighting(DarkestLight)));
			HandleColor = color_cast<ColorRGBA>(Color.UnclampLighting(DarkestLight));
		}
		Graphics()->TrianglesEnd();

		Color[i] = Ui()->DoScrollbarH(&((char *)pColor)[i], &Button, Color[i], &HandleColor);
	}

	if(OriginalColor != Color)
	{
		*pColor = Color.Pack(Alpha);
	}
	return PrevPackedColor != *pColor;
}
