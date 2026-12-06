// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "playstats.h"

#include "encrypted_file.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/storage.h>

#include <ctime>

#include <algorithm>

namespace
{
	const char *const PROFILE_FILE = "fex_profile.vault";
	const char *const PROFILE_KEY_FILE = "fex_profile.key";
	constexpr uint32_t PROFILE_VERSION = 1;
	constexpr size_t PROFILE_SIZE = 4 + 8 + 8 + 8 + 8 + 4;
	constexpr int64_t SAVE_INTERVAL_SECONDS = 30;

	uint64_t LoadU64(const unsigned char *pData)
	{
		uint64_t Value = 0;
		for(int i = 7; i >= 0; i--)
			Value = (Value << 8) | pData[i];
		return Value;
	}

	uint32_t LoadU32(const unsigned char *pData)
	{
		return (uint32_t)pData[0] | ((uint32_t)pData[1] << 8) | ((uint32_t)pData[2] << 16) | ((uint32_t)pData[3] << 24);
	}

	void StoreU64(unsigned char *pData, uint64_t Value)
	{
		for(int i = 0; i < 8; i++)
		{
			pData[i] = (unsigned char)(Value & 0xff);
			Value >>= 8;
		}
	}
} // namespace

CPlayStats::CPlayStats() = default;

void CPlayStats::Load()
{
	std::vector<unsigned char> Data;
	if(FeXVault::Load(Storage(), PROFILE_FILE, PROFILE_KEY_FILE, Data) && Data.size() == PROFILE_SIZE && LoadU32(Data.data()) == PROFILE_VERSION)
	{
		m_Launches = LoadU64(Data.data() + 4);
		m_FirstLaunch = (int64_t)LoadU64(Data.data() + 12);
		m_TotalMs = LoadU64(Data.data() + 20);
		m_GameMs = LoadU64(Data.data() + 28);
		m_IntroSeen = LoadU64(Data.data() + 36) != 0;
		m_Launches++;
		if(m_Launches == 0)
			m_Launches = 1;
	}
	else
	{
		// No readable profile yet: this is the first launch. A damaged file is
		// treated the same way instead of carrying impossible totals forward.
		m_Launches = 1;
		m_FirstLaunch = (int64_t)::time(nullptr);
		m_TotalMs = 0;
		m_GameMs = 0;
		m_IntroSeen = false;
	}

	m_LastTick = time_get();
	m_LastSave = m_LastTick;
	Save();
}

bool CPlayStats::Save() const
{
	unsigned char aData[PROFILE_SIZE];
	StoreU64(aData, PROFILE_VERSION);
	StoreU64(aData + 4, m_Launches);
	StoreU64(aData + 12, (uint64_t)m_FirstLaunch);
	StoreU64(aData + 20, m_TotalMs);
	StoreU64(aData + 28, m_GameMs);
	StoreU64(aData + 36, m_IntroSeen ? 1 : 0);
	return FeXVault::Save(Storage(), PROFILE_FILE, PROFILE_KEY_FILE, aData, sizeof(aData));
}

void CPlayStats::OnInit()
{
	Load();
}

void CPlayStats::OnUpdate()
{
	const int64_t Now = time_get();
	if(m_LastTick != 0 && Now > m_LastTick)
	{
		// A long alt-tab or a sleeping laptop should not turn into hours of
		// playtime, but normal frame hitches still count.
		const int64_t DeltaMs = std::min<int64_t>((Now - m_LastTick) * 1000 / time_freq(), 5000);
		if(DeltaMs > 0)
		{
			m_TotalMs += (uint64_t)DeltaMs;
			const int State = Client()->State();
			if(State == IClient::STATE_ONLINE || State == IClient::STATE_DEMOPLAYBACK)
				m_GameMs += (uint64_t)DeltaMs;
		}
	}
	m_LastTick = Now;

	if(Now - m_LastSave >= SAVE_INTERVAL_SECONDS * time_freq())
	{
		m_LastSave = Now;
		Save();
	}
}

void CPlayStats::OnStateChange(int NewState, int OldState)
{
	(void)NewState;
	(void)OldState;
	Save();
}

void CPlayStats::OnShutdown()
{
	Save();
}

void CPlayStats::MarkIntroSeen()
{
	if(m_IntroSeen)
		return;
	m_IntroSeen = true;
	Save();
}

void CPlayStats::FormatDuration(uint64_t Seconds, char *pOut, int OutSize)
{
	const uint64_t Minutes = Seconds / 60;
	if(Minutes < 60)
	{
		str_format(pOut, OutSize, "%llum", (unsigned long long)Minutes);
		return;
	}

	const uint64_t Hours = Minutes / 60;
	const uint64_t Rest = Minutes % 60;
	str_format(pOut, OutSize, "%lluh %02llum", (unsigned long long)Hours, (unsigned long long)Rest);
}

void CPlayStats::FormatFirstLaunch(char *pOut, int OutSize) const
{
	if(m_FirstLaunch <= 0)
	{
		str_copy(pOut, "unknown", OutSize);
		return;
	}
	str_timestamp_ex((time_t)m_FirstLaunch, pOut, OutSize, "%Y-%m-%d");
}
