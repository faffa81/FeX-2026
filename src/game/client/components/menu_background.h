#ifndef GAME_CLIENT_COMPONENTS_MENU_BACKGROUND_H
#define GAME_CLIENT_COMPONENTS_MENU_BACKGROUND_H

#include <base/types.h>

#include <game/client/components/background.h>
#include <game/client/components/camera.h>

#include <array>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

class IHttpRequest;

// themes
class CTheme
{
public:
	CTheme(const char *pName, bool HasDay, bool HasNight) :
		m_Name(pName), m_HasDay(HasDay), m_HasNight(HasNight) {}

	std::string m_Name;
	bool m_HasDay;
	bool m_HasNight;
	IGraphics::CTextureHandle m_IconTexture;
	bool operator<(const CTheme &Other) const { return m_Name < Other.m_Name; }
};

class CMenuBackground : public CBackground
{
	std::chrono::nanoseconds m_ThemeScanStartTime{0};

public:
	enum
	{
		POS_START = 0,
		POS_DEMOS,
		POS_NEWS,
		POS_SETTINGS_LANGUAGE,
		POS_SETTINGS_GENERAL,
		POS_SETTINGS_PLAYER,
		POS_SETTINGS_TEE,
		POS_SETTINGS_APPEARANCE,
		POS_SETTINGS_CONTROLS,
		POS_SETTINGS_GRAPHICS,
		POS_SETTINGS_SOUND,
		POS_SETTINGS_DDNET,
		POS_SETTINGS_ASSETS,
		POS_SETTINGS_CREDITS,
		POS_SETTINGS_RESERVED0,
		POS_BROWSER_INTERNET,
		POS_BROWSER_LAN,
		POS_BROWSER_FAVORITES,
		POS_BROWSER_CUSTOM0,
		POS_BROWSER_CUSTOM1,
		POS_BROWSER_CUSTOM2,
		POS_BROWSER_CUSTOM3,
		POS_BROWSER_CUSTOM4,
		POS_RESERVED0,
		POS_RESERVED1,
		POS_RESERVED2,

		NUM_POS,
	};

	enum
	{
		POS_BROWSER_CUSTOM_NUM = (POS_BROWSER_CUSTOM4 - POS_BROWSER_CUSTOM0) + 1,
		POS_SETTINGS_RESERVED_NUM = 1,
		POS_RESERVED_NUM = (POS_RESERVED2 - POS_RESERVED0) + 1,
	};

	enum
	{
		PREDEFINED_THEMES_COUNT = 3,
	};

private:
	CCamera m_Camera;

	vec2 m_RotationCenter;
	std::array<vec2, NUM_POS> m_aPositions;
	int m_CurrentPosition;
	vec2 m_CurrentDirection = vec2(1.0f, 0.0f);
	vec2 m_AnimationStartPos;
	bool m_ChangedPosition;
	float m_MoveTime;

	// Scene mode state: the menu shows a checkpoint of the menu map with the
	// player's tee and eases between focus points instead of orbiting forever.
	vec2 m_SceneFocus = vec2(0.0f, 0.0f);
	vec2 m_SceneTarget = vec2(0.0f, 0.0f);
	float m_SceneZoom = 0.7f;
	float m_SceneZoomTarget = 0.7f;
	bool m_WasSceneMode = false;

	bool m_IsInit;
	bool m_Loading;

	// Reusable server-map preview. The menu requests a map from the selected
	// quick play server; the server browser can use the same entry point later.
	enum class EServerMapState
	{
		NONE,
		PENDING,
		DOWNLOADING,
		ACTIVE,
		FAILED,
	};
	EServerMapState m_ServerMapState = EServerMapState::NONE;
	char m_aServerMapName[MAX_MAP_LENGTH] = "";
	int m_ServerMapCrc = 0;
	int m_ServerMapSize = 0;
	int64_t m_ServerMapRequestedAt = 0;
	char m_aServerMapFile[IO_MAX_PATH_LENGTH] = "";
	char m_aServerMapTempFile[IO_MAX_PATH_LENGTH] = "";
	std::shared_ptr<IHttpRequest> m_pServerMapDownload;
	int m_ServerMapToast = -1;
	float m_MapSwapFade = 0.0f;
	bool m_SuppressScene = false;

	void UpdateServerMapPreview();
	bool TryLoadServerMap();
	bool LoadServerMapFile(const char *pFile);
	void StartServerMapDownload();
	void FinishServerMapDownload();
	void FailServerMap(const char *pReason);
	void RestoreMenuMap();

	void ResetPositions();
	void RenderScene();
	void ClampSceneCamera();
	void RenderSceneTee();

	void LoadThemeIcon(CTheme &Theme);
	static int ThemeScan(const char *pName, int IsDir, int DirType, void *pUser);

	std::vector<CTheme> m_vThemes;

public:
	CMenuBackground();
	int Sizeof() const override { return sizeof(*this); }

	void OnInterfacesInit(CGameClient *pClient) override;
	void OnInit() override;
	void OnMapLoad() override;
	void OnRender() override;

	void LoadMenuBackground(bool HasDayHint = true, bool HasNightHint = true);

	bool Render();
	bool IsLoading() const { return m_Loading; }

	/**
	 * Requests a real map for the menu scene. The request is debounced and the
	 * map is loaded from maps/ or downloadedmaps/ first; a miss is fetched from
	 * the configured DDNet map mirror and checked against the server CRC.
	 *
	 * This is intentionally a menu-scene API, not a dashboard one. The server
	 * browser can call the same function when its selection changes.
	 */
	void RequestServerMap(const char *pMap, int Crc, int Size);

	/** Cancels a pending preview and returns to the configured menu map. */
	void ClearServerMap();

	/** True after all local candidates and the mirror download have failed. */
	bool IsServerMapFailed() const { return m_ServerMapState == EServerMapState::FAILED; }

	/** Clears the failed state so the next selection can try the mirror again. */
	void RetryServerMap();

	bool IsServerMapActive() const { return m_ServerMapState == EServerMapState::ACTIVE; }

	/**
	 * Hides just the scene, keeping the map and camera state intact. Settings
	 * pages use this so their own shell is not drawn over the dashboard map.
	 * The preview request/update still runs while hidden, so a selected server
	 * is ready when the dashboard is shown again.
	 */
	void SetSceneSuppressed(bool Suppressed) { m_SuppressScene = Suppressed; }

	class CCamera *GetCurCamera() override;

	void ChangePosition(int PositionNumber);

	std::vector<CTheme> &GetThemes();
};

std::array<vec2, CMenuBackground::NUM_POS> GenerateMenuBackgroundPositions();

#endif
