// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)

#include <gtest/gtest.h>

#include <engine/shared/config.h>

#include <game/client/ui_anim.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
	constexpr float SMOOTH_DURATION = UiAnim::SPRING_SMOOTH.m_Duration;

	float SettleTime(CSpring Spring, float Dt)
	{
		Spring.Set(0.0f, 0.0f);
		Spring.SetTarget(1.0f);
		for(int Step = 1; Step <= 2000; ++Step)
		{
			Spring.Update(Dt);
			if(Spring.IsSettled())
				return Spring.SettleTime();
		}
		return -1.0f;
	}

	float Peak(CSpring Spring, float Dt)
	{
		Spring.Set(0.0f, 0.0f);
		Spring.SetTarget(1.0f);
		float PeakValue = 0.0f;
		for(int Step = 0; Step < 2000; ++Step)
		{
			Spring.Update(Dt);
			PeakValue = std::max(PeakValue, Spring.PeakValue());
			if(Spring.IsSettled())
				break;
		}
		return PeakValue;
	}
} // namespace

TEST(UiAnim, FrameRateIndependentSettle)
{
	const float aDts[] = {1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 120.0f, 1.0f / 144.0f};
	float aTimes[std::size(aDts)];
	float aPeaks[std::size(aDts)];
	for(size_t i = 0; i < std::size(aDts); ++i)
	{
		aTimes[i] = SettleTime(CSpring(UiAnim::ESpringPreset::SMOOTH), aDts[i]);
		aPeaks[i] = Peak(CSpring(UiAnim::ESpringPreset::SMOOTH), aDts[i]);
		ASSERT_GT(aTimes[i], 0.0f);
		std::printf("[ui_anim] dt=1/%.0f settle=%.4fs peak=%.4f\n", 1.0f / aDts[i], aTimes[i], aPeaks[i]);
	}

	for(size_t i = 1; i < std::size(aDts); ++i)
	{
		// A frame can only settle on its next update, so allow the largest frame
		// step. The curve itself is sampled by elapsed time, not by frame count.
		EXPECT_NEAR(aTimes[i], SMOOTH_DURATION, 1.0f / 30.0f + 0.002f) << "dt=" << aDts[i];
		EXPECT_NEAR(aPeaks[i], 1.0f, 0.0005f) << "dt=" << aDts[i];
	}
}

TEST(UiAnim, SmoothstepIsMonotonicWithoutOvershoot)
{
	CSpring Spring(UiAnim::ESpringPreset::SMOOTH);
	Spring.Set(0.0f, 0.0f);
	Spring.SetTarget(1.0f);
	float Previous = 0.0f;
	for(int Step = 0; Step < 2000; ++Step)
	{
		Spring.Update(1.0f / 60.0f);
		EXPECT_GE(Spring.Value(), Previous - 0.00001f);
		EXPECT_LE(Spring.Value(), 1.00001f);
		Previous = Spring.Value();
		if(Spring.IsSettled())
			break;
	}

	// A smoothstep curve passes exactly halfway at the midpoint of its duration.
	CSpring Half(UiAnim::ESpringPreset::SMOOTH);
	Half.Set(0.0f, 0.0f);
	Half.SetTarget(1.0f);
	// Two steps: Update() clamps a single frame to MAX_DT.
	Half.Update(SMOOTH_DURATION * 0.25f);
	Half.Update(SMOOTH_DURATION * 0.25f);
	EXPECT_NEAR(Half.Value(), 0.5f, 0.01f);
}

TEST(UiAnim, SetTargetStartsFromCurrentValue)
{
	CSpring Spring(UiAnim::ESpringPreset::SNAPPY);
	Spring.Set(0.0f, 0.0f);
	Spring.SetTarget(1.0f);
	Spring.Update(0.05f);
	const float Value = Spring.Value();
	ASSERT_FALSE(Spring.IsSettled());
	ASSERT_GT(Value, 0.0f);
	ASSERT_LT(Value, 1.0f);

	Spring.SetTarget(0.0f);
	EXPECT_FLOAT_EQ(Spring.Value(), Value);
	Spring.Update(1.0f / 240.0f);
	EXPECT_LT(Spring.Value(), Value);
	EXPECT_GE(Spring.Value(), 0.0f);
}

TEST(UiAnim, RetargetingSameValueEachFrameSettlesOnTime)
{
	// Render code retargets a button every frame while it is hovered. Setting the
	// same target must not restart the curve, or the value only ever takes one
	// small step per frame and never settles.
	CSpring Spring(UiAnim::ESpringPreset::SMOOTH);
	Spring.Set(0.0f, 0.0f);
	float Elapsed = 0.0f;
	for(int Step = 0; Step < 2000 && !Spring.IsSettled(); ++Step)
	{
		Spring.SetTarget(1.0f);
		Spring.Update(1.0f / 60.0f);
		Elapsed += 1.0f / 60.0f;
	}
	ASSERT_TRUE(Spring.IsSettled());
	EXPECT_NEAR(Elapsed, SMOOTH_DURATION + 1.0f / 60.0f, 1.0f / 60.0f + 0.002f);
	EXPECT_FLOAT_EQ(Spring.Value(), 1.0f);
}

TEST(UiAnim, SettlesOnceAndStaysSettled)
{
	CSpring Spring(UiAnim::ESpringPreset::SNAPPY);
	Spring.Set(0.0f, 0.0f);
	Spring.SetTarget(1.0f);
	for(int i = 0; i < 2000; ++i)
	{
		Spring.Update(1.0f / 60.0f);
		if(Spring.IsSettled())
			break;
	}
	ASSERT_TRUE(Spring.IsSettled());
	EXPECT_FLOAT_EQ(Spring.Value(), 1.0f);

	for(int i = 0; i < 120; ++i)
	{
		Spring.Update(1.0f / 60.0f);
		EXPECT_TRUE(Spring.IsSettled());
	}
}

TEST(UiAnim, MotionProfilesAreInstant)
{
	g_Config.m_FexUiAnimations = 1;
	g_Config.m_FexUiAnimSpeed = 100;
	CAnimations::ResetForTests();
	static const int s_Id = 3;
	CAnimator &Animator = CAnimations::Animator(&s_Id);

	g_Config.m_FexUiMotion = 0;
	Animator.Hover(true);
	CAnimations::Get().Update(1.0f / 60.0f);
	EXPECT_FLOAT_EQ(Animator.HoverValue(), 1.0f);
	EXPECT_EQ(CAnimations::ActiveCount(), 0);

	Animator.Hover(false);
	CAnimations::Get().Update(1.0f / 60.0f);
	EXPECT_FLOAT_EQ(Animator.HoverValue(), 0.0f);

	g_Config.m_FexUiMotion = 2;
	Animator.Hover(true);
	CAnimations::Get().Update(1.0f / 60.0f);
	EXPECT_GT(CAnimations::ActiveCount(), 0);
}

TEST(UiAnim, CardsSwingHandsOverWithTheSharedCurve)
{
	g_Config.m_FexUiAnimations = 1;
	g_Config.m_FexUiMotion = 2;
	g_Config.m_FexUiAnimSpeed = 100;
	CAnimations::ResetForTests();

	// The value lives inside the registry, and other tests reset it, so re-fetch
	// it for every read while requesting the target the way the menu renderer
	// does: once per frame.
	EXPECT_FLOAT_EQ(CAnimations::CardsSwing(1.0f).Value(), 0.0f);
	// The menu retargets every frame; the running arc must not restart.
	for(int i = 0; i < 30; ++i)
	{
		CAnimations::CardsSwing(1.0f);
		CAnimations::Get().Update(1.0f / 60.0f);
	}
	// Render code retargets every frame; the running arc must not restart, so
	// half a second of frames has to finish the handover.
	EXPECT_TRUE(CAnimations::CardsSwing(1.0f).IsSettled());
	EXPECT_FLOAT_EQ(CAnimations::CardsSwing(1.0f).Value(), 1.0f);

	// Reduced motion hands over immediately instead of swinging.
	g_Config.m_FexUiMotion = 1;
	CAnimations::CardsSwing(0.0f);
	EXPECT_FLOAT_EQ(CAnimations::CardsSwing(0.0f).Value(), 0.0f);
	g_Config.m_FexUiMotion = 2;
}

TEST(UiAnim, AnimatorRegistryReturnsToZero)
{
	g_Config.m_FexUiAnimations = 1;
	g_Config.m_FexUiMotion = 2;
	g_Config.m_FexUiAnimSpeed = 100;
	CAnimations::ResetForTests();

	static const int s_Id = 0;
	CAnimator &Animator = CAnimations::Animator(&s_Id);
	Animator.Hover(true);
	Animator.Press(true);
	CAnimations::Get().Update(1.0f / 60.0f);
	EXPECT_GT(CAnimations::ActiveCount(), 0);

	for(int i = 0; i < 600; ++i)
		CAnimations::Get().Update(1.0f / 60.0f);
	EXPECT_EQ(CAnimations::ActiveCount(), 0);
	EXPECT_NEAR(Animator.HoverValue(), 1.0f, 0.001f);
	EXPECT_NEAR(Animator.PressValue(), 1.0f, 0.001f);
}
