// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_EDITOR_H
#define GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_EDITOR_H

#include <base/vmath.h>

#include <engine/console.h>

#include <game/client/component.h>
#include <game/client/ui.h>
#include <game/client/ui_anim.h>
#include <game/client/ui_scrollregion.h>

/**
 * Every element of hud.cpp that can be moved, resized or hidden.
 *
 * The enum is the persistence format, so entries are only ever appended. The
 * order is also the order of the editor list.
 */
enum class EFeXHudElement : int
{
	HEALTH_ARMOR_AMMO = 0,
	PLAYER_STATE,
	GAME_TIMER,
	SCORE_HUD,
	WARMUP,
	SPECTATOR_COUNT,
	DUMMY_ACTIONS,
	MOVEMENT_INFO,
	SPECTATOR_BAR,
	LOCAL_TIME,
	RECORD,
	DDRACE_EFFECTS,
	DEBUG_TEXT,
	VOTE,
	PAUSE,
	SUDDEN_DEATH,
	CHAT,
	NUM,
};

/** Saved placement of one element. Offsets are in HUD units (screen height = 300). */
struct SFeXHudElement
{
	const char *m_pName;
	float m_OffsetX = 0.0f;
	float m_OffsetY = 0.0f;
	/** Percent, 50 to 250. */
	int m_Scale = 100;
	bool m_Visible = true;
};

/**
 * FeX HUD editor.
 *
 * hud.cpp asks this component for each element's offset, scale and visibility,
 * and registers the rectangle it ended up drawing. While the editor is open
 * those real rectangles are outlined on top of the game: drag an element where
 * it is, use its corner handle to resize it. There is no scaled-down preview
 * anymore, so what is moved is exactly what will be drawn.
 *
 * The layout is stored in one `fex_hud_layout` string, so a reset is a single
 * assignment and old configs keep loading when an element is appended.
 */
class CHudEditor : public CComponent
{
public:
	CHudEditor();

	int Sizeof() const override { return sizeof(*this); }
	void OnInit() override;
	void OnConsoleInit() override;
	void OnUpdate() override;
	bool OnInput(const IInput::CEvent &Event) override;
	void OnReset() override;

	static const char *ElementName(EFeXHudElement Element);
	static int Count() { return (int)EFeXHudElement::NUM; }

	const SFeXHudElement &Get(EFeXHudElement Element) const { return m_aElements[(int)Element]; }
	bool Visible(EFeXHudElement Element) const { return m_aElements[(int)Element].m_Visible; }
	float Scale(EFeXHudElement Element) const { return m_aElements[(int)Element].m_Scale / 100.0f; }
	vec2 Offset(EFeXHudElement Element) const { return vec2(m_aElements[(int)Element].m_OffsetX, m_aElements[(int)Element].m_OffsetY); }

	/** Marks a new HUD frame; rectangles not refreshed this frame are stale. */
	void BeginFrame();
	/** Hud.cpp publishes the rectangle it drew, in HUD units, for the overlay. */
	void RegisterRect(EFeXHudElement Element, float x, float y, float w, float h);
	bool HasRect(EFeXHudElement Element) const { return m_aHasRect[(int)Element]; }
	CUIRect Rect(EFeXHudElement Element) const;
	/** Width of the HUD space the last rect was registered in. */
	float HudWidth() const { return m_HudWidth; }
	void SetHudWidth(float Width) { if(Width > 0.0f) m_HudWidth = Width; }

	bool IsPanelOpen() const { return m_PanelOpen; }
	/** Still drawing the close animation after the panel was dismissed. */
	bool IsPanelAnimating() const { return !m_PanelOpen && m_OpenAnim.Value() > 0.002f; }
	void OpenPanel();
	void ClosePanel();
	void TogglePanel();
	/** Drawn by CMenus after it updated the UI, like the 1v1 panel. */
	void RenderPanel(CUi *pUi);

	void ResetElement(EFeXHudElement Element);
	void ResetAll();

private:
	static void ConLayout(IConsole::IResult *pResult, void *pUserData);
	static void ConReset(IConsole::IResult *pResult, void *pUserData);
	static void ConEditor(IConsole::IResult *pResult, void *pUserData);

	void Load();
	void Save() const;
	/** Applies the grid snap, if it is on, to an offset. */
	float SnapValue(float Value) const;
	void Nudge(int ElementIndex, float dx, float dy);
	void CycleGrid();
	/** Outlines the live HUD elements and handles dragging them. */
	void DrawLiveOverlay(CUi *pUi, const CUIRect &Screen, const CUIRect &Panel, float Alpha);

	bool DoSmallButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active = false);
	void DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, int *pValue, int Min, int Max);

	SFeXHudElement m_aElements[(int)EFeXHudElement::NUM];
	CUIRect m_aRects[(int)EFeXHudElement::NUM];
	bool m_aHasRect[(int)EFeXHudElement::NUM] = {};
	int m_aRectFrame[(int)EFeXHudElement::NUM] = {};
	int m_Frame = 0;
	float m_HudWidth = 533.333f;

	bool m_PanelOpen = false;
	int m_Selected = 0;
	/** 0 = idle, 1 = moving a box, 2 = resizing it. */
	int m_DragMode = 0;
	vec2 m_DragStartMouse;
	float m_DragStartOffsetX = 0.0f;
	float m_DragStartOffsetY = 0.0f;
	int m_DragStartScale = 100;
	bool m_HoverAny = false;

	CSpring m_aHover[(int)EFeXHudElement::NUM];
	CSpring m_aSelect[(int)EFeXHudElement::NUM];
	CSpring m_aGrab[(int)EFeXHudElement::NUM];
	CSpring m_OpenAnim;
	CSpring m_GridPulse;

	CScrollRegion m_ListScroll;

	CButtonContainer m_CloseButton;
	CButtonContainer m_aSelectButtons[(int)EFeXHudElement::NUM];
	CButtonContainer m_aVisibleButtons[(int)EFeXHudElement::NUM];
	CButtonContainer m_aScaleMinus[(int)EFeXHudElement::NUM];
	CButtonContainer m_aScalePlus[(int)EFeXHudElement::NUM];
	CButtonContainer m_SnapButton;
	CButtonContainer m_GridButton;
	CButtonContainer m_ResetButton;
	CButtonContainer m_ResetAllButton;
};

#endif
