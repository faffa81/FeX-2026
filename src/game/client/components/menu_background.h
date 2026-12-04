#ifndef GAME_CLIENT_COMPONENTS_MENU_BACKGROUND_H
#define GAME_CLIENT_COMPONENTS_MENU_BACKGROUND_H

#include <game/client/components/background.h>
#include <game/client/components/camera.h>

#include <array>
#include <chrono>
#include <string>
#include <vector>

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
	std::vector<vec2> m_vCheckpoints;
	int m_CurrentPosition;
	int m_ScenePosition = POS_START;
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
	int m_PreviewScene = -1;
	float m_PreviewFade = 0.0f;
	bool m_WasSceneMode = false;
	ColorRGBA m_PreviewTint = ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f);

	bool m_IsInit;
	bool m_Loading;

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

	class CCamera *GetCurCamera() override;

	void ChangePosition(int PositionNumber);

	/**
	 * Eases the menu scene to a checkpoint that represents the given server.
	 * The map itself stays the menu map; the scene, zoom and colour grade are
	 * what transition. Returns silently when `ui_menu_preview` is disabled.
	 *
	 * @param SceneIndex Stable index derived from the server, wrapped to the
	 *        checkpoints of the current menu map.
	 * @param pKey Server map name, used for the deterministic colour grade.
	 */
	void PreviewScene(int SceneIndex, const char *pKey);

	/** Returns the scene to the position of the current menu page. */
	void EndPreview();
	bool IsPreviewing() const { return m_PreviewScene >= 0; }

	std::vector<CTheme> &GetThemes();
};

std::array<vec2, CMenuBackground::NUM_POS> GenerateMenuBackgroundPositions();

#endif
