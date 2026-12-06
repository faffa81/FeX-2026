// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#ifndef GAME_CLIENT_COMPONENTS_FEX_QUICKACTIONS_H
#define GAME_CLIENT_COMPONENTS_FEX_QUICKACTIONS_H

#include <base/color.h>
#include <base/str.h>
#include <base/vmath.h>

#include <engine/console.h>

#include <game/client/component.h>
#include <game/client/ui.h>

#include <string>
#include <vector>

class IConfigManager;

/**
 * Quick Actions: named sequences of client console lines.
 *
 * Actions are authored with the `quickaction_begin` ... `quickaction_end`
 * console statements, which the TClient config save callback also emits, so the
 * settings file is the single source of persistence. Every line still runs
 * through IConsole::ExecuteLine.
 */
class CQuickActions : public CComponent
{
public:
	enum
	{
		MAX_ACTIONS = 64,
		MAX_STEPS = 32,
		MAX_LABEL = 64,
		MAX_STEP = 1024,
		MAX_TOGGLES = 32,
	};

	enum
	{
		WHEN_INGAME = 1 << 0,
		WHEN_TEAM = 1 << 1,
		WHEN_SPEC_TEAM = 1 << 2,
		WHEN_SPECTATE = 1 << 3,
	};

	struct SStep
	{
		char m_aLine[MAX_STEP] = "";
		/** Only run when this named toggle is on. Empty means always. */
		char m_aToggle[MAX_LABEL] = "";
		/** Release the matching -command when the action is released. */
		bool m_Hold = false;
		int m_DelayMs = 0;
	};

	struct SAction
	{
		char m_aLabel[MAX_LABEL] = "";
		char m_aColor[16] = "00C8FF";
		char m_aIcon[32] = "";
		int m_When = 0;
		int m_MinPlayers = 0;
		char m_aToggle[MAX_LABEL] = "";
		bool m_Confirm = false;
		int m_Feedback = 1;
		int m_CooldownMs = 250;
		std::vector<SStep> m_vSteps;
		int64_t m_LastRun = 0;

		bool operator==(const SAction &Other) const { return str_comp(m_aLabel, Other.m_aLabel) == 0; }
	};

	struct SToggle
	{
		char m_aName[MAX_LABEL] = "";
		bool m_On = false;
	};

private:
	struct SPending
	{
		std::string m_Line;
		bool m_Hold = false;
		int64_t m_Due = 0;
	};

	std::vector<SAction> m_vActions;
	std::vector<SToggle> m_vToggles;
	std::vector<SPending> m_vPending;
	std::vector<std::string> m_vHeld;

	bool m_WheelActive = false;
	vec2 m_WheelMouse = vec2(0.0f, 0.0f);
	float m_WheelAnim = 0.0f;
	bool m_HotbarVisible = false;
	bool m_PaletteActive = false;
	int m_WheelPage = 0;
	int m_WheelSelected = -1;
	int m_ConfirmIndex = -1;
	int64_t m_ConfirmUntil = 0;
	char m_aPaletteSearch[64] = "";
	int m_PaletteSelected = 0;

	bool HasTextFocus() const;
	void Activate(int Index);
	void FillRect(const CUIRect &Rect, const ColorRGBA &Color);
	void RenderWheel();
	void RenderPalette();
	void RenderHotbar();
	std::vector<int> FilteredPalette() const;

	// Authoring state for the block form.
	bool m_Building = false;
	SAction m_BuildAction;

	static void ConBegin(IConsole::IResult *pResult, void *pUserData);
	static void ConColor(IConsole::IResult *pResult, void *pUserData);
	static void ConIcon(IConsole::IResult *pResult, void *pUserData);
	static void ConWhen(IConsole::IResult *pResult, void *pUserData);
	static void ConMinPlayers(IConsole::IResult *pResult, void *pUserData);
	static void ConToggle(IConsole::IResult *pResult, void *pUserData);
	static void ConConfirm(IConsole::IResult *pResult, void *pUserData);
	static void ConFeedback(IConsole::IResult *pResult, void *pUserData);
	static void ConCooldown(IConsole::IResult *pResult, void *pUserData);
	static void ConStep(IConsole::IResult *pResult, void *pUserData);
	static void ConStepHold(IConsole::IResult *pResult, void *pUserData);
	static void ConStepIf(IConsole::IResult *pResult, void *pUserData);
	static void ConStepDelay(IConsole::IResult *pResult, void *pUserData);
	static void ConEnd(IConsole::IResult *pResult, void *pUserData);
	static void ConOneLiner(IConsole::IResult *pResult, void *pUserData);
	static void ConState(IConsole::IResult *pResult, void *pUserData);

	static void ConList(IConsole::IResult *pResult, void *pUserData);
	static void ConRun(IConsole::IResult *pResult, void *pUserData);
	static void ConSimulate(IConsole::IResult *pResult, void *pUserData);
	static void ConExport(IConsole::IResult *pResult, void *pUserData);
	static void ConImportBindwheel(IConsole::IResult *pResult, void *pUserData);
	static void ConRemoveAll(IConsole::IResult *pResult, void *pUserData);
	static void ConRelease(IConsole::IResult *pResult, void *pUserData);

	static void ConfigSaveCallback(IConfigManager *pConfigManager, void *pUserData);

	int FindAction(const char *pLabel) const;
	int FindToggle(const char *pName) const;
	bool EnsureToggle(const char *pName);
	void AddError(const char *pMessage) const;

	/** Checks the condition clause, player count and cooldown. */
	bool CanRun(const SAction &Action) const;
	bool ExecuteStep(const std::string &Line, bool Hold, bool Simulate, std::string *pOut);
	void ReleaseHeld();

public:
	CQuickActions();
	int Sizeof() const override { return sizeof(*this); }

	void OnConsoleInit() override;
	void OnUpdate() override;
	bool OnInput(const IInput::CEvent &Event) override;
	bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
	void OnRender() override;
	void OnReset() override;
	void OnRelease() override;

	/** Runs one action. With Simulate only the resolved lines are collected. */
	bool RunAction(int Index, bool Simulate, std::string *pOut = nullptr);
	bool RunAction(const char *pLabel, bool Simulate, std::string *pOut = nullptr);
	/** Adds a one-step action from the editor. False for an empty or duplicate label. */
	bool AddAction(const char *pLabel, const char *pLine);
	/**
	 * Rewrites an action's label, condition, cooldown and first console line.
	 * Extra steps (holds, delays) are kept so the simple form cannot destroy
	 * an action authored in the console.
	 */
	bool UpdateAction(int Index, const char *pLabel, const char *pLine, int CooldownMs, int When);
	void RemoveAction(int Index);
	/** Swaps two actions so the wheel order can be rearranged. */
	bool SwapActions(int A, int B);
	void ImportBindwheel();

	const std::vector<SAction> &Actions() const { return m_vActions; }
	static const char *WhenName(int When);
};

#endif
