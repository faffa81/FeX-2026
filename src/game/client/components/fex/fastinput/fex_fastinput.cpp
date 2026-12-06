// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include "fex_fastinput.h"

#include <base/time.h>

#include <engine/shared/config.h>

#include <algorithm>
#include <cmath>

namespace
{
	/** The lead is stored in hundredths of a tick and capped at 5.00. */
	constexpr int MIN_TOTAL_TICKS = 100;
	constexpr int MAX_TOTAL_TICKS = 500;
	/** 1.00 of the lead is the normal lead, the rest is extra prediction. */
	constexpr float EXTRA_TICKS = (MAX_TOTAL_TICKS - MIN_TOTAL_TICKS) / 100.0f;

	/** The configured lead in ticks, 1.00 .. 5.00. */
	float TargetTotalTicks()
	{
		return std::clamp(g_Config.m_FexFastInputTicks, MIN_TOTAL_TICKS, MAX_TOTAL_TICKS) / 100.0f;
	}

	/** Extra ticks on top of the normal one-tick lead, 0 .. 4. */
	float TargetExtraTicks()
	{
		return std::max(0.0f, TargetTotalTicks() - 1.0f);
	}
} // namespace

bool CFeXFastInput::Enabled()
{
	return g_Config.m_FexFastInput != 0;
}

void CFeXFastInput::Reset()
{
	m_ExtraLead = 0.0f;
	m_LastUpdate = 0;
}

void CFeXFastInput::Update()
{
	const int64_t Now = time_get();
	const float Dt = m_LastUpdate == 0 ? 0.0f : (float)((double)(Now - m_LastUpdate) / (double)time_freq());
	m_LastUpdate = Now;
	// Clamp a long stall (alt-tab, loading) instead of jumping the camera.
	Update(std::clamp(Dt, 0.0f, 0.25f));
}

int CFeXFastInput::PredictionTicks() const
{
	if(!Enabled())
		return 0;
	// The window has to cover both the whole part of the lead and the carry of
	// the fractional part (camera interpolation can cross a tick), so it rounds
	// up. While the lead is still easing down to a lowered setting it keeps the
	// window it currently needs, otherwise the camera would have to snap.
	const float Needed = std::max(TargetExtraTicks(), m_ExtraLead);
	int Ticks = (int)std::ceil(Needed - 1e-4f);
	// Auto margin: one spare predicted tick on top of the lead. Widening the
	// window is what keeps the camera away from its edge, so the configured lead
	// itself always reaches the camera instead of being trimmed short of it.
	if(g_Config.m_FexFastInputAutoMargin)
		Ticks++;
	return std::min((int)EXTRA_TICKS + 1, Ticks);
}

int CFeXFastInput::ExtraLeadWholeTicks() const
{
	return (int)std::floor(std::max(0.0f, m_ExtraLead) + 1e-4f);
}

float CFeXFastInput::ExtraLeadIntra() const
{
	return std::clamp(m_ExtraLead - (float)ExtraLeadWholeTicks(), 0.0f, 1.0f);
}

void CFeXFastInput::Update(float Dt)
{
	if(!Enabled())
	{
		Reset();
		return;
	}

	const float Target = TargetExtraTicks();

	if(Dt <= 0.0f)
	{
		// First update after the feature was enabled: start at the target instead
		// of easing up from zero. Turning it on has to apply right away, otherwise
		// the smoothing looks like the setting does nothing.
		m_ExtraLead = Target;
		return;
	}

	const float Smoothing = std::clamp(g_Config.m_FexFastInputSmoothing / 100.0f, 0.0f, 1.0f);
	if(Smoothing <= 0.001f)
	{
		m_ExtraLead = Target;
		return;
	}

	// Frame-rate independent exponential easing. At 100% a change takes a little
	// over half a second to settle; at 0% it is instant. The curve never
	// overshoots, so the camera cannot wobble past the target and back.
	const float Rate = 2.0f + (1.0f - Smoothing) * 22.0f;
	m_ExtraLead += (Target - m_ExtraLead) * (1.0f - std::exp(-Rate * Dt));
	// Ease in both directions: clamping to the target would turn every lowered
	// setting into a visible snap. The prediction window follows the decaying
	// lead, so it stays valid on the way down.
	m_ExtraLead = std::clamp(m_ExtraLead, 0.0f, EXTRA_TICKS);
}
