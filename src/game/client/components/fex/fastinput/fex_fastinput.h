/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you have missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_COMPONENTS_FEX_FASTINPUT_FEX_FASTINPUT_H
#define GAME_CLIENT_COMPONENTS_FEX_FASTINPUT_FEX_FASTINPUT_H

#include <base/types.h>

/**
 * FeX Fast input.
 *
 * The lead is measured in game ticks instead of milliseconds, so it never
 * changes meaning with the tick speed: 1.00 tick is the normal lead of a client
 * without fast input, 2.00 ticks is one full tick of extra prediction (twice the
 * delay removed), and 5.00 ticks is the cap of four extra ticks. The visual lead
 * is eased towards its target, which keeps the camera smooth when the setting or
 * the prediction horizon changes.
 *
 * The prediction horizon always stays on whole ticks: only the camera and the
 * rendered position use the fractional part of the lead. Predicting a partial
 * tick would desynchronise the game world against the server.
 *
 * The auto margin never trims the lead the player configured: it reserves one
 * spare predicted tick, so every whole tick of the setting reaches the camera
 * instead of stopping 0.15 ticks short of the horizon.
 */
class CFeXFastInput
{
public:
	/** Drops the smoothed lead, e.g. after a map change or a reconnect. */
	void Reset();

	/**
	 * Advances the smoothed lead using wall-clock time. Update rates differ from
	 * render rates in DDNet, so the component never trusts a frame-time argument
	 * from the render path.
	 */
	void Update();
	/** Fixed-step update, used by callers that own a clock and by the tests. */
	void Update(float Dt);

	/** Whole extra ticks the prediction should run ahead. */
	int PredictionTicks() const;
	/** Smoothed extra lead in ticks, including its fraction, 0..PredictionTicks(). */
	float ExtraLeadTicks() const { return m_ExtraLead; }
	int ExtraLeadWholeTicks() const;
	float ExtraLeadIntra() const;

	/** True when the FeX fast input owns the lead instead of the TClient one. */
	static bool Enabled();

private:
	float m_ExtraLead = 0.0f;
	int64_t m_LastUpdate = 0;
};

#endif
