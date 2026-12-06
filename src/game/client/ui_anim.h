/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_ANIM_H
#define GAME_CLIENT_UI_ANIM_H

#include "ui_anim_tokens.h"

#include <base/color.h>
#include <base/vmath.h>

#include <cstdint>
#include <unordered_map>

/**
 * A frame-rate independent eased value. Each preset is a duration, and the
 * value follows a smoothstep curve between where it is and its target. There
 * is no velocity or overshoot: the graph is flat at both ends and fastest in
 * the middle. Retargeting starts a new curve from the current value, so a
 * reversed hover never jumps.
 */
class CSpring
{
public:
	CSpring() = default;
	explicit CSpring(UiAnim::ESpringPreset Preset);

	void SetTarget(float Target, bool PreserveVelocity = true);
	void Snap(float Value);
	void Set(float Value, float Velocity);
	void Update(float Dt);
	void Update(float Dt, float SpeedScale);
	void SetPreset(UiAnim::ESpringPreset Preset);

	float Value() const { return m_Value; }
	float Velocity() const { return m_Velocity; }
	float Target() const { return m_Target; }
	float SettleTime() const { return m_SettleTime; }
	float PeakValue() const { return m_PeakValue; }
	bool IsSettled() const { return m_Settled; }

private:
	void Settle();

	UiAnim::ESpringPreset m_Preset = UiAnim::ESpringPreset::SMOOTH;
	float m_Value = 0.0f;
	float m_Start = 0.0f;
	float m_Target = 0.0f;
	float m_Duration = 0.24f;
	float m_Velocity = 0.0f;
	float m_Elapsed = 0.0f;
	float m_SettleTime = -1.0f;
	float m_PeakValue = 0.0f;
	bool m_Settled = true;
};

/**
 * A small animated value for call sites that need a scalar, a 2D position or a
 * colour. It owns its eased values, so it never allocates in Update().
 */
template<typename T>
class CAnimValue;

template<>
class CAnimValue<float>
{
public:
	explicit CAnimValue(UiAnim::ESpringPreset Preset = UiAnim::ESpringPreset::SMOOTH) : m_Value(Preset) {}
	void SetTarget(float Target, bool PreserveVelocity = true) { m_Value.SetTarget(Target, PreserveVelocity); }
	void Snap(float Target) { m_Value.Snap(Target); }
	void Update(float Dt) { m_Value.Update(Dt); }
	float Value() const { return m_Value.Value(); }
	float Render() const { return Value(); }
	bool IsSettled() const { return m_Value.IsSettled(); }

private:
	CSpring m_Value;
};

template<>
class CAnimValue<vec2>
{
public:
	explicit CAnimValue(UiAnim::ESpringPreset Preset = UiAnim::ESpringPreset::SMOOTH) : m_X(Preset), m_Y(Preset) {}
	void SetTarget(const vec2 &Target, bool PreserveVelocity = true)
	{
		m_X.SetTarget(Target.x, PreserveVelocity);
		m_Y.SetTarget(Target.y, PreserveVelocity);
	}
	void Snap(const vec2 &Target)
	{
		m_X.Snap(Target.x);
		m_Y.Snap(Target.y);
	}
	void Update(float Dt)
	{
		m_X.Update(Dt);
		m_Y.Update(Dt);
	}
	vec2 Value() const { return vec2(m_X.Value(), m_Y.Value()); }
	vec2 Render() const { return Value(); }
	bool IsSettled() const { return m_X.IsSettled() && m_Y.IsSettled(); }

private:
	CSpring m_X;
	CSpring m_Y;
};

template<>
class CAnimValue<ColorRGBA>
{
public:
	explicit CAnimValue(UiAnim::ESpringPreset Preset = UiAnim::ESpringPreset::SMOOTH) : m_R(Preset), m_G(Preset), m_B(Preset), m_A(Preset) {}
	void SetTarget(const ColorRGBA &Target, bool PreserveVelocity = true)
	{
		m_R.SetTarget(Target.r, PreserveVelocity);
		m_G.SetTarget(Target.g, PreserveVelocity);
		m_B.SetTarget(Target.b, PreserveVelocity);
		m_A.SetTarget(Target.a, PreserveVelocity);
	}
	void Snap(const ColorRGBA &Target)
	{
		m_R.Snap(Target.r);
		m_G.Snap(Target.g);
		m_B.Snap(Target.b);
		m_A.Snap(Target.a);
	}
	void Update(float Dt)
	{
		m_R.Update(Dt);
		m_G.Update(Dt);
		m_B.Update(Dt);
		m_A.Update(Dt);
	}
	ColorRGBA Value() const { return ColorRGBA(m_R.Value(), m_G.Value(), m_B.Value(), m_A.Value()); }
	ColorRGBA Render() const { return Value(); }
	bool IsSettled() const { return m_R.IsSettled() && m_G.IsSettled() && m_B.IsSettled() && m_A.IsSettled(); }

private:
	CSpring m_R;
	CSpring m_G;
	CSpring m_B;
	CSpring m_A;
};

class CAnimator
{
public:
	CAnimator();

	void Hover(bool Hovered);
	void Press(bool Pressed);
	void Select(bool Selected);
	void Reveal(float Target);
	void Pop(float Target);
	void ResetReveal(float Value = 0.0f);

	float HoverValue() const { return m_Hover.Value(); }
	float PressValue() const { return m_Press.Value(); }
	float SelectValue() const { return m_Select.Value(); }
	float RevealValue() const { return m_Reveal.Value(); }
	float PopValue() const { return m_Pop.Value(); }

	bool IsSettled() const;

private:
	friend class CAnimations;
	CSpring m_Hover;
	CSpring m_Press;
	CSpring m_Select;
	CSpring m_Reveal;
	CSpring m_Pop;
};

/**
 * A short rotation for panels that hand over to each other. The arc eases with
 * the same graph as every other tween, so a panel leaving and the panel taking
 * its place can share one value and stay exactly apart.
 */
class CSwing
{
public:
	void SetPreset(UiAnim::ESpringPreset Preset);
	void SetTarget(float Target);
	void Snap(float Value);
	void Update(float Dt);

	float Value() const { return m_Value; }
	bool IsSettled() const { return m_Settled; }

private:
	UiAnim::ESpringPreset m_Preset = UiAnim::ESpringPreset::GEL;
	float m_From = 0.0f;
	float m_To = 0.0f;
	float m_Value = 0.0f;
	float m_Elapsed = 0.0f;
	bool m_Settled = true;
};

/**
 * The only animation driver. Call Update() once per frame from
 * CGameClient::OnUpdate(); render code only changes targets.
 *
 * Ids are the stable addresses of CButtonContainer objects (or other static
 * CButtonContainer-style ids). Entries that are not touched for 30 seconds are
 * evicted, while entries for other scopes are kept out by the caller's id.
 */
class CAnimations
{
public:
	static CAnimations &Get();

	static CAnimator &Animator(const void *pId);
	/**
	 * The main-menu card handover. 0 shows the dashboard cards, 1 shows the menu
	 * editor; the leaving panel swings out to the left while the arriving one
	 * swings in from the right. The value lives here so the renderer may retarget
	 * it any number of times per frame, and it snaps when motion is off or
	 * reduced.
	 */
	static CSwing &CardsSwing(float Target);
	static void Reset(const void *pId, float Reveal = 0.0f);
	static void SetSpring(CSpring &Spring, float Target, UiAnim::ESpringPreset Preset, bool OpacityOnly = false);

	void Update(float Dt);

	static bool Enabled();
	static bool ReducedMotion();
	static bool Off();
	static float SpeedScale();
	static int ActiveCount();

	/** Used by the offline test harness and the debug overlay. */
	static int TotalCount();
	static void ResetForTests();

private:
	CAnimations() = default;

	struct SEntry
	{
		CAnimator m_Animator;
		uint64_t m_LastTouched = 0;
	};

	std::unordered_map<uintptr_t, SEntry> m_Entries;
	CSwing m_CardsSwing;
	float m_CardsSwingTo = 0.0f;
	uint64_t m_Tick = 0;
};

#endif
