// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_PLAYSTATS_H
#define GAME_CLIENT_COMPONENTS_FEX_PLAYSTATS_H

#include <game/client/component.h>

#include <cstdint>

/**
 * Local, encrypted play profile: launch count, first launch date, total time
 * with the client open and time actually spent in a game. The file stores
 * milliseconds so short sessions still add up before they reach an hour.
 */
class CPlayStats : public CComponent
{
public:
	CPlayStats();

	int Sizeof() const override { return sizeof(*this); }
	void OnInit() override;
	void OnUpdate() override;
	void OnStateChange(int NewState, int OldState) override;
	void OnShutdown() override;

	uint64_t Launches() const { return m_Launches; }
	int64_t FirstLaunch() const { return m_FirstLaunch; }
	uint64_t TotalSeconds() const { return m_TotalMs / 1000; }
	uint64_t GameSeconds() const { return m_GameMs / 1000; }
	bool IntroSeen() const { return m_IntroSeen; }
	/** True only for the first run that has not completed or skipped the intro. */
	bool WasFirstLaunch() const { return m_Launches <= 1 && !m_IntroSeen; }

	void MarkIntroSeen();

	/** "0m", "42m", "3h 07m"; never prints seconds, so the menu stays calm. */
	static void FormatDuration(uint64_t Seconds, char *pOut, int OutSize);
	/** Local date of the first launch as YYYY-MM-DD. */
	void FormatFirstLaunch(char *pOut, int OutSize) const;

private:
	uint64_t m_Launches = 0;
	int64_t m_FirstLaunch = 0;
	uint64_t m_TotalMs = 0;
	uint64_t m_GameMs = 0;
	bool m_IntroSeen = false;

	int64_t m_LastTick = 0;
	int64_t m_LastSave = 0;

	void Load();
	bool Save() const;
};

#endif
