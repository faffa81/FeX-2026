#include "menu_background.h"

#include <base/dbg.h>
#include <base/log.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/graphics.h>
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
#include <game/layers.h>
#include <game/localization.h>
#include <game/mapitems.h>

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace std::chrono_literals;

static void RenderMenuBackgroundDim(IGraphics *pGraphics)
{
	const float Dim = std::clamp(g_Config.m_UiMenuBackgroundDim / 100.0f, 0.0f, 0.8f) * 0.48f;
	if(Dim <= 0.001f)
		return;
	const float W = pGraphics->ScreenAspect() * 600.0f;
	pGraphics->MapScreenToSize(W, 600.0f);
	pGraphics->TextureClear();
	pGraphics->QuadsBegin();
	pGraphics->SetColor(0.0f, 0.0f, 0.0f, Dim);
	IGraphics::CQuadItem Full(0.0f, 0.0f, W, 600.0f);
	pGraphics->QuadsDrawTL(&Full, 1);
	pGraphics->QuadsEnd();
}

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
	if(m_SuppressScene)
		return false;

	if(g_Config.m_UiMenuBackground != 0)
	{
		RenderCustomBackground();
		return true;
	}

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
	RenderMenuBackgroundDim(Graphics());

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
	const vec2 Drift = vec2(std::sin(Time * 0.13f), std::cos(Time * 0.11f)) * 26.0f;
	m_Camera.m_Center = m_SceneFocus + Drift;
	m_Camera.m_Zoom = m_SceneZoom;
	ClampSceneCamera();

	CMapLayers::OnRender();
	RenderMenuBackgroundDim(Graphics());

	if(g_Config.m_UiMenuTee)
		RenderSceneTee();

	// The UI draws with its own mapping, which the map renderer and the tee pass
	// both replace while they render.
	Graphics()->MapScreenToSize(Graphics()->ScreenAspect() * 600.0f, 600.0f);
}

void CMenuBackground::RenderCustomBackground()
{
	const float W = Graphics()->ScreenAspect() * 600.0f;
	const float H = 600.0f;

	ColorRGBA Top(0.035f, 0.10f, 0.13f, 1.0f);
	ColorRGBA Bottom(0.015f, 0.025f, 0.055f, 1.0f);
	ColorRGBA Glow(0.18f, 0.72f, 0.54f, 1.0f);
	if(g_Config.m_UiMenuBackground == 2)
	{
		Top = ColorRGBA(0.15f, 0.065f, 0.19f, 1.0f);
		Bottom = ColorRGBA(0.025f, 0.025f, 0.065f, 1.0f);
		Glow = ColorRGBA(0.74f, 0.34f, 0.90f, 1.0f);
	}
	else if(g_Config.m_UiMenuBackground == 3)
	{
		Top = ColorRGBA(0.035f, 0.15f, 0.12f, 1.0f);
		Bottom = ColorRGBA(0.012f, 0.035f, 0.035f, 1.0f);
		Glow = ColorRGBA(0.38f, 0.92f, 0.70f, 1.0f);
	}
	else if(g_Config.m_UiMenuBackground == 4)
	{
		const ColorRGBA Accent = color_cast<ColorRGBA>(ColorHSLA(g_Config.m_UiMenuBackgroundColor, true));
		Top = ColorRGBA(Accent.r * 0.20f, Accent.g * 0.20f, Accent.b * 0.20f, 1.0f);
		Bottom = ColorRGBA(0.012f, 0.018f, 0.045f, 1.0f);
		Glow = Accent.WithAlpha(1.0f);
	}

	Graphics()->MapScreenToSize(W, H);
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor4(Top, Top, Bottom, Bottom);
	{
		IGraphics::CFreeformItem Full(0.0f, 0.0f, W, 0.0f, 0.0f, H, W, H);
		Graphics()->QuadsDrawFreeform(&Full, 1);
	}
	Graphics()->QuadsEnd();

	const double Now = (double)time_get() / (double)time_freq();
	const bool Animate = g_Config.m_FexUiAnimations && g_Config.m_FexUiMotion == 2;
	const float Drift = Animate ? (float)Now : 0.0f;
	auto DrawGlow = [&](float X, float Y, float Radius, float Alpha) {
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		constexpr int Segments = 48;
		for(int Layer = 4; Layer >= 1; --Layer)
		{
			const float LayerRadius = Radius * (0.35f + 0.65f * (float)Layer / 4.0f);
			Graphics()->SetColor(Glow.WithAlpha(Alpha * (0.30f / (float)Layer)));
			for(int i = 0; i < Segments; ++i)
			{
				const float A0 = 2.0f * pi * (float)i / (float)Segments;
				const float A1 = 2.0f * pi * (float)(i + 1) / (float)Segments;
				IGraphics::CFreeformItem Fan(
					X, Y,
					X + std::cos(A0) * LayerRadius, Y + std::sin(A0) * LayerRadius,
					X + std::cos(A1) * LayerRadius, Y + std::sin(A1) * LayerRadius,
					X, Y);
				Graphics()->QuadsDrawFreeform(&Fan, 1);
			}
		}
		Graphics()->QuadsEnd();
	};

	DrawGlow(W * 0.72f + std::sin(Drift * 0.11f) * 42.0f, H * 0.27f + std::cos(Drift * 0.08f) * 24.0f, 240.0f, 0.48f);
	DrawGlow(W * 0.26f + std::cos(Drift * 0.09f) * 36.0f, H * 0.68f + std::sin(Drift * 0.07f) * 22.0f, 260.0f, 0.30f);

	// Soft edge vignette keeps the center luminous without drawing a hard frame.
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor4(ColorRGBA(0.0f, 0.0f, 0.0f, 0.34f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.34f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f));
	IGraphics::CFreeformItem TopVignette(0, 0, W, 0, 0, H * 0.32f, W, H * 0.32f);
	Graphics()->QuadsDrawFreeform(&TopVignette, 1);
	Graphics()->SetColor4(ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.0f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.38f), ColorRGBA(0.0f, 0.0f, 0.0f, 0.38f));
	IGraphics::CFreeformItem BottomVignette(0, H * 0.68f, W, H * 0.68f, 0, H, W, H);
	Graphics()->QuadsDrawFreeform(&BottomVignette, 1);
	Graphics()->QuadsEnd();

	const float Dim = std::clamp(g_Config.m_UiMenuBackgroundDim / 100.0f, 0.0f, 0.8f) * 0.48f;
	if(Dim > 0.001f)
	{
		Graphics()->TextureClear();
		Graphics()->QuadsBegin();
		Graphics()->SetColor(0.0f, 0.0f, 0.0f, Dim);
		IGraphics::CQuadItem Full(0.0f, 0.0f, W, H);
		Graphics()->QuadsDrawTL(&Full, 1);
		Graphics()->QuadsEnd();
	}

	if(g_Config.m_UiMenuTee)
	{
		const vec2 SavedFocus = m_SceneFocus;
		const vec2 SavedCenter = m_Camera.m_Center;
		const float SavedZoom = m_Camera.m_Zoom;
		m_SceneFocus = vec2(W * 0.5f, H * 0.72f);
		m_Camera.m_Center = m_SceneFocus;
		m_Camera.m_Zoom = 0.70f;
		RenderSceneTee();
		m_SceneFocus = SavedFocus;
		m_Camera.m_Center = SavedCenter;
		m_Camera.m_Zoom = SavedZoom;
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
