/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_TOAST_H
#define GAME_CLIENT_UI_TOAST_H

#include <game/client/ui_rect.h>

#include <vector>

class CUi;

/**
 * Small, reusable notification stack.
 *
 * The menu uses it for connection/download feedback and other menu notices.
 * loading. It is deliberately independent of CMenus so the server browser and
 * future pages can add messages without owning a second notification system.
 */
class CUiToast
{
public:
	enum class EKind
	{
		INFO,
		SUCCESS,
		WARNING,
		ERROR,
		PROGRESS,
	};

	struct SToast
	{
		int m_Id;
		char m_aTitle[96];
		char m_aBody[256];
		EKind m_Kind;
		bool m_HasProgress;
		float m_Progress;
		double m_Born;
		double m_Lifetime;
	};

	int Add(const char *pTitle, const char *pBody, EKind Kind = EKind::INFO, double Lifetime = 4.5);
	int AddProgress(const char *pTitle, const char *pBody);
	void SetProgress(int Id, float Progress);
	void SetBody(int Id, const char *pBody);
	void Remove(int Id);
	void Clear();

	/** Draws the stack in the lower-right corner of the UI screen. */
	void Render(CUi *pUi, const CUIRect &Screen);

private:
	std::vector<SToast> m_vToasts;
	int m_NextId = 1;
};

#endif
