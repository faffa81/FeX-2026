/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
#include "ui_anim.h"

#include <base/math.h>

#include <engine/shared/config.h>

#include <algorithm>
#include <cmath>

CSpring::CSpring(UiAnim::ESpringPreset Preset) :
	m_Preset(Preset)
{
}

void CSpring::SetPreset(UiAnim::ESpringPreset Preset)
{
	m_Preset = Preset;
}

void CSpring::SetTarget(float Target, bool PreserveVelocity)
{
	if(m_Settled && absolute(Target - m_Target) <= UiAnim::SETTLE_EPSILON)
		return;
	if(m_Settled)
	{
		m_Elapsed = 0.0f;
		m_Accumulator = 0.0f;
		m_PeakValue = m_Value;
	}
	m_Target = Target;
	if(!PreserveVelocity)
		m_Velocity = 0.0f;
	m_Settled = false;
	m_SettleTime = -1.0f;
}

void CSpring::Snap(float Value)
{
	m_Value = Value;
	m_Target = Value;
	m_Velocity = 0.0f;
	m_Accumulator = 0.0f;
	m_Elapsed = 0.0f;
	m_SettleTime = -1.0f;
	m_PeakValue = Value;
	m_Settled = true;
}

void CSpring::Set(float Value, float Velocity)
{
	m_Value = Value;
	m_Target = Value;
	m_Velocity = Velocity;
	m_Accumulator = 0.0f;
	m_Elapsed = 0.0f;
	m_SettleTime = -1.0f;
	m_PeakValue = Value;
	m_Settled = false;
}

void CSpring::Settle()
{
	m_Value = m_Target;
	m_Velocity = 0.0f;
	m_SettleTime = m_Elapsed;
	m_Accumulator = 0.0f;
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

	const UiAnim::SSpringPreset &Preset = UiAnim::Preset(m_Preset);
	const float Stiffness = Preset.m_Stiffness * SpeedScale * SpeedScale;
	const float Damping = 2.0f * Preset.m_DampingRatio * std::sqrt(Stiffness);

	// Accumulate real time and only advance fixed substeps. This makes the
	// trajectory depend on physical time, not on where a render frame happens to
	// fall. A sub-step of latency is invisible and prevents 144 Hz from seeing a
	// slightly different curve than 60 Hz.
	m_Accumulator += std::clamp(Dt, 0.0f, UiAnim::MAX_DT);
	while(m_Accumulator >= UiAnim::MAX_SUBSTEP)
	{
		const float Step = UiAnim::MAX_SUBSTEP;
		const float Acceleration = -Stiffness * (m_Value - m_Target) - Damping * m_Velocity;
		m_Velocity += Acceleration * Step;
		m_Value += m_Velocity * Step;
		m_Accumulator -= Step;
		m_Elapsed += Step;
		m_PeakValue = std::max(m_PeakValue, m_Value);
		if(absolute(m_Value - m_Target) < UiAnim::SETTLE_EPSILON && absolute(m_Velocity) < UiAnim::SETTLE_VELOCITY)
		{
			Settle();
			break;
		}
	}
}

CAnimator::CAnimator() :
	m_Hover(UiAnim::ESpringPreset::SNAPPY),
	m_Press(UiAnim::ESpringPreset::SNAPPY),
	m_Select(UiAnim::ESpringPreset::SNAPPY),
	m_Reveal(UiAnim::ESpringPreset::SMOOTH),
	m_Pop(UiAnim::ESpringPreset::BOUNCY)
{
}

void CAnimator::Hover(bool Hovered)
{
	CAnimations::SetSpring(m_Hover, Hovered ? 1.0f : 0.0f, UiAnim::ESpringPreset::SNAPPY);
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

CAnimations &CAnimations::Get()
{
	static CAnimations s_Animations;
	return s_Animations;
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
	Get().m_Tick = 0;
}
