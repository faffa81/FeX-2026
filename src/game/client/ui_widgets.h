/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_WIDGETS_H
#define GAME_CLIENT_UI_WIDGETS_H

#include <game/client/ui_rect.h>

class CUi;

/**
 * Reusable dashboard widgets. Widgets draw themselves and leave persistence
 * to the caller, so the main menu and future pages can arrange them freely.
 */
namespace CUiWidgets
{
	/**
	 * Large glass clock.
	 *
	 * @param ThemeOverride -1 follows the UI theme, otherwise 1 = liquid,
	 *        2 = frosted, 3 = normal.
	 */
	void Clock(CUi *pUi, const CUIRect &Rect, int ThemeOverride = -1);
}

#endif
