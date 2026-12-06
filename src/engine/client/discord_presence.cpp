// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <base/mem.h>
#include <base/str.h>

#include <engine/discord.h>
#include <engine/shared/config.h>

namespace
{
	constexpr const char *PRESENCE_CLIENT = "FeX";
	constexpr const char *PRESENCE_MENU = "In the main menu";

	/**
	 * A placeholder for something that does not exist yet (no server, no clan)
	 * expands to nothing, which leaves the separators written around it dangling.
	 * Clean those up here so players write one format string instead of two.
	 */
	void TrimPresence(char *pBuf)
	{
		while(pBuf[0] == ' ' || pBuf[0] == '\t')
			mem_move(pBuf, pBuf + 1, str_length(pBuf + 1) + 1);

		char *pPair;
		while((pPair = const_cast<char *>(str_find(pBuf, "()"))) != nullptr)
			mem_move(pPair, pPair + 2, str_length(pPair + 2) + 1);

		for(;;)
		{
			int Length = str_length(pBuf);
			while(Length > 0 && (pBuf[Length - 1] == ' ' || pBuf[Length - 1] == '\t'))
				pBuf[--Length] = '\0';
			if(Length == 0)
				return;

			const char Last = pBuf[Length - 1];
			const bool MiddleDot = Length >= 2 && pBuf[Length - 2] == '\xc2' && pBuf[Length - 1] == '\xb7';
			const bool Separator = Last == '-' || Last == '|' || Last == ',' || Last == ':' ||
					       Last == '(' || Last == '[' || Last == '/';
			if(MiddleDot)
				pBuf[Length - 2] = '\0';
			else if(Separator)
				pBuf[Length - 1] = '\0';
			else
				return;
		}
	}

	const char *PresenceValue(const char *pToken, int TokenLength, const CServerInfo *pServerInfo, int PlayerCount, char *pBuf, int BufSize)
	{
		const auto Is = [pToken, TokenLength](const char *pName) {
			return str_length(pName) == TokenLength && str_comp_num(pToken, pName, TokenLength) == 0;
		};

		if(Is("client"))
			return PRESENCE_CLIENT;
		if(Is("version"))
			return FEX_VERSION;
		if(Is("name"))
			return g_Config.m_PlayerName;
		if(Is("clan"))
			return g_Config.m_PlayerClan;
		if(Is("skin"))
			return g_Config.m_ClDummy ? g_Config.m_ClDummySkin : g_Config.m_ClPlayerSkin;
		if(Is("server"))
			return pServerInfo ? pServerInfo->m_aName : "";
		if(Is("map"))
			return pServerInfo ? pServerInfo->m_aMap : "";
		if(Is("count"))
		{
			str_format(pBuf, BufSize, "%d", pServerInfo ? pServerInfo->m_NumClients : PlayerCount);
			return pBuf;
		}
		if(Is("max"))
		{
			str_format(pBuf, BufSize, "%d", pServerInfo ? pServerInfo->m_MaxClients : 0);
			return pBuf;
		}
		if(Is("players"))
		{
			const int Count = pServerInfo ? pServerInfo->m_NumClients : PlayerCount;
			const int Max = pServerInfo ? pServerInfo->m_MaxClients : 0;
			if(Max > 0)
				str_format(pBuf, BufSize, "%d/%d", Count, Max);
			else if(Count > 0)
				str_format(pBuf, BufSize, "%d", Count);
			else
				pBuf[0] = '\0';
			return pBuf;
		}
		return nullptr;
	}

	void FormatPresence(char *pOut, int OutSize, const char *pFormat, const CServerInfo *pServerInfo, int PlayerCount)
	{
		char aScratch[64];
		char aBuffer[512];
		int Write = 0;

		for(const char *p = pFormat; *p != '\0';)
		{
			if(*p != '%')
			{
				if(Write < (int)sizeof(aBuffer) - 1)
					aBuffer[Write++] = *p;
				++p;
				continue;
			}

			const char *pEnd = str_find(p + 1, "%");
			if(!pEnd)
			{
				if(Write < (int)sizeof(aBuffer) - 1)
					aBuffer[Write++] = *p;
				++p;
				continue;
			}

			const int TokenLength = (int)(pEnd - (p + 1));
			const char *pValue = TokenLength == 0 ? "%" : PresenceValue(p + 1, TokenLength, pServerInfo, PlayerCount, aScratch, sizeof(aScratch));
			if(pValue)
			{
				const int ValueLength = str_length(pValue);
				for(int i = 0; i < ValueLength && Write < (int)sizeof(aBuffer) - 1; ++i)
					aBuffer[Write++] = pValue[i];
			}
			else
			{
				// Keep an unknown placeholder visible so a typo can be spotted.
				for(const char *q = p; q <= pEnd && Write < (int)sizeof(aBuffer) - 1; ++q)
					aBuffer[Write++] = *q;
			}
			p = pEnd + 1;
		}
		aBuffer[Write] = '\0';
		TrimPresence(aBuffer);
		str_copy(pOut, aBuffer, OutSize);
	}
} // namespace

void FormatDiscordPresence(SDiscordPresence &Presence, const CServerInfo *pServerInfo, int PlayerCount, bool InGame)
{
	mem_zero(&Presence, sizeof(Presence));

	Presence.m_AppId = str_toint64_base(g_Config.m_FexRpcAppId);
	Presence.m_ShowPlayers = g_Config.m_FexRpcShowPlayers != 0;
	Presence.m_ShowTime = g_Config.m_FexRpcShowTime != 0;

	if(!g_Config.m_FexRpc)
		return;

	FormatPresence(Presence.m_aDetails, sizeof(Presence.m_aDetails), g_Config.m_FexRpcDetails, pServerInfo, PlayerCount);
	FormatPresence(Presence.m_aState, sizeof(Presence.m_aState), g_Config.m_FexRpcState, pServerInfo, PlayerCount);
	FormatPresence(Presence.m_aLargeText, sizeof(Presence.m_aLargeText), g_Config.m_FexRpcLargeText, pServerInfo, PlayerCount);

	if(Presence.m_aDetails[0] == '\0')
		str_format(Presence.m_aDetails, sizeof(Presence.m_aDetails), "%s %s", PRESENCE_CLIENT, FEX_VERSION);
	if(Presence.m_aState[0] == '\0' && !InGame)
		str_copy(Presence.m_aState, PRESENCE_MENU, sizeof(Presence.m_aState));

	str_copy(Presence.m_aLargeImage, g_Config.m_FexRpcLargeImage, sizeof(Presence.m_aLargeImage));
}
