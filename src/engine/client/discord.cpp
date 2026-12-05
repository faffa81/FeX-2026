#include <base/dbg.h>
#include <base/mem.h>
#include <base/net.h>
#include <base/secure.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/discord.h>

#if defined(CONF_DISCORD)
#include <discord_game_sdk.h>

typedef enum EDiscordResult(DISCORD_API *FDiscordCreate)(DiscordVersion, struct DiscordCreateParams *, struct IDiscordCore **);

#if defined(CONF_DISCORD_DYNAMIC)
#include <dlfcn.h>
static FDiscordCreate GetDiscordCreate()
{
	void *pSdk = dlopen("discord_game_sdk.so", RTLD_NOW);
	if(!pSdk)
	{
		return nullptr;
	}
	return (FDiscordCreate)dlsym(pSdk, "DiscordCreate");
}
#else
static FDiscordCreate GetDiscordCreate()
{
	return DiscordCreate;
}
#endif

class CDiscord : public IDiscord
{
	DiscordActivity m_Activity;
	bool m_UpdateActivity = false;
	int64_t m_LastActivityUpdate = 0;

	// What the presence is built from. The server info is only valid while
	// connected, so it is copied when the client reports it.
	bool m_InGame = false;
	bool m_Registered = false;
	CServerInfo m_ServerInfo;
	int m_PlayerCount = 0;
	int64_t m_StartTime = 0;

	SDiscordPresence m_Presence;

	IDiscordCore *m_pCore;
	IDiscordActivityEvents m_ActivityEvents;
	IDiscordActivityManager *m_pActivityManager;

	FDiscordCreate m_pfnDiscordCreate;
	bool m_Enabled;
	int64_t m_AppId;

public:
	bool Init(FDiscordCreate pfnDiscordCreate)
	{
		m_pfnDiscordCreate = pfnDiscordCreate;
		m_Enabled = false;
		m_AppId = 0;
		m_pCore = nullptr;
		m_pActivityManager = nullptr;
		m_StartTime = time_timestamp();
		mem_zero(&m_Activity, sizeof(m_Activity));
		RefreshPresence();
		return InitDiscord();
	}

	bool InitDiscord()
	{
		if(m_pCore)
		{
			m_pCore->destroy(m_pCore);
			m_pCore = nullptr;
			m_pActivityManager = nullptr;
		}
		if(!m_Enabled)
			return false;

		mem_zero(&m_ActivityEvents, sizeof(m_ActivityEvents));

		m_ActivityEvents.on_activity_join = &CDiscord::OnActivityJoin;
		m_pActivityManager = nullptr;

		m_AppId = m_Presence.m_AppId;
		if(m_AppId == 0)
		{
			dbg_msg("discord", "no valid Discord application id, rich presence disabled");
			return true;
		}

		DiscordCreateParams Params;
		DiscordCreateParamsSetDefault(&Params);

		Params.client_id = m_AppId;
		Params.flags = EDiscordCreateFlags::DiscordCreateFlags_NoRequireDiscord;
		Params.event_data = this;
		Params.activity_events = &m_ActivityEvents;

		const int Error = m_pfnDiscordCreate(DISCORD_VERSION, &Params, &m_pCore);

		if(Error != DiscordResult_Ok)
		{
			dbg_msg("discord", "error initializing discord instance, error=%d", Error);
			m_pCore = nullptr;
			return true;
		}

		m_pActivityManager = m_pCore->get_activity_manager(m_pCore);

		// which application to launch when joining activity
		m_pActivityManager->register_command(m_pActivityManager, CONNECTLINK_DOUBLE_SLASH);
		m_pActivityManager->register_steam(m_pActivityManager, 412220); // steam id

		m_UpdateActivity = true;
		return false;
	}

	void Update(bool Enabled) override
	{
		const bool Toggled = m_Enabled != Enabled;
		m_Enabled = Enabled;

		if(Toggled)
			InitDiscord();

		if(m_pCore && m_Enabled)
		{
			// Discord allows 5 updates per 20 seconds; one every 5 seconds stays
			// inside that and still picks up a change of server, map or formatting
			// while the player is in game.
			if(time_get() > m_LastActivityUpdate + time_freq() * 5)
			{
				m_LastActivityUpdate = time_get();
				RefreshPresence();
				if(m_AppId != m_Presence.m_AppId)
					InitDiscord(); // the player changed the application id

				if(m_UpdateActivity && m_pActivityManager)
				{
					m_UpdateActivity = false;
					m_pActivityManager->update_activity(m_pActivityManager, &m_Activity, nullptr, nullptr);
				}
			}

			m_pCore->run_callbacks(m_pCore);
		}
	}

	void ClearGameInfo() override
	{
		m_InGame = false;
		m_Registered = false;
		RefreshPresence();
	}

	void SetGameInfo(const CServerInfo &ServerInfo, bool Registered) override
	{
		m_InGame = true;
		m_Registered = Registered;
		m_ServerInfo = ServerInfo;
		m_PlayerCount = ServerInfo.m_NumClients;
		RefreshPresence();
	}

	void UpdateServerInfo(const CServerInfo &ServerInfo) override
	{
		m_ServerInfo = ServerInfo;
		RefreshPresence();
	}

	void UpdatePlayerCount(int Count) override
	{
		if(m_PlayerCount == Count)
			return;
		m_PlayerCount = Count;
		RefreshPresence();
	}

	/**
	 * Builds the whole activity and swaps it in when anything actually changed, so
	 * an idle client never re-pushes the same presence.
	 */
	void RefreshPresence()
	{
		FormatDiscordPresence(m_Presence, m_InGame ? &m_ServerInfo : nullptr, m_PlayerCount, m_InGame);

		DiscordActivity Activity;
		mem_zero(&Activity, sizeof(Activity));

		str_copy(Activity.details, m_Presence.m_aDetails, sizeof(Activity.details));
		str_copy(Activity.state, m_Presence.m_aState, sizeof(Activity.state));
		if(m_Presence.m_aLargeImage[0] != '\0')
			str_copy(Activity.assets.large_image, m_Presence.m_aLargeImage, sizeof(Activity.assets.large_image));
		str_copy(Activity.assets.large_text, m_Presence.m_aLargeText, sizeof(Activity.assets.large_text));

		if(m_Presence.m_ShowTime && m_StartTime > 0)
			Activity.timestamps.start = m_StartTime;

		Activity.instance = m_InGame;
		// private makes it so the game isn't public to join, but there's 'Ask to
		// Join' button instead
		Activity.party.privacy = m_Registered ? DiscordActivityPartyPrivacy_Public : DiscordActivityPartyPrivacy_Private;

		if(m_InGame)
		{
			// The join secret is what the Join button connects to, so it is only
			// ever the address of the server actually being played.
			char aAddr[NETADDR_MAXSTRSIZE];
			net_addr_str(&m_ServerInfo.m_aAddresses[0], aAddr, sizeof(aAddr), true);
			str_copy(Activity.secrets.join, aAddr, sizeof(Activity.secrets.join));

			if(m_Presence.m_ShowPlayers)
			{
				Activity.party.size.current_size = m_PlayerCount;
				Activity.party.size.max_size = m_ServerInfo.m_MaxClients;
			}

			if(m_Registered)
			{
				// A stable id per server, hashed because ':' breaks the id.
				char aPartyId[SHA256_MAXSTRSIZE];
				const SHA256_DIGEST PartyIdSha256 = sha256(aAddr, str_length(aAddr));
				sha256_str(PartyIdSha256, aPartyId, sizeof(aPartyId));
				str_copy(Activity.party.id, aPartyId, sizeof(Activity.party.id));
			}
			else
			{
				// Private parties get a random id so the server ip does not leak.
				char aPartyId[sizeof(Activity.party.id)];
				mem_zero(aPartyId, sizeof(aPartyId));
				secure_random_password(aPartyId, sizeof(aPartyId) - 1, 64);
				str_copy(Activity.party.id, aPartyId, sizeof(Activity.party.id));
			}
		}

		if(mem_comp(&Activity, &m_Activity, sizeof(Activity)) != 0)
		{
			m_Activity = Activity;
			m_UpdateActivity = true;
		}
	}

	static void DISCORD_CALLBACK OnActivityJoin(void *pEventData, const char *pSecret)
	{
		CDiscord *pSelf = static_cast<CDiscord *>(pEventData);
		IClient *pClient = pSelf->Kernel()->RequestInterface<IClient>();
		if(pSecret && pSecret[0] != '\0')
			pClient->Connect(pSecret);
	}

	~CDiscord() override
	{
		if(m_pCore)
			m_pCore->destroy(m_pCore);
	}
};

static IDiscord *CreateDiscordImpl()
{
	FDiscordCreate pfnDiscordCreate = GetDiscordCreate();
	if(!pfnDiscordCreate)
	{
		return nullptr;
	}
	CDiscord *pDiscord = new CDiscord();
	if(pDiscord->Init(pfnDiscordCreate))
	{
		delete pDiscord;
		return nullptr;
	}
	return pDiscord;
}
#else
static IDiscord *CreateDiscordImpl()
{
	return nullptr;
}
#endif

class CDiscordStub : public IDiscord
{
	void Update(bool Enabled) override {}
	void ClearGameInfo() override {}
	void SetGameInfo(const CServerInfo &ServerInfo, bool Registered) override {}
	void UpdateServerInfo(const CServerInfo &ServerInfo) override {}
	void UpdatePlayerCount(int Count) override {}
};

IDiscord *CreateDiscord()
{
	IDiscord *pDiscord = CreateDiscordImpl();
	if(pDiscord)
	{
		return pDiscord;
	}
	return new CDiscordStub();
}
