/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#include "ui_anim.h"

#include <base/math.h>

#include <engine/shared/config.h>

#include <algorithm>
#include <cmath>

CSpring::CSpring(UiAnim::ESpringPreset Preset) :
	m_Preset(Preset)
{
	m_Duration = UiAnim::Preset(m_Preset).m_Duration;
}

void CSpring::SetPreset(UiAnim::ESpringPreset Preset)
{
	m_Preset = Preset;
	m_Duration = UiAnim::Preset(m_Preset).m_Duration;
}

void CSpring::SetTarget(float Target, bool PreserveVelocity)
{
	(void)PreserveVelocity;
	// Render code retargets every frame, so setting the same target again must
	// not restart the curve. Restarting reset the elapsed time on every frame,
	// which turned each tween into a one-frame step that then slowly crawled the
	// rest of the way instead of running one smooth ease-in-out curve.
	if(absolute(Target - m_Target) <= UiAnim::SETTLE_EPSILON)
		return;
	// Start the new curve at the value that is on screen right now. There is no
	// velocity to carry, so a reversed hover continues from its current point
	// instead of jumping back to where the previous curve began.
	m_Start = m_Value;
	m_Target = Target;
	m_Duration = std::max(0.001f, UiAnim::Preset(m_Preset).m_Duration);
	m_Elapsed = 0.0f;
	m_Velocity = 0.0f;
	m_PeakValue = m_Value;
	m_Settled = false;
	m_SettleTime = -1.0f;
}

void CSpring::Snap(float Value)
{
	m_Value = Value;
	m_Start = Value;
	m_Target = Value;
	m_Velocity = 0.0f;
	m_Elapsed = 0.0f;
	m_SettleTime = -1.0f;
	m_PeakValue = Value;
	m_Settled = true;
}

void CSpring::Set(float Value, float Velocity)
{
	(void)Velocity;
	m_Value = Value;
	m_Start = Value;
	m_Target = Value;
	m_Velocity = 0.0f;
	m_Elapsed = 0.0f;
	m_SettleTime = -1.0f;
	m_PeakValue = Value;
	m_Settled = false;
}

void CSpring::Settle()
{
	m_Value = m_Target;
	m_Start = m_Target;
	m_Velocity = 0.0f;
	m_SettleTime = m_Elapsed;
	m_Settled = true;
}

void CSpring::Update(float Dt)
{
	Update(Dt, 1.0f);
}

void CSpring::Update(float Dt, float SpeedScale)
{
	if(m_Settled || Dt <= 0.0f)
		return;

	// Time-based smoothstep: flat at both ends, fastest in the middle, never
	// past the target. Advance by elapsed time so the same curve is shown at any
	// frame rate; the speed setting simply scales how fast time is consumed.
	m_Elapsed += std::clamp(Dt, 0.0f, UiAnim::MAX_DT) * std::max(0.01f, SpeedScale);
	const float Progress = std::clamp(m_Elapsed / std::max(0.001f, m_Duration), 0.0f, 1.0f);
	const float Eased = Progress * Progress * (3.0f - 2.0f * Progress);
	m_Value = m_Start + (m_Target - m_Start) * Eased;
	m_Velocity = 0.0f;
	m_PeakValue = std::max(m_PeakValue, m_Value);
	if(Progress >= 1.0f)
	{
		m_Value = m_Target;
		m_SettleTime = m_Elapsed;
		m_Settled = true;
	}
}

CAnimator::CAnimator() :
	m_Hover(UiAnim::ESpringPreset::SMOOTH),
	m_Press(UiAnim::ESpringPreset::SNAPPY),
	m_Select(UiAnim::ESpringPreset::SNAPPY),
	m_Reveal(UiAnim::ESpringPreset::SMOOTH),
	m_Pop(UiAnim::ESpringPreset::BOUNCY)
{
}

void CAnimator::Hover(bool Hovered)
{
	// Hovering is the most common motion in the menus, so it gets the full
	// ease-in-out curve instead of the short press preset.
	CAnimations::SetSpring(m_Hover, Hovered ? 1.0f : 0.0f, UiAnim::ESpringPreset::SMOOTH);
}

void CAnimator::Press(bool Pressed)
{
	CAnimations::SetSpring(m_Press, Pressed ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
}

void CAnimator::Select(bool Selected)
{
	CAnimations::SetSpring(m_Select, Selected ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
}

void CAnimator::Reveal(float Target)
{
	CAnimations::SetSpring(m_Reveal, Target, UiAnim::ESpringPreset::SMOOTH);
}

void CAnimator::Pop(float Target)
{
	CAnimations::SetSpring(m_Pop, Target, UiAnim::ESpringPreset::BOUNCY);
}

void CAnimator::ResetReveal(float Value)
{
	m_Reveal.Snap(Value);
}

bool CAnimator::IsSettled() const
{
	return m_Hover.IsSettled() && m_Press.IsSettled() && m_Select.IsSettled() &&
	       m_Reveal.IsSettled() && m_Pop.IsSettled();
}

void CSwing::SetPreset(UiAnim::ESpringPreset Preset)
{
	m_Preset = Preset;
}

void CSwing::SetTarget(float Target)
{
	// std::absolute only truncates to an integer, so compare the floats directly:
	// otherwise a retarget to the same whole value restarts the arc every frame.
	if(m_To == Target && !m_Settled)
		return;
	if(m_Settled && std::fabs(Target - m_To) <= UiAnim::SETTLE_EPSILON)
		return;
	m_From = m_Value;
	m_To = Target;
	m_Elapsed = 0.0f;
	m_Settled = false;
}

void CSwing::Snap(float Value)
{
	m_From = Value;
	m_To = Value;
	m_Value = Value;
	m_Elapsed = 0.0f;
	m_Settled = true;
}

void CSwing::Update(float Dt)
{
	if(m_Settled || Dt <= 0.0f)
		return;
	// Same integration as CSpring::Update: one update is one frame. Elapsed time
	// accumulates unclamped so any frame rate samples the same curve; only the
	// step itself is bounded, so a huge handed-in delta cannot jump the arc.
	m_Elapsed += std::min(Dt, 0.25f);
	const float Progress = std::clamp(m_Elapsed / std::max(0.001f, UiAnim::Preset(m_Preset).m_Duration), 0.0f, 1.0f);
	const float Eased = Progress * Progress * (3.0f - 2.0f * Progress);
	m_Value = m_From + (m_To - m_From) * Eased;
	if(Progress >= 1.0f)
	{
		m_Value = m_To;
		m_Settled = true;
	}
}

CAnimations &CAnimations::Get()
{
	static CAnimations s_Animations;
	return s_Animations;
}

CSwing &CAnimations::CardsSwing(float Target)
{
	CAnimations &Manager = Get();
	Manager.m_CardsSwingTo = Target;
	Manager.m_CardsSwing.SetPreset(UiAnim::ESpringPreset::GEL);
	// Motion off or reduced hands over at once. When motion is on, the swing is
	// only retargeted: snapping a running swing each frame kept restarting it.
	if(!Enabled() || Off() || ReducedMotion())
		Manager.m_CardsSwing.Snap(Target);
	else
		Manager.m_CardsSwing.SetTarget(Target);
	return Manager.m_CardsSwing;
}

CAnimator &CAnimations::Animator(const void *pId)
{
	CAnimations &Manager = Get();
	const uintptr_t Id = reinterpret_cast<uintptr_t>(pId);
	SEntry &Entry = Manager.m_Entries[Id];
	Entry.m_LastTouched = ++Manager.m_Tick;
	return Entry.m_Animator;
}

void CAnimations::Reset(const void *pId, float Reveal)
{
	Animator(pId).ResetReveal(Reveal);
}

void CAnimations::SetSpring(CSpring &Spring, float Target, UiAnim::ESpringPreset Preset, bool OpacityOnly)
{
	Spring.SetPreset(Preset);
	if(!Enabled() || Off() || (ReducedMotion() && !OpacityOnly))
	{
		Spring.Snap(Target);
		return;
	}
	Spring.SetTarget(Target);
}

bool CAnimations::Enabled()
{
	return g_Config.m_FexUiAnimations != 0;
}

bool CAnimations::ReducedMotion()
{
	return g_Config.m_FexUiMotion == 1;
}

bool CAnimations::Off()
{
	return g_Config.m_FexUiMotion == 0;
}

float CAnimations::SpeedScale()
{
	return std::clamp(g_Config.m_FexUiAnimSpeed / 100.0f, 0.5f, 2.0f);
}

void CAnimations::Update(float Dt)
{
	CAnimations &Manager = Get();
	if(!Enabled() || Off())
	{
		for(auto &[Id, Entry] : Manager.m_Entries)
			Entry.m_Animator.m_Hover.Snap(Entry.m_Animator.m_Hover.Target()),
				Entry.m_Animator.m_Press.Snap(Entry.m_Animator.m_Press.Target()),
				Entry.m_Animator.m_Select.Snap(Entry.m_Animator.m_Select.Target()),
				Entry.m_Animator.m_Reveal.Snap(Entry.m_Animator.m_Reveal.Target()),
				Entry.m_Animator.m_Pop.Snap(Entry.m_Animator.m_Pop.Target());
		Manager.m_CardsSwing.Snap(Manager.m_CardsSwingTo);
		return;
	}

	const float ClampedDt = std::clamp(Dt, 0.0f, UiAnim::MAX_DT);
	const float Speed = SpeedScale();
	for(auto &[Id, Entry] : Manager.m_Entries)
	{
		CAnimator &Animator = Entry.m_Animator;
		Animator.m_Hover.Update(ClampedDt, Speed);
		Animator.m_Press.Update(ClampedDt, Speed);
		Animator.m_Select.Update(ClampedDt, Speed);
		Animator.m_Reveal.Update(ClampedDt, Speed);
		Animator.m_Pop.Update(ClampedDt, Speed);
	}
	Manager.m_CardsSwing.Update(ClampedDt * Speed);

	// Keep the map bounded without walking it every frame. Menu ids are stable,
	// so evicting an old entry only means its next entrance starts from rest.
	if((Manager.m_Tick % 300) == 0)
	{
		for(auto It = Manager.m_Entries.begin(); It != Manager.m_Entries.end();)
		{
			if(Manager.m_Tick - It->second.m_LastTouched > 30 * 60)
				It = Manager.m_Entries.erase(It);
			else
				++It;
		}
	}
}

int CAnimations::ActiveCount()
{
	int Count = 0;
	for(auto &[Id, Entry] : Get().m_Entries)
	{
		if(!Entry.m_Animator.IsSettled())
			Count++;
	}
	return Count;
}

int CAnimations::TotalCount()
{
	return (int)Get().m_Entries.size();
}

void CAnimations::ResetForTests()
{
	Get().m_Entries.clear();
	Get().m_CardsSwing.Snap(0.0f);
	Get().m_CardsSwingTo = 0.0f;
	Get().m_Tick = 0;
}
