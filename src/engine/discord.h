#ifndef ENGINE_DISCORD_H
#define ENGINE_DISCORD_H

#include "kernel.h"

#include <base/types.h>

#include <engine/serverbrowser.h>

/**
 * What the rich presence says, already resolved from the player's format strings.
 *
 * The formatting lives in `discord_presence.cpp` because it reads the config, and
 * the config header cannot be included in the file that pulls in the Discord SDK
 * on Windows (both define `IStorage`).
 */
struct SDiscordPresence
{
	char m_aDetails[128];
	char m_aState[128];
	char m_aLargeImage[128];
	char m_aLargeText[128];
	int64_t m_AppId;
	bool m_ShowPlayers;
	bool m_ShowTime;
};

/**
 * Builds the presence from the configured format strings.
 *
 * Placeholders: %client% %version% %server% %map% %players% %count% %max% %name%
 * %clan% %skin%. `pServerInfo` is null outside a server, and empty placeholders
 * are cleaned up so no dangling separators are shown.
 */
void FormatDiscordPresence(SDiscordPresence &Presence, const CServerInfo *pServerInfo, int PlayerCount, bool InGame);

class IDiscord : public IInterface
{
	MACRO_INTERFACE("discord")
public:
	virtual void Update(bool Enabled) = 0;

	virtual void ClearGameInfo() = 0;
	virtual void SetGameInfo(const CServerInfo &ServerInfo, bool Registered) = 0;
	virtual void UpdateServerInfo(const CServerInfo &ServerInfo) = 0;
	virtual void UpdatePlayerCount(int Count) = 0;
};

IDiscord *CreateDiscord();

#endif // ENGINE_DISCORD_H
