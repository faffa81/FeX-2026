#include "menu_background.h"

#include <base/dbg.h>
#include <base/log.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/graphics.h>
#include <engine/http.h>
#include <engine/map.h>
#include <engine/shared/config.h>
#include <engine/storage.h>

#include <game/client/animstate.h>
#include <game/client/components/camera.h>
#include <game/client/components/mapimages.h>
#include <game/client/components/maplayers.h>
#include <game/client/components/skins.h>
#include <game/client/gameclient.h>
#include <game/client/render.h>
#include <game/client/ui_toast.h>
#include <game/layers.h>
#include <game/localization.h>
#include <game/mapitems.h>

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;

std::array<vec2, CMenuBackground::NUM_POS> GenerateMenuBackgroundPositions()
{
	std::array<vec2, CMenuBackground::NUM_POS> Positions;

	Positions[CMenuBackground::POS_START] = vec2(500.0f, 500.0f);
	Positions[CMenuBackground::POS_BROWSER_INTERNET] = vec2(1000.0f, 1000.0f);
	Positions[CMenuBackground::POS_BROWSER_LAN] = vec2(1100.0f, 1000.0f);
	Positions[CMenuBackground::POS_DEMOS] = vec2(900.0f, 100.0f);
	Positions[CMenuBackground::POS_NEWS] = vec2(500.0f, 750.0f);
	Positions[CMenuBackground::POS_BROWSER_FAVORITES] = vec2(1250.0f, 500.0f);
	Positions[CMenuBackground::POS_SETTINGS_LANGUAGE] = vec2(500.0f, 1200.0f);
	Positions[CMenuBackground::POS_SETTINGS_GENERAL] = vec2(500.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_PLAYER] = vec2(600.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_TEE] = vec2(700.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_APPEARANCE] = vec2(200.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_CONTROLS] = vec2(800.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_GRAPHICS] = vec2(900.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_SOUND] = vec2(1000.0f, 1000.0f);
	Positions[CMenuBackground::POS_SETTINGS_DDNET] = vec2(1200.0f, 200.0f);
	Positions[CMenuBackground::POS_SETTINGS_ASSETS] = vec2(500.0f, 500.0f);
	Positions[CMenuBackground::POS_SETTINGS_CREDITS] = vec2(1100.0f, 1000.0f);
	for(int i = 0; i < CMenuBackground::POS_BROWSER_CUSTOM_NUM; ++i)
		Positions[CMenuBackground::POS_BROWSER_CUSTOM0 + i] = vec2(500.0f + (75.0f * (float)i), 650.0f - (75.0f * (float)i));
	for(int i = 0; i < CMenuBackground::POS_SETTINGS_RESERVED_NUM; ++i)
		Positions[CMenuBackground::POS_SETTINGS_RESERVED0 + i] = vec2(0, 0);
	for(int i = 0; i < CMenuBackground::POS_RESERVED_NUM; ++i)
		Positions[CMenuBackground::POS_RESERVED0 + i] = vec2(0, 0);

	return Positions;
}

CMenuBackground::CMenuBackground() :
	CBackground(ERenderType::RENDERTYPE_FULL_DESIGN, false)
{
	m_RotationCenter = vec2(0.0f, 0.0f);
	m_AnimationStartPos = vec2(0.0f, 0.0f);
	m_Camera.m_Center = vec2(0.0f, 0.0f);
	m_Camera.m_PrevCenter = vec2(0.0f, 0.0f); // unused in this class
	m_ChangedPosition = false;

	ResetPositions();

	m_CurrentPosition = -1;
	m_MoveTime = 0.0f;

	m_SceneFocus = m_aPositions[POS_START];
	m_SceneTarget = m_SceneFocus;

	m_IsInit = false;
	m_Loading = false;
	m_ServerMapState = EServerMapState::NONE;
	m_aServerMapName[0] = '\0';
}

void CMenuBackground::OnInterfacesInit(CGameClient *pClient)
{
	CComponentInterfaces::OnInterfacesInit(pClient);
	m_pImages->OnInterfacesInit(pClient);
	m_Camera.OnInterfacesInit(pClient);
}

void CMenuBackground::OnInit()
{
	m_pBackgroundMap = CreateMap();
	m_pMap = m_pBackgroundMap.get();

	m_IsInit = true;
	m_WasSceneMode = g_Config.m_UiMenuScene != 0;

	if(g_Config.m_ClMenuMap[0] != '\0')
		LoadMenuBackground();

	m_Camera.m_ZoomSet = false;
	m_Camera.m_ZoomSmoothingTarget = 0;
}

void CMenuBackground::ResetPositions()
{
	m_aPositions = GenerateMenuBackgroundPositions();
}

void CMenuBackground::LoadThemeIcon(CTheme &Theme)
{
	char aIconPath[IO_MAX_PATH_LENGTH];
	str_format(aIconPath, sizeof(aIconPath), "themes/%s.png", Theme.m_Name.empty() ? "none" : Theme.m_Name.c_str());
	Theme.m_IconTexture = Graphics()->LoadTexture(aIconPath, IStorage::TYPE_ALL);
	if(Theme.m_IconTexture.IsNullTexture())
	{
		log_error("menuthemes", "failed to load theme icon '%s'", aIconPath);
	}
	else
	{
		log_trace("menuthemes", "loaded theme icon '%s'", aIconPath);
	}
}

int CMenuBackground::ThemeScan(const char *pName, int IsDir, int DirType, void *pUser)
{
	CMenuBackground *pSelf = (CMenuBackground *)pUser;
	const char *pSuffix = str_endswith(pName, ".map");
	if(IsDir || !pSuffix)
		return 0;
	char aFullName[128];
	char aThemeName[128];
	str_truncate(aFullName, sizeof(aFullName), pName, pSuffix - pName);

	bool IsDay = false;
	bool IsNight = false;
	if((pSuffix = str_endswith(aFullName, "_day")))
	{
		str_truncate(aThemeName, sizeof(aThemeName), pName, pSuffix - aFullName);
		IsDay = true;
	}
	else if((pSuffix = str_endswith(aFullName, "_night")))
	{
		str_truncate(aThemeName, sizeof(aThemeName), pName, pSuffix - aFullName);
		IsNight = true;
	}
	else
		str_copy(aThemeName, aFullName);

	if(str_comp(aThemeName, "none") == 0 || str_comp(aThemeName, "auto") == 0 || str_comp(aThemeName, "rand") == 0) // "none", "auto" and "rand" reserved, disallowed for maps
		return 0;

	// try to edit an existing theme
	for(auto &Theme : pSelf->m_vThemes)
	{
		if(str_comp(Theme.m_Name.c_str(), aThemeName) == 0)
		{
			if(IsDay)
				Theme.m_HasDay = true;
			if(IsNight)
				Theme.m_HasNight = true;
			return 0;
		}
	}

	// make new theme
	log_trace("menuthemes", "added theme '%s' from 'themes/%s'", aThemeName, pName);
	pSelf->m_vThemes.emplace_back(aThemeName, IsDay, IsNight);
	pSelf->LoadThemeIcon(pSelf->m_vThemes.back());

	if(time_get_nanoseconds() - pSelf->m_ThemeScanStartTime > 500ms)
	{
		pSelf->GameClient()->m_Menus.RenderLoading(Localize("Loading menu themes"), "", 0);
	}
	return 0;
}

void CMenuBackground::LoadMenuBackground(bool HasDayHint, bool HasNightHint)
{
	if(!m_IsInit)
		return;

	// Replacing the menu map invalidates any active server preview. Keep the
	// selected map name/CRC so a caller that is about to restart the download can
	// still build its URL, but abort the old transfer and drop its feedback.
	if(m_pServerMapDownload)
	{
		m_pServerMapDownload->Abort();
		m_pServerMapDownload = nullptr;
	}
	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
	if(m_aServerMapTempFile[0] != '\0')
	{
		Storage()->RemoveFile(m_aServerMapTempFile, IStorage::TYPE_SAVE);
		m_aServerMapTempFile[0] = '\0';
	}
	m_ServerMapState = EServerMapState::NONE;

	if(m_Loaded && m_pMap == m_pBackgroundMap.get())
		m_pMap->Unload();

	m_Loaded = false;
	m_pMap = m_pBackgroundMap.get();
	m_pLayers = m_pBackgroundLayers;
	m_pImages = m_pBackgroundImages;

	ResetPositions();
	m_SceneFocus = m_aPositions[POS_START];
	m_SceneTarget = m_SceneFocus;
	m_SceneZoom = 0.7f;
	m_SceneZoomTarget = 0.7f;

	str_copy(m_aMapName, g_Config.m_ClMenuMap);

	if(g_Config.m_ClMenuMap[0] != '\0')
	{
		m_Loading = true;

		const char *pMenuMap = g_Config.m_ClMenuMap;
		if(str_comp(pMenuMap, "auto") == 0)
		{
			const ETimeSeason Season = time_season();
			switch(Season)
			{
			case ETimeSeason::SPRING:
			case ETimeSeason::EASTER:
				pMenuMap = "heavens";
				break;
			case ETimeSeason::SUMMER:
				pMenuMap = "jungle";
				break;
			case ETimeSeason::AUTUMN:
			case ETimeSeason::HALLOWEEN:
				pMenuMap = "autumn";
				break;
			case ETimeSeason::WINTER:
			case ETimeSeason::XMAS:
				pMenuMap = "winter";
				break;
			case ETimeSeason::NEWYEAR:
				pMenuMap = "newyear";
				break;
			default:
				dbg_assert_failed("Invalid season: %d", (int)Season);
			}
		}
		else if(str_comp(pMenuMap, "rand") == 0)
		{
			// make sure to load themes
			const std::vector<CTheme> &vThemesRef = GetThemes();
			if(vThemesRef.size() > PREDEFINED_THEMES_COUNT)
			{
				int RandomThemeIndex = rand() % (vThemesRef.size() - PREDEFINED_THEMES_COUNT);
				if(RandomThemeIndex + PREDEFINED_THEMES_COUNT < (int)vThemesRef.size())
					pMenuMap = vThemesRef[RandomThemeIndex + PREDEFINED_THEMES_COUNT].m_Name.c_str();
			}
		}

		char aBuf[128];

		const int HourOfTheDay = time_houroftheday();
		const bool IsDaytime = HourOfTheDay >= 6 && HourOfTheDay < 18;

		if(!m_Loaded && ((HasDayHint && IsDaytime) || (HasNightHint && !IsDaytime)))
		{
			str_format(aBuf, sizeof(aBuf), "themes/%s_%s.map", pMenuMap, IsDaytime ? "day" : "night");
			if(m_pMap->Load(pMenuMap, Storage(), aBuf, IStorage::TYPE_ALL))
			{
				m_Loaded = true;
			}
		}

		if(!m_Loaded)
		{
			str_format(aBuf, sizeof(aBuf), "themes/%s.map", pMenuMap);
			if(m_pMap->Load(pMenuMap, Storage(), aBuf, IStorage::TYPE_ALL))
			{
				m_Loaded = true;
			}
		}

		if(!m_Loaded && ((HasDayHint && !IsDaytime) || (HasNightHint && IsDaytime)))
		{
			str_format(aBuf, sizeof(aBuf), "themes/%s_%s.map", pMenuMap, IsDaytime ? "night" : "day");
			if(m_pMap->Load(pMenuMap, Storage(), aBuf, IStorage::TYPE_ALL))
			{
				m_Loaded = true;
			}
		}

		if(m_Loaded)
		{
			m_pLayers->Init(m_pMap, true, true);

			m_pImages->LoadBackground(m_pLayers, m_pMap);
			CMapLayers::OnMapLoad();

			// look for custom positions
			CMapItemLayerTilemap *pGameLayer = m_pLayers->GameLayer();
			if(pGameLayer != nullptr && pGameLayer->m_Data != 0)
			{
				const CTile *pTiles = static_cast<const CTile *>(m_pLayers->Map()->GetData(pGameLayer->m_Data));
				if(pTiles != nullptr)
				{
					for(int y = 0; y < pGameLayer->m_Height; ++y)
					{
						for(int x = 0; x < pGameLayer->m_Width; ++x)
						{
							unsigned char Index = pTiles[y * pGameLayer->m_Width + x].m_Index;
							if(Index >= TILE_TIME_CHECKPOINT_FIRST && Index <= TILE_TIME_CHECKPOINT_LAST)
							{
								const vec2 Checkpoint(x * 32.0f + 16.0f, y * 32.0f + 16.0f);
								int ArrayIndex = std::clamp<int>((Index - TILE_TIME_CHECKPOINT_FIRST), 0, NUM_POS - 1);
								m_aPositions[ArrayIndex] = Checkpoint;
							}

							x += pTiles[y * pGameLayer->m_Width + x].m_Skip;
						}
					}
				}
			}

			// Start the scene on the first checkpoint once the custom positions are known.
			m_CurrentPosition = -1;
			m_SceneFocus = m_aPositions[POS_START];
			m_SceneTarget = m_SceneFocus;
		}
		m_Loading = false;
	}
}

void CMenuBackground::OnMapLoad()
{
}

void CMenuBackground::OnRender()
{
}

bool CMenuBackground::Render()
{
	UpdateServerMapPreview();

	if(m_SuppressScene)
		return false;

	if(!m_Loaded)
		return false;

	// Seed the destination mode from the current camera, so toggling the scene
	// on or off eases from where the menu already is instead of snapping.
	const bool SceneMode = g_Config.m_UiMenuScene != 0;
	if(SceneMode != m_WasSceneMode)
	{
		const int Position = std::clamp(m_CurrentPosition, 0, NUM_POS - 1);
		if(SceneMode)
		{
			m_SceneFocus = m_Camera.m_Center;
			m_SceneTarget = m_aPositions[Position];
			m_SceneZoom = m_Camera.m_Zoom;
			m_SceneZoomTarget = 0.7f;
		}
		else
		{
			m_AnimationStartPos = m_Camera.m_Center;
			m_MoveTime = 0.0f;
			m_ChangedPosition = true;
		}
		m_WasSceneMode = SceneMode;
	}

	if(SceneMode)
	{
		RenderScene();
		return true;
	}

	m_Camera.m_Zoom = 0.7f;

	float DistToCenter = distance(m_Camera.m_Center, m_RotationCenter);
	if(!m_ChangedPosition && absolute(DistToCenter - (float)g_Config.m_ClRotationRadius) <= 0.5f)
	{
		// Derive the orbit direction from where the camera actually is. The
		// animation direction points the other way, so reusing it here made the
		// first orbit frame jump across the rotation center.
		m_CurrentDirection = DistToCenter > 0.5f ? normalize(m_Camera.m_Center - m_RotationCenter) : vec2(1.0f, 0.0f);

		// do little rotation
		float RotPerTick = 360.0f / (float)g_Config.m_ClRotationSpeed * std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f);
		m_CurrentDirection = rotate(m_CurrentDirection, RotPerTick);
		m_Camera.m_Center = m_RotationCenter + m_CurrentDirection * (float)g_Config.m_ClRotationRadius;
	}
	else
	{
		// positions for the animation
		vec2 DirToCenter;
		if(DistToCenter > 0.5f)
			DirToCenter = normalize(m_AnimationStartPos - m_RotationCenter);
		else
			DirToCenter = vec2(1, 0);
		vec2 TargetPos = m_RotationCenter + DirToCenter * (float)g_Config.m_ClRotationRadius;
		float Distance = distance(m_AnimationStartPos, TargetPos);
		if(Distance > 0.001f)
			m_CurrentDirection = normalize(m_AnimationStartPos - TargetPos);
		else
			m_CurrentDirection = vec2(1.0f, 0.0f);

		// move time
		m_MoveTime += std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f) * g_Config.m_ClCameraSpeed / 10.0f;
		float XVal = 1 - m_MoveTime;
		XVal = std::pow(XVal, 7.0f);

		m_Camera.m_Center = TargetPos + m_CurrentDirection * (XVal * Distance);

		m_ChangedPosition = false;
	}

	CMapLayers::OnRender();

	return true;
}

void CMenuBackground::RenderScene()
{
	// Exponential smoothing keeps the camera frame rate independent: a page or
	// server change eases in instead of snapping, and the same code drives the
	// zoom so the preview can move closer to the tee.
	const float Dt = std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f);
	const float Ease = 1.0f - std::exp(-Dt * 3.2f);
	m_SceneFocus += (m_SceneTarget - m_SceneFocus) * Ease;
	m_SceneZoom += (m_SceneZoomTarget - m_SceneZoom) * Ease;

	const float Time = (float)((double)time_get() / (double)time_freq());
	const float DriftScale = m_ServerMapState == EServerMapState::ACTIVE ? 0.4f : 1.0f;
	const vec2 Drift = vec2(std::sin(Time * 0.13f), std::cos(Time * 0.11f)) * 26.0f * DriftScale;
	m_Camera.m_Center = m_SceneFocus + Drift;
	m_Camera.m_Zoom = m_SceneZoom;
	ClampSceneCamera();

	CMapLayers::OnRender();

	if(g_Config.m_UiMenuTee)
		RenderSceneTee();

	// The UI draws with its own mapping, which the map renderer and the tee pass
	// both replace while they render.
	Graphics()->MapScreenToSize(Graphics()->ScreenAspect() * 600.0f, 600.0f);

	// A short dim after a real map swap hides the unavoidable moment where the
	// camera is still standing in the old map.
	if(m_MapSwapFade > 0.001f)
	{
		const float Alpha = m_MapSwapFade * 0.42f;
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(0.0f, 0.0f, 0.0f, Alpha);
		IGraphics::CQuadItem Fade(0.0f, 0.0f, Graphics()->ScreenAspect() * 600.0f, 600.0f);
		Graphics()->QuadsDrawTL(&Fade, 1);
		Graphics()->QuadsEnd();
		m_MapSwapFade = std::max(0.0f, m_MapSwapFade - std::clamp(Client()->RenderFrameTime(), 0.0f, 0.1f) * 2.4f);
	}

}

void CMenuBackground::ClampSceneCamera()
{
	if(m_pLayers == nullptr)
		return;

	const CMapItemLayerTilemap *pGameLayer = m_pLayers->GameLayer();
	if(pGameLayer == nullptr || pGameLayer->m_Width <= 0 || pGameLayer->m_Height <= 0)
		return;

	const vec2 MapSize(pGameLayer->m_Width * 32.0f, pGameLayer->m_Height * 32.0f);
	const float Zoom = std::max(m_Camera.m_Zoom, 0.05f);
	const float HalfWidth = Graphics()->ScreenAspect() * 300.0f / Zoom;
	const float HalfHeight = 300.0f / Zoom;

	if(MapSize.x <= HalfWidth * 2.0f)
		m_Camera.m_Center.x = MapSize.x * 0.5f;
	else
		m_Camera.m_Center.x = std::clamp(m_Camera.m_Center.x, HalfWidth, MapSize.x - HalfWidth);

	if(MapSize.y <= HalfHeight * 2.0f)
		m_Camera.m_Center.y = MapSize.y * 0.5f;
	else
		m_Camera.m_Center.y = std::clamp(m_Camera.m_Center.y, HalfHeight, MapSize.y - HalfHeight);
}

void CMenuBackground::RenderSceneTee()
{
	const CSkin *pSkin = GameClient()->m_Skins.Find(g_Config.m_ClPlayerSkin);
	if(pSkin == nullptr)
		return;

	CTeeRenderInfo TeeInfo;
	TeeInfo.Apply(pSkin);
	TeeInfo.ApplyColors(g_Config.m_ClPlayerUseCustomColor, g_Config.m_ClPlayerColorBody, g_Config.m_ClPlayerColorFeet);
	TeeInfo.m_Size = 64.0f;

	// Checkpoints are tile centers. A tee is 64 units tall, so standing it a
	// little below the marker puts its feet on the tile instead of hovering.
	const vec2 TeePos = m_SceneFocus + vec2(0.0f, 18.0f);

	Graphics()->MapScreenToInterface(m_Camera.m_Center.x, m_Camera.m_Center.y, m_Camera.m_Zoom);

	{
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(0.0f, 0.0f, 0.0f, 0.22f);
		IGraphics::CQuadItem Shadow(TeePos.x - 22.0f, TeePos.y + 6.0f, 44.0f, 10.0f);
		Graphics()->QuadsDrawTL(&Shadow, 1);
		Graphics()->QuadsEnd();
	}

	const float Time = (float)((double)time_get() / (double)time_freq());
	const vec2 Direction(std::sin(Time * 0.32f) >= 0.0f ? 1.0f : -1.0f, 0.0f);
	RenderTools()->RenderTee(CAnimState::GetIdle(), &TeeInfo, EMOTE_NORMAL, Direction, TeePos);

	// Restore the interface mapping so the caller can keep drawing UI pixels.
	Graphics()->MapScreenToSize(Graphics()->ScreenAspect() * 600.0f, 600.0f);
}

CCamera *CMenuBackground::GetCurCamera()
{
	return &m_Camera;
}

void CMenuBackground::ChangePosition(int PositionNumber)
{
	const int Target = PositionNumber >= POS_START && PositionNumber < NUM_POS ? PositionNumber : POS_START;

	// A real server map belongs to the dashboard. Leaving it restores the themed
	// menu map; settings pages explicitly hide the scene but keep their own shell.
	if(Target != POS_START && m_ServerMapState != EServerMapState::NONE)
		ClearServerMap();

	if(m_ServerMapState == EServerMapState::ACTIVE)
	{
		m_CurrentPosition = Target;
		m_RotationCenter = m_aPositions[m_CurrentPosition];
		return;
	}

	if(Target != m_CurrentPosition)
	{
		m_CurrentPosition = Target;
		m_ChangedPosition = true;
		m_AnimationStartPos = m_Camera.m_Center;
		m_MoveTime = 0.0f;
	}
	// Pages call this every frame, so the rotation center is refreshed without
	// restarting the classic camera animation. Restarting it every frame was why
	// ui_menu_scene=0 never reached its orbit.
	m_RotationCenter = m_aPositions[m_CurrentPosition];

	m_SceneTarget = m_aPositions[m_CurrentPosition];
	m_SceneZoomTarget = 0.7f;
}

namespace
{
	void SanitizeServerMapName(const char *pMap, char *pOut, int OutSize)
	{
		str_copy(pOut, pMap != nullptr ? pMap : "", OutSize);
		char *pSuffix = const_cast<char *>(str_endswith(pOut, ".map"));
		if(pSuffix != nullptr)
			*pSuffix = '\0';
		if(!str_valid_filename(pOut))
		{
			// Server browser strings are untrusted. Keep valid names byte-for-byte
			// so the mirror filename matches; only repair names that cannot be a
			// file on disk.
			str_sanitize_filename(pOut);
			for(char *p = pOut; *p != '\0'; ++p)
			{
				if(*p == '/' || *p == '\\' || *p == ':')
					*p = '_';
			}
		}
		if(pOut[0] == '\0')
			str_copy(pOut, "preview", OutSize);
	}
} // namespace

void CMenuBackground::RequestServerMap(const char *pMap, int Crc, int Size)
{
	if(!g_Config.m_UiMenuPreview || !g_Config.m_UiMenuScene || pMap == nullptr || pMap[0] == '\0')
	{
		ClearServerMap();
		return;
	}

	if(str_comp(m_aServerMapName, pMap) == 0 && m_ServerMapCrc == Crc)
	{
		// Pending, downloading and active requests are already the selection.
		// A failed request needs the explicit retry affordance instead of a
		// per-frame download loop. NONE means the menu map was reloaded underneath
		// an active preview, so fall through and start the selected map again.
		if(m_ServerMapState != EServerMapState::NONE)
			return;
	}

	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
	if(m_pServerMapDownload)
	{
		m_pServerMapDownload->Abort();
		m_pServerMapDownload = nullptr;
	}
	if(m_aServerMapTempFile[0] != '\0')
		Storage()->RemoveFile(m_aServerMapTempFile, IStorage::TYPE_SAVE);

	str_copy(m_aServerMapName, pMap, sizeof(m_aServerMapName));
	m_ServerMapCrc = Crc;
	m_ServerMapSize = Size;
	m_ServerMapRequestedAt = time_get();
	m_ServerMapState = EServerMapState::PENDING;
	m_aServerMapFile[0] = '\0';
	m_aServerMapTempFile[0] = '\0';
	m_ServerMapToast = -1;
}

void CMenuBackground::RetryServerMap()
{
	if(m_ServerMapState != EServerMapState::FAILED)
		return;
	m_ServerMapState = EServerMapState::NONE;
	m_aServerMapName[0] = '\0';
	m_ServerMapCrc = 0;
	m_ServerMapSize = 0;
}

void CMenuBackground::ClearServerMap()
{
	if(m_ServerMapState == EServerMapState::NONE)
		return;

	const bool WasActive = m_ServerMapState == EServerMapState::ACTIVE;
	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
	if(m_pServerMapDownload)
	{
		m_pServerMapDownload->Abort();
		m_pServerMapDownload = nullptr;
	}
	if(m_aServerMapTempFile[0] != '\0')
		Storage()->RemoveFile(m_aServerMapTempFile, IStorage::TYPE_SAVE);

	m_ServerMapState = EServerMapState::NONE;
	m_aServerMapName[0] = '\0';
	m_ServerMapCrc = 0;
	m_ServerMapSize = 0;
	m_ServerMapToast = -1;

	if(WasActive)
		RestoreMenuMap();
}

void CMenuBackground::RestoreMenuMap()
{
	if(m_pMap != nullptr && m_pMap->IsLoaded())
		m_pMap->Unload();
	m_Loaded = false;
	m_ShowLoadProgress = true;
	m_ServerMapState = EServerMapState::NONE;
	m_MapSwapFade = 1.0f;
	LoadMenuBackground();
}

void CMenuBackground::UpdateServerMapPreview()
{
	if(m_ServerMapState == EServerMapState::PENDING)
	{
		const double Elapsed = (double)(time_get() - m_ServerMapRequestedAt) / (double)time_freq();
		if(Elapsed < 0.35)
			return;
		if(TryLoadServerMap())
			return;
		StartServerMapDownload();
	}
	else if(m_ServerMapState == EServerMapState::DOWNLOADING && m_pServerMapDownload)
	{
		if(!m_pServerMapDownload->Done())
		{
			if(m_ServerMapToast >= 0 && m_pServerMapDownload->Size() > 0.0)
			{
				const float Progress = (float)(m_pServerMapDownload->Current() / m_pServerMapDownload->Size());
				GameClient()->m_Menus.Toasts().SetProgress(m_ServerMapToast, Progress);
				char aBody[256];
				str_format(aBody, sizeof(aBody), "%s  ·  %d%%", m_aServerMapName, (int)(Progress * 100.0f));
				GameClient()->m_Menus.Toasts().SetBody(m_ServerMapToast, aBody);
			}
			return;
		}

		if(m_pServerMapDownload->State() == EHttpState::DONE)
			FinishServerMapDownload();
		else
			FailServerMap(Localize("Download failed"));
	}
}

bool CMenuBackground::TryLoadServerMap()
{
	char aSafe[MAX_MAP_LENGTH];
	SanitizeServerMapName(m_aServerMapName, aSafe, sizeof(aSafe));

	char aCandidate[IO_MAX_PATH_LENGTH];
	auto TryPath = [&](const char *pPath, int StorageType) {
		if(pPath == nullptr || pPath[0] == '\0' || !Storage()->FileExists(pPath, StorageType))
			return false;
		str_copy(m_aServerMapFile, pPath, sizeof(m_aServerMapFile));
		// A bad local candidate falls through to the next one, and finally to the
		// mirror. The failure is only terminal once the download path is exhausted.
		return LoadServerMapFile(pPath);
	};

	str_format(aCandidate, sizeof(aCandidate), "maps/%s.map", aSafe);
	if(TryPath(aCandidate, IStorage::TYPE_ALL))
		return true;

	char aFound[IO_MAX_PATH_LENGTH];
	char aSearch[IO_MAX_PATH_LENGTH];
	str_format(aSearch, sizeof(aSearch), "%s.map", aSafe);
	if(Storage()->FindFile(aSearch, "maps", IStorage::TYPE_ALL, aFound, sizeof(aFound)) &&
		str_comp(aFound, aCandidate) != 0 && TryPath(aFound, IStorage::TYPE_ALL))
		return true;

	str_format(aCandidate, sizeof(aCandidate), "downloadedmaps/%s_%08x.map", aSafe, m_ServerMapCrc);
	if(TryPath(aCandidate, IStorage::TYPE_SAVE))
		return true;

	str_format(aCandidate, sizeof(aCandidate), "downloadedmaps/%s.map", aSafe);
	if(TryPath(aCandidate, IStorage::TYPE_SAVE))
		return true;

	return false;
}

bool CMenuBackground::LoadServerMapFile(const char *pFile)
{
	if(pFile == nullptr || pFile[0] == '\0')
		return false;

	// Changing maps must not ease the camera across the old map's coordinates,
	// which could cross thousands of units of void. Same-map previews keep their
	// current focus so moving between two servers on one map still glides.
	const bool SameMap = m_pMap != nullptr && m_pMap->IsLoaded() && str_comp(m_pMap->BaseName(), m_aServerMapName) == 0;

	if(m_pMap != nullptr && m_pMap->IsLoaded())
		m_pMap->Unload();
	m_Loaded = false;

	if(!m_pMap->Load(m_aServerMapName, Storage(), pFile, IStorage::TYPE_ALL))
	{
		m_Loaded = false;
		m_ShowLoadProgress = true;
		return false;
	}

	// Server info carries a CRC. A cache entry from another map version must not
	// silently replace the preview, or players would plan a route on the wrong map.
	// Keep looking at the other local candidates and the mirror instead of treating
	// an outdated cache file as terminal.
	if(m_ServerMapCrc != 0 && (int)m_pMap->Crc() != m_ServerMapCrc)
	{
		m_pMap->Unload();
		m_Loaded = false;
		m_ShowLoadProgress = true;
		return false;
	}

	m_pLayers->Init(m_pMap, true, true);
	m_pImages->LoadBackground(m_pLayers, m_pMap);
	m_ShowLoadProgress = false;
	CMapLayers::OnMapLoad();
	m_ShowLoadProgress = true;

	m_Loaded = true;
	m_MapSwapFade = 1.0f;

	m_SceneTarget = vec2(500.0f, 500.0f);
	const CMapItemLayerTilemap *pGameLayer = m_pLayers->GameLayer();
	if(pGameLayer != nullptr && pGameLayer->m_Data != 0 && pGameLayer->m_Width > 0 && pGameLayer->m_Height > 0)
	{
		const CTile *pTiles = static_cast<const CTile *>(m_pMap->GetData(pGameLayer->m_Data));
		if(pTiles != nullptr)
		{
			bool FoundNormal = false;
			vec2 NormalSpawn(0.0f, 0.0f);
			vec2 FirstSpawn(0.0f, 0.0f);
			bool FoundAny = false;
			for(int y = 0; y < pGameLayer->m_Height && !FoundNormal; ++y)
			{
				for(int x = 0; x < pGameLayer->m_Width; ++x)
				{
					const unsigned char Index = pTiles[y * pGameLayer->m_Width + x].m_Index;
					if(Index == ENTITY_OFFSET + ENTITY_SPAWN || Index == ENTITY_OFFSET + ENTITY_SPAWN_RED || Index == ENTITY_OFFSET + ENTITY_SPAWN_BLUE)
					{
						const vec2 Spawn(x * 32.0f + 16.0f, y * 32.0f + 16.0f);
						if(!FoundAny)
						{
							FirstSpawn = Spawn;
							FoundAny = true;
						}
						if(Index == ENTITY_OFFSET + ENTITY_SPAWN)
						{
							NormalSpawn = Spawn;
							FoundNormal = true;
							break;
						}
					}
				}
			}
			if(FoundNormal)
				m_SceneTarget = NormalSpawn;
			else if(FoundAny)
				m_SceneTarget = FirstSpawn;
			else
				m_SceneTarget = vec2(pGameLayer->m_Width * 16.0f, pGameLayer->m_Height * 16.0f);
		}
	}

	if(!SameMap)
	{
		m_SceneFocus = m_SceneTarget;
		m_SceneZoom = 0.70f;
	}
	m_SceneZoomTarget = 0.86f;
	m_ServerMapState = EServerMapState::ACTIVE;
	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
	return true;
}

void CMenuBackground::StartServerMapDownload()
{
	char aSafe[MAX_MAP_LENGTH];
	SanitizeServerMapName(m_aServerMapName, aSafe, sizeof(aSafe));

	// A failed local candidate may have left the menu map unloaded. Restore the
	// normal scene before the mirror delay so the dashboard never goes blank.
	if(!m_Loaded)
		RestoreMenuMap();

	str_format(m_aServerMapFile, sizeof(m_aServerMapFile), "downloadedmaps/%s_%08x.map", aSafe, m_ServerMapCrc);
	str_format(m_aServerMapTempFile, sizeof(m_aServerMapTempFile), "%s.part", m_aServerMapFile);

	if(Storage()->FileExists(m_aServerMapFile, IStorage::TYPE_SAVE))
	{
		if(LoadServerMapFile(m_aServerMapFile))
			return;
	}

	// The cached copy was unusable, so `LoadServerMapFile` unloaded the scene
	// again. Restore the menu map for the network wait and rebuild the temp path
	// that the restore cleanup just removed.
	if(!m_Loaded)
	{
		RestoreMenuMap();
		str_format(m_aServerMapTempFile, sizeof(m_aServerMapTempFile), "%s.part", m_aServerMapFile);
	}

	// The DDNet mirror stores downloaded maps under the same `<map>_<crc>.map`
	// name as the client cache. Requesting only the bare map name returns 404.
	char aRemoteName[MAX_MAP_LENGTH + 16];
	str_format(aRemoteName, sizeof(aRemoteName), "%s_%08x.map", aSafe, (unsigned)m_ServerMapCrc);
	char aEscaped[MAX_MAP_LENGTH * 2 + 32];
	EscapeUrl(aEscaped, sizeof(aEscaped), aRemoteName);
	char aUrl[512];
	str_format(aUrl, sizeof(aUrl), "%s/%s", g_Config.m_ClMapDownloadUrl, aEscaped);

	m_pServerMapDownload = HttpGetFile(aUrl, Storage(), m_aServerMapTempFile, IStorage::TYPE_SAVE);
	if(!m_pServerMapDownload)
	{
		FailServerMap(Localize("Could not start the map download"));
		return;
	}
	m_pServerMapDownload->MaxResponseSize(m_ServerMapSize > 0 ? m_ServerMapSize : 64 * 1024 * 1024);
	m_pServerMapDownload->Timeout(CTimeout{g_Config.m_ClMapDownloadConnectTimeoutMs, 0, g_Config.m_ClMapDownloadLowSpeedLimit, g_Config.m_ClMapDownloadLowSpeedTime});
	m_ServerMapState = EServerMapState::DOWNLOADING;
	m_ServerMapToast = GameClient()->m_Menus.Toasts().AddProgress(Localize("Downloading map"), m_aServerMapName);
	GameClient()->m_Menus.Toasts().SetProgress(m_ServerMapToast, 0.0f);
	Http()->Run(m_pServerMapDownload);
}

void CMenuBackground::FinishServerMapDownload()
{
	if(!m_pServerMapDownload || m_pServerMapDownload->State() != EHttpState::DONE)
	{
		FailServerMap(Localize("Download failed"));
		return;
	}

	if(Storage()->FileExists(m_aServerMapFile, IStorage::TYPE_SAVE))
		Storage()->RemoveFile(m_aServerMapFile, IStorage::TYPE_SAVE);
	if(!Storage()->RenameFile(m_aServerMapTempFile, m_aServerMapFile, IStorage::TYPE_SAVE))
	{
		FailServerMap(Localize("Could not save the downloaded map"));
		return;
	}

	m_pServerMapDownload = nullptr;
	if(!LoadServerMapFile(m_aServerMapFile))
	{
		FailServerMap(Localize("Could not load the downloaded server map"));
		return;
	}

	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
}

void CMenuBackground::FailServerMap(const char *pReason)
{
	// A new preview can fail while the previous server's map is still loaded.
	// Keep only a scene that actually belongs to the requested map, otherwise
	// restore the configured menu map so the caption never points at the wrong
	// server's world.
	const bool CurrentMapMatches = m_Loaded && m_pMap != nullptr && m_pMap->IsLoaded() &&
		str_comp(m_pMap->BaseName(), m_aServerMapName) == 0 &&
		(m_ServerMapCrc == 0 || (int)m_pMap->Crc() == m_ServerMapCrc);
	if(!CurrentMapMatches)
		RestoreMenuMap();
	if(m_pServerMapDownload)
	{
		m_pServerMapDownload->Abort();
		m_pServerMapDownload = nullptr;
	}
	if(m_aServerMapTempFile[0] != '\0')
		Storage()->RemoveFile(m_aServerMapTempFile, IStorage::TYPE_SAVE);

	if(m_ServerMapToast >= 0)
	{
		GameClient()->m_Menus.Toasts().Remove(m_ServerMapToast);
		m_ServerMapToast = -1;
	}
	m_ServerMapState = EServerMapState::FAILED;
	GameClient()->m_Menus.Toasts().Add(Localize("Map preview failed"), pReason,
		CUiToast::EKind::ERROR, 5.5);
}

std::vector<CTheme> &CMenuBackground::GetThemes()
{
	if(m_vThemes.empty()) // not loaded yet
	{
		// when adding more here, make sure to change the value of PREDEFINED_THEMES_COUNT too
		m_vThemes.emplace_back("", true, true); // no theme
		LoadThemeIcon(m_vThemes.back());

		m_vThemes.emplace_back("auto", true, true); // auto theme
		LoadThemeIcon(m_vThemes.back());

		m_vThemes.emplace_back("rand", true, true); // random theme
		LoadThemeIcon(m_vThemes.back());

		m_ThemeScanStartTime = time_get_nanoseconds();
		Storage()->ListDirectory(IStorage::TYPE_ALL, "themes", ThemeScan, this);

		std::sort(m_vThemes.begin() + PREDEFINED_THEMES_COUNT, m_vThemes.end());
	}
	return m_vThemes;
}
