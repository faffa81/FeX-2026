// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <gtest/gtest.h>

#include <engine/shared/config.h>

#include <game/client/components/fex/fastinput/fex_fastinput.h>

#include <cmath>

namespace
{
	void Configure(int Ticks, int Smoothing, bool AutoMargin)
	{
		g_Config.m_FexFastInput = 1;
		g_Config.m_FexFastInputTicks = Ticks;
		g_Config.m_FexFastInputSmoothing = Smoothing;
		g_Config.m_FexFastInputAutoMargin = AutoMargin ? 1 : 0;
	}

	float SettleAt(float Dt, int Steps)
	{
		CFeXFastInput FastInput;
		for(int Step = 0; Step < Steps; Step++)
			FastInput.Update(Dt);
		return FastInput.ExtraLeadTicks();
	}
} // namespace

TEST(FeXFastInput, TickMapping)
{
	g_Config.m_FexFastInput = 1;
	g_Config.m_FexFastInputAutoMargin = 0;
	CFeXFastInput FastInput;

	// 1.00 tick is the normal lead, 2.00 adds one whole tick of prediction and
	// the 5.00 cap adds four. The prediction horizon stays on whole ticks.
	g_Config.m_FexFastInputTicks = 100;
	EXPECT_EQ(FastInput.PredictionTicks(), 0);
	g_Config.m_FexFastInputTicks = 200;
	EXPECT_EQ(FastInput.PredictionTicks(), 1);
	g_Config.m_FexFastInputTicks = 300;
	EXPECT_EQ(FastInput.PredictionTicks(), 2);
	g_Config.m_FexFastInputTicks = 500;
	EXPECT_EQ(FastInput.PredictionTicks(), 4);
	// Above the cap the window does not grow any further.
	g_Config.m_FexFastInputTicks = 700;
	EXPECT_EQ(FastInput.PredictionTicks(), 4);

	g_Config.m_FexFastInput = 0;
	EXPECT_EQ(FastInput.PredictionTicks(), 0);
}

TEST(FeXFastInput, DisabledResetsLead)
{
	Configure(300, 0, false);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);
	ASSERT_GT(FastInput.ExtraLeadTicks(), 0.0f);

	g_Config.m_FexFastInput = 0;
	FastInput.Update(1.0f / 60.0f);
	EXPECT_FLOAT_EQ(FastInput.ExtraLeadTicks(), 0.0f);
}

TEST(FeXFastInput, SmoothingApproachesTargetWithoutOvershoot)
{
	Configure(300, 100, false);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);
	EXPECT_GT(FastInput.ExtraLeadTicks(), 0.0f);
	EXPECT_LT(FastInput.ExtraLeadTicks(), 2.0f);

	float Previous = 0.0f;
	for(int Step = 0; Step < 600; Step++)
	{
		FastInput.Update(1.0f / 60.0f);
		const float Lead = FastInput.ExtraLeadTicks();
		EXPECT_GE(Lead, Previous);
		EXPECT_LE(Lead, 2.0f);
		Previous = Lead;
	}
	EXPECT_NEAR(FastInput.ExtraLeadTicks(), 2.0f, 0.001f);
}

TEST(FeXFastInput, EnablingAppliesTheLeadImmediately)
{
	// The first update after enabling has no frame time yet; it has to jump to the
	// configured lead instead of easing up from zero seconds later.
	Configure(280, 88, true);
	CFeXFastInput FastInput;
	FastInput.Update(0.0f);
	EXPECT_NEAR(FastInput.ExtraLeadTicks(), 1.8f, 0.001f);
	EXPECT_EQ(FastInput.ExtraLeadWholeTicks(), 1);
	EXPECT_NEAR(FastInput.ExtraLeadIntra(), 0.8f, 0.001f);
}

TEST(FeXFastInput, FrameRateIndependentSmoothing)
{
	Configure(300, 100, false);
	const float At30 = SettleAt(1.0f / 30.0f, 30);
	const float At60 = SettleAt(1.0f / 60.0f, 60);
	const float At144 = SettleAt(1.0f / 144.0f, 144);

	EXPECT_NEAR(At30, At60, 0.01f);
	EXPECT_NEAR(At144, At60, 0.01f);
}

TEST(FeXFastInput, AutoMarginReservesThePredictedEdge)
{
	Configure(500, 0, true);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);

	// All four extra ticks are applied; the margin adds a fifth predicted tick
	// instead of trimming the lead the player configured.
	EXPECT_NEAR(FastInput.ExtraLeadTicks(), 4.0f, 0.001f);
	EXPECT_EQ(FastInput.PredictionTicks(), 5);

	g_Config.m_FexFastInputAutoMargin = 0;
	EXPECT_EQ(FastInput.PredictionTicks(), 4);
}

TEST(FeXFastInput, WholeSettingTicksReachTheCamera)
{
	// The default 2.00 must give a whole extra tick of lead, not 0.85 of one, so
	// the extra predicted tick is actually used by the camera.
	Configure(200, 0, true);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);
	EXPECT_EQ(FastInput.ExtraLeadWholeTicks(), 1);
	EXPECT_NEAR(FastInput.ExtraLeadIntra(), 0.0f, 0.001f);

	Configure(300, 0, true);
	FastInput.Update(1.0f / 60.0f);
	EXPECT_EQ(FastInput.ExtraLeadWholeTicks(), 2);
}

TEST(FeXFastInput, LoweringTheSettingEasesTheLeadDown)
{
	Configure(300, 60, false);
	CFeXFastInput FastInput;
	for(int Step = 0; Step < 120; Step++)
		FastInput.Update(1.0f / 60.0f);
	EXPECT_NEAR(FastInput.ExtraLeadTicks(), 2.0f, 0.01f);

	// Dropping from 3.00 to 1.00 ticks must not snap the camera in one frame.
	g_Config.m_FexFastInputTicks = 100;
	FastInput.Update(1.0f / 60.0f);
	EXPECT_GT(FastInput.ExtraLeadTicks(), 1.0f);
	// The predicted world has to cover the lead while it is still decaying.
	EXPECT_GE(FastInput.PredictionTicks(), FastInput.ExtraLeadWholeTicks());

	for(int Step = 0; Step < 600; Step++)
		FastInput.Update(1.0f / 60.0f);
	EXPECT_NEAR(FastInput.ExtraLeadTicks(), 0.0f, 0.001f);
}

TEST(FeXFastInput, PredictionWindowCoversTheCarry)
{
	// 1.40 extra ticks: the camera interpolates across a tick boundary, so one
	// whole tick more than the floor of the lead has to be predicted.
	Configure(240, 0, false);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);
	EXPECT_EQ(FastInput.ExtraLeadWholeTicks(), 1);
	EXPECT_EQ(FastInput.PredictionTicks(), 2);
}

TEST(FeXFastInput, WholeAndFractionalLeadSplit)
{
	Configure(255, 0, false);
	CFeXFastInput FastInput;
	FastInput.Update(1.0f / 60.0f);

	// 2.55 ticks of total lead is 1.55 extra ticks: one whole predicted tick and
	// the fraction that only moves the camera.
	EXPECT_EQ(FastInput.PredictionTicks(), 2);
	EXPECT_EQ(FastInput.ExtraLeadWholeTicks(), 1);
	EXPECT_NEAR(FastInput.ExtraLeadIntra(), 0.55f, 0.001f);
}
