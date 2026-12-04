/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#ifndef GAME_CLIENT_COMPONENTS_MENUS_START_H
#define GAME_CLIENT_COMPONENTS_MENUS_START_H

#include <game/client/component.h>
#include <game/client/ui_rect.h>

class CButtonContainer;
struct CServerInfo;

class CMenusStart : public CComponentInterfaces
{
public:
	void RenderStartMenu(CUIRect MainView);

private:
	bool CheckHotKey(int Key) const;

	// FeX: dashboard widgets, drawn on top of the glass surface of the main menu
	bool DoNavItem(CButtonContainer *pId, CUIRect *pRect, const char *pIcon, const char *pText, bool Active = false, bool Small = false);
	bool DoPlayerCard(CButtonContainer *pId, const CUIRect &Rect);
	bool DoQuickPlayRow(CButtonContainer *pId, const CUIRect &Rect, const CServerInfo *pInfo, bool &Hovered);
};

#endif
