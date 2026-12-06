// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_EDITOR_H
#define GAME_CLIENT_COMPONENTS_FEX_HUD_HUD_EDITOR_H

#include <base/color.h>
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
	/** TClient additions, appended so existing layouts keep their indices. */
	STATUS_BAR,
	FROZEN_HUD,
	NUM,
};

/** Background surface of one HUD element. */
enum
{
	FEX_HUD_BG_NONE = 0,
	FEX_HUD_BG_LIQUID,
	FEX_HUD_BG_FROSTED,
	FEX_HUD_BG_SOLID,
};

/**
 * Saved placement and look of one element.
 *
 * Offsets are in HUD units (screen height = 300). The colours are packed HSLA
 * with alpha, the same format `MACRO_CONFIG_COL` saves, so the editor can hand
 * them straight to a picker or a swatch.
 */
struct SFeXHudElement
{
	const char *m_pName = "";
	float m_OffsetX = 0.0f;
	float m_OffsetY = 0.0f;
	/** Percent, 50 to 250. */
	int m_Scale = 100;
	bool m_Visible = true;

	int m_Background = FEX_HUD_BG_LIQUID;
	unsigned m_BackgroundColor = 0x73000000;
	unsigned m_TextColor = 0xFFFFFFFF;
	int m_Padding = 2;
	int m_Rounding = 5;
	int m_Opacity = 100;

	/** Element this one rides along with when it moves, -1 for none. */
	int m_AnchorTo = -1;
	/** Element this one is visually joined to, -1 for none. */
	int m_LinkTo = -1;
};

/**
 * FeX HUD editor.
 *
 * hud.cpp asks this component for each element's offset, scale and visibility,
 * registers the rectangle it ended up drawing, and asks the editor to paint the
 * configured background before the element itself is drawn. While the panel is
 * open those real rectangles are outlined on top of the game.
 *
 * Backgrounds, anchors and links live in their own config strings so the
 * original layout string keeps loading in older builds and a reset stays one
 * assignment per concern.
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
	SFeXHudElement &GetMutable(EFeXHudElement Element) { return m_aElements[(int)Element]; }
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

	/**
	 * Paints every configured HUD background from the rectangles registered on
	 * the previous frame. Called at the top of CHud::OnRender, before the game
	 * draws the elements themselves.
	 */
	void RenderBackgrounds();
	/** Text colour of an element, for hud.cpp call sites that want to honour it. */
	ColorRGBA TextColor(EFeXHudElement Element) const;
	void ApplyTextColor(EFeXHudElement Element) const;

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
	void SaveStyle() const;
	void SaveLinks() const;
	/** Applies the grid snap, if it is on, to an offset. */
	float SnapValue(float Value) const;
	void Nudge(int ElementIndex, float dx, float dy);
	void CycleGrid();
	/** Outlines the live HUD elements and handles dragging them. */
	void DrawLiveOverlay(CUi *pUi, const CUIRect &Screen, const CUIRect &Panel, float Alpha);
	/** The disc of grid behind the pointer, uncovered on open. */
	void DrawGrid(CUi *pUi, const CUIRect &Screen, float Alpha);
	/** Right-click card with the element's look and placement actions. */
	void DrawContextOverlay(CUi *pUi, const CUIRect &Screen, float Alpha);
	/** A short pulsing ring that names an element and points at it. */
	void DrawLocator(CUi *pUi, const CUIRect &Screen, float Alpha);
	void Locate(int Index);

	bool AnchorWouldCycle(int Child, int Parent) const;
	bool IsAnchoredTo(int Child, int Parent) const;
	void MoveAnchored(int Parent, float DeltaX, float DeltaY);
	void LinkOpposite(int Index, int *pOther, bool *pVertical) const;
	/** A rectangle is usable on the frame it was published and the one after. */
	bool IsFresh(int Index) const { return m_aHasRect[Index] && m_Frame - m_aRectFrame[Index] <= 1; }

	float RockAngle(int Index) const;
	bool DoSmallButton(CUi *pUi, const void *pId, const CUIRect &Rect, const char *pIcon, const char *pText, bool Active = false);
	void DoStepper(CUi *pUi, const void *pMinusId, const void *pPlusId, const CUIRect &Rect, const char *pLabel, int *pValue, int Min, int Max, int Step = 5);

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
	float m_DragStartWidth = 0.0f;
	vec2 m_DragLastMouse;
	bool m_HoverAny = false;

	/** 0 = none, 1 = pick an anchor target, 2 = pick a link target. */
	int m_PickMode = 0;
	int m_PickSource = -1;

	bool m_ContextOpen = false;
	int m_ContextElement = -1;
	vec2 m_ContextPos;

	int m_LocateElement = -1;
	float m_LocateStart = 0.0f;

	CSpring m_aHover[(int)EFeXHudElement::NUM];
	CSpring m_aSelect[(int)EFeXHudElement::NUM];
	CSpring m_aGrab[(int)EFeXHudElement::NUM];
	CSpring m_aRock[(int)EFeXHudElement::NUM];
	CSpring m_OpenAnim;
	CSpring m_GridPulse;
	CSpring m_GridReveal;
	CSpring m_ContextAnim;
	CSpring m_LocateAnim;

	CScrollRegion m_ListScroll;

	CButtonContainer m_CloseButton;
	CButtonContainer m_aSelectButtons[(int)EFeXHudElement::NUM];
	CButtonContainer m_aVisibleButtons[(int)EFeXHudElement::NUM];
	CButtonContainer m_aScaleMinus[(int)EFeXHudElement::NUM];
	CButtonContainer m_aScalePlus[(int)EFeXHudElement::NUM];
	CButtonContainer m_aBackgroundButtons[4];
	CButtonContainer m_aBackgroundSwatches[8];
	CButtonContainer m_aTextSwatches[8];
	CButtonContainer m_OpacityMinus;
	CButtonContainer m_OpacityPlus;
	CButtonContainer m_RoundingMinus;
	CButtonContainer m_RoundingPlus;
	CButtonContainer m_PaddingMinus;
	CButtonContainer m_PaddingPlus;
	CButtonContainer m_AnchorButton;
	CButtonContainer m_LinkButton;
	CButtonContainer m_SnapButton;
	CButtonContainer m_GridButton;
	CButtonContainer m_ResetButton;
	CButtonContainer m_ResetAllButton;
	CButtonContainer m_ContextLocate;
	CButtonContainer m_ContextHide;
	CButtonContainer m_ContextAnchor;
	CButtonContainer m_ContextLink;
	CButtonContainer m_ContextUnlink;
	CButtonContainer m_ContextReset;
	CButtonContainer m_ContextClose;
};

#endif
