// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_BOOTINTRO_H
#define GAME_CLIENT_COMPONENTS_FEX_BOOTINTRO_H

#include <game/client/component.h>
#include <game/client/ui_rect.h>

/**
 * The one-time first-launch sequence. It is drawn by CMenus before the regular
 * dashboard and owns its own input handling, so the menu cannot react to the
 * click that skips the intro.
 */
class CBootIntro : public CComponent
{
public:
	CBootIntro();

	int Sizeof() const override { return sizeof(*this); }
	void OnUpdate() override;
	void OnShutdown() override;

	/** Returns true while the intro owns the screen. */
	bool Render();
	bool IsActive() const { return m_Active; }

private:
	bool m_Active = false;
	bool m_CheckedFirstLaunch = false;
	bool m_Started = false;
	bool m_WasMouseDown = false;
	bool m_Finished = false;

	float m_Elapsed = 0.0f;
	int64_t m_LastTick = 0;
	int m_SoundId = -1;

	void Start();
	void Finish();
	void DrawStars(const CUIRect &Screen, float Time, float Alpha);
};

#endif
