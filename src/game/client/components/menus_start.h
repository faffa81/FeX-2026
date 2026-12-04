/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_MENUS_START_H
#define GAME_CLIENT_COMPONENTS_MENUS_START_H

#include <game/client/component.h>
#include <game/client/ui_rect.h>

class CButtonContainer;

class CMenusStart : public CComponentInterfaces
{
public:
	void RenderStartMenu(CUIRect MainView);

private:
	bool CheckHotKey(int Key) const;

	// FeX: dashboard widgets, drawn on top of the glass surface of the main menu
	void DrawCard(const CUIRect &Rect);
	void DrawFontIcon(const CUIRect &Rect, const char *pIcon, float Size, ColorRGBA Color);
	bool DoDashboardButton(CButtonContainer *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active = false, bool Accent = false, bool Centered = false, float FontSize = 10.0f);
	bool DoNavItem(CButtonContainer *pId, CUIRect *pRect, const char *pIcon, const char *pText, bool Active = false, bool Small = false);
	bool DoPlayerCard(CButtonContainer *pId, const CUIRect &Rect);
};

#endif
