#include "fex_fastinput.h"

#include <base/time.h>

#include <engine/shared/config.h>

#include <algorithm>
#include <cmath>

namespace
{
	/** The configured lead in ticks, 1.00 .. 3.00. */
	float TargetTotalTicks()
	{
		return std::clamp(g_Config.m_FexFastInputTicks, 100, 300) / 100.0f;
	}

	/** Extra ticks on top of the normal one-tick lead. */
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
	// Round to the nearest whole tick. 1.75 ticks of total lead means one whole
	// extra tick of prediction; the remaining 0.75 only moves the camera.
	return (int)std::lround(TargetExtraTicks());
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

	float Target = TargetExtraTicks();

	// Auto margin: never ask the camera for the very last predicted tick. That
	// tick is the edge of the prediction window, where a lagging server snapshot
	// would make the tee jump backwards, so the last 0.15 ticks stay untouched.
	// The same clamp is what keeps a high setting usable on a bad connection: the
	// lead simply cannot leave the window that is actually predicted.
	if(g_Config.m_FexFastInputAutoMargin)
		Target = std::min(Target, std::max(0.0f, (float)PredictionTicks() - 0.15f));

	if(Dt <= 0.0f)
		return;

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
	m_ExtraLead = std::clamp(m_ExtraLead, 0.0f, TargetExtraTicks());
}
