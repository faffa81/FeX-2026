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
	constexpr float SETTINGS_CATEGORY_ROW_HEIGHT = 27.0f;
	constexpr float SETTINGS_CATEGORY_ROW_GAP = 3.0f;
	constexpr float SETTINGS_PAGE_ROW_HEIGHT = 22.0f;
	constexpr float SETTINGS_PAGE_ROW_GAP = 2.0f;

	// One spring per category so the opened list can be reversed mid-animation.
	static const int s_aSettingsCategoryExpandAnimIds[SETTINGS_CATEGORY_COUNT] = {10, 11, 12, 13};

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
		CMenus::SETTINGS_FEX_QUICKACTIONS,
		CMenus::SETTINGS_FEX_PASSWORDS,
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
		case CMenus::SETTINGS_FEX_QUICKACTIONS: return Localize("Quick Actions");
		case CMenus::SETTINGS_FEX_PASSWORDS: return Localize("Passwords");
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
		case CMenus::SETTINGS_FEX_QUICKACTIONS: return FontIcon::LAYER_GROUP;
		case CMenus::SETTINGS_FEX_PASSWORDS: return FontIcon::FILE;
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
		case CMenus::SETTINGS_FEX_QUICKACTIONS: return "quick actions wheel hotbar palette sequences binds";
		case CMenus::SETTINGS_FEX_PASSWORDS: return "passwords login register account server";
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
		const float Half = std::max(3.4f, std::min(Rect.w, Rect.h) * 0.30f);
		const float Angle = RotationDegrees * (pi / 180.0f);
		const float Cos = std::cos(Angle);
		const float Sin = std::sin(Angle);
		auto Rotate = [&](const vec2 &Point) {
			return vec2(Center.x + Point.x * Cos - Point.y * Sin, Center.y + Point.x * Sin + Point.y * Cos);
		};
		const vec2 Start = Rotate(vec2(-Half, -Half * 0.45f));
		const vec2 Middle = Rotate(vec2(0.0f, Half * 0.45f));
		const vec2 End = Rotate(vec2(Half, -Half * 0.45f));
		const float Thickness = std::max(1.6f, Rect.h * 0.085f);

		IGraphics *pGraphics = pUi->Graphics();
		pGraphics->TextureClear();
		pGraphics->TrianglesBegin();
		auto Stroke = [&](const vec2 &From, const vec2 &To, const ColorRGBA &StrokeColor, const vec2 &Offset) {
			const vec2 Direction = normalize(To - From);
			const vec2 Normal = vec2(-Direction.y, Direction.x) * (Thickness * 0.5f);
			pGraphics->SetColor4(StrokeColor, StrokeColor, StrokeColor, StrokeColor);
			IGraphics::CFreeformItem Item(
				From.x + Normal.x + Offset.x, From.y + Normal.y + Offset.y,
				To.x + Normal.x + Offset.x, To.y + Normal.y + Offset.y,
				To.x - Normal.x + Offset.x, To.y - Normal.y + Offset.y,
				From.x - Normal.x + Offset.x, From.y - Normal.y + Offset.y);
			pGraphics->QuadsDrawFreeform(&Item, 1);
		};
		// A dark underlay keeps the thin arrow readable on the bright active row
		// without needing a background plate behind it.
		const ColorRGBA Shadow(0.0f, 0.0f, 0.0f, Color.a * 0.45f);
		Stroke(Start, Middle, Shadow, vec2(0.0f, 0.9f));
		Stroke(Middle, End, Shadow, vec2(0.0f, 0.9f));
		Stroke(Start, Middle, Color, vec2(0.0f, 0.0f));
		Stroke(Middle, End, Color, vec2(0.0f, 0.0f));
		pGraphics->TrianglesEnd();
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
		// Four category rows, each with an arrow on the right. The active row
		// unfolds its page buttons in place; the arrow turns from right to down
		// while the list grows out of the header, so nothing pops into place.
		const bool Instant = CAnimations::Off() || CAnimations::ReducedMotion();
		static CButtonContainer s_aCategoryButtons[SETTINGS_CATEGORY_COUNT];
		static CButtonContainer s_aCategoryPages[SETTINGS_LENGTH];
		struct SChevronDraw
		{
			CUIRect m_Rect;
			float m_Rotation;
			float m_Alpha;
		};
		SChevronDraw aChevrons[SETTINGS_CATEGORY_COUNT];
		int ChevronCount = 0;
		for(int CategoryIndex = 0; CategoryIndex < SETTINGS_CATEGORY_COUNT; ++CategoryIndex)
		{
			CUIRect Header;
			RailBody.HSplitTop(SETTINGS_CATEGORY_ROW_HEIGHT, &Header, &RailBody);
			RailBody.HSplitTop(SETTINGS_CATEGORY_ROW_GAP, nullptr, &RailBody);

			const bool ActiveCategory = CategoryIndex == Category;
			const bool Expanded = ActiveCategory && !m_SettingsCategoryCollapsed;
			CAnimator &ExpandAnimator = CAnimations::Animator(&s_aSettingsCategoryExpandAnimIds[CategoryIndex]);
			ExpandAnimator.Select(Expanded);
			const float Expansion = Instant ? (Expanded ? 1.0f : 0.0f) : std::clamp(ExpandAnimator.SelectValue(), 0.0f, 1.0f);

			if(Ui()->DoFeXButton(&s_aCategoryButtons[CategoryIndex], Header, nullptr, SettingsCategoryName(CategoryIndex), ActiveCategory, false, false, 9.0f))
			{
				if(ActiveCategory)
				{
					m_SettingsCategoryCollapsed = !m_SettingsCategoryCollapsed;
				}
				else
				{
					m_SettingsCategoryCollapsed = false;
					g_Config.m_UiSettingsCategory = CategoryIndex;
					SetSettingsPage(SettingsCategoryPage(CategoryIndex, 0));
				}
			}

			CUIRect ChevronRect = Header;
			ChevronRect.x = Header.x + Header.w - 24.0f;
			ChevronRect.w = 14.0f;
			aChevrons[ChevronCount++] = {ChevronRect, -90.0f + 90.0f * Expansion, 0.55f + 0.35f * Expansion};

			if(!ActiveCategory)
				continue;

			// The page list reserves exactly as much height as the eased value has
			// unfolded, so the categories below glide down with it.
			const int PageCount = SettingsCategoryPageCount(CategoryIndex);
			const float PageStep = SETTINGS_PAGE_ROW_HEIGHT + SETTINGS_PAGE_ROW_GAP;
			const float PagesHeight = PageCount * PageStep * Expansion;
			CUIRect Pages, Rest;
			RailBody.HSplitTop(PagesHeight, &Pages, &Rest);
			if(PagesHeight > 1.0f)
			{
				Ui()->ClipEnable(&Pages);
				for(int PageIndex = 0; PageIndex < PageCount; ++PageIndex)
				{
					const float RowProgress = std::clamp(Expansion * PageCount - (float)PageIndex, 0.0f, 1.0f);
					CUIRect Row;
					Row.x = Pages.x + (1.0f - RowProgress) * 7.0f;
					Row.y = Pages.y + (float)PageIndex * PageStep;
					Row.w = Pages.w - (1.0f - RowProgress) * 7.0f;
					Row.h = SETTINGS_PAGE_ROW_HEIGHT;

					const int Page = SettingsCategoryPage(CategoryIndex, PageIndex);
					if(Ui()->DoFeXButton(&s_aCategoryPages[Page], Row, SettingsPageIcon(Page), SettingsPageName(Page, Sixup), Page == ActivePage, false, false, 8.5f))
						SetSettingsPage(Page);
				}
				Ui()->ClipDisable();
			}
			RailBody = Rest;
			RailBody.HSplitTop(4.0f, nullptr, &RailBody);
		}

		// Arrows are drawn after every row so no button surface or unfolded page
		// can cover them; they stay on top of the rail.
		for(int ChevronIndex = 0; ChevronIndex < ChevronCount; ++ChevronIndex)
		{
			const SChevronDraw &Chevron = aChevrons[ChevronIndex];
			DrawSettingsChevron(Ui(), Chevron.m_Rect, Chevron.m_Rotation, ColorRGBA(1.0f, 1.0f, 1.0f, Chevron.m_Alpha));
		}

		SLabelProperties DescriptionProps;
		DescriptionProps.SetColor(ColorRGBA(1.0f, 1.0f, 1.0f, 0.40f));
		DescriptionProps.m_MaxWidth = RailBody.w;
		DescriptionProps.m_EllipsisAtEnd = true;
		DescriptionProps.m_EnableWidthCheck = false;
		CUIRect Label;
		RailBody.HSplitTop(8.0f, nullptr, &RailBody);
		RailBody.HSplitTop(14.0f, &Label, &RailBody);
		Ui()->DoLabel(&Label, SettingsCategoryDescription(Category), 8.5f, TEXTALIGN_ML, DescriptionProps);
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
					m_SettingsCategoryCollapsed = false;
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

	// The page buttons live in the rail accordion, so the content card belongs
	// entirely to the page itself.
	CUIRect Page;
	ContentPanel.Margin(8.0f, &Page);

	// Only the page card eases in, and it comes from the side of the page list the
	// user moved towards. The rail, the search field and the card edges stay put,
	// so the control that was just pressed never moves out from under the cursor.
	const float PageSlide = (1.0f - m_SettingsPageAnim) * 12.0f * (float)m_SettingsPageAnimDir;
	const bool SlidePage = absolute(PageSlide) > 0.01f;
	if(SlidePage)
	{
		Ui()->ClipEnable(&ContentPanel);
		Page.x += PageSlide;
	}

	ActivePage = std::clamp(g_Config.m_UiSettingsPage, 0, SETTINGS_LENGTH - 1);
	if(SettingsCategoryForPage(ActivePage) != Category)
	{
		Category = SettingsCategoryForPage(ActivePage);
		g_Config.m_UiSettingsCategory = Category;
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
	else if(ActivePage == SETTINGS_FEX_QUICKACTIONS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		// The FeX pages are the editable ones: the TClient pages remain for the
		// TClient settings and do not share their selection state.
		RenderSettingsFeXQuickActions(Page);
	}
	else if(ActivePage == SETTINGS_FEX_PASSWORDS)
	{
		GameClient()->m_MenuBackground.ChangePosition(CMenuBackground::POS_START);
		RenderSettingsFeXPasswords(Page);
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

	if(SlidePage)
		Ui()->ClipDisable();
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
