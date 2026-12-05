#include <gtest/gtest.h>

#include <engine/shared/config.h>

#include <game/client/ui_anim.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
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
		EXPECT_NEAR(aTimes[i], aTimes[0], aTimes[0] * 0.005f) << "dt=" << aDts[i];
		EXPECT_NEAR(aPeaks[i], aPeaks[0], 0.005f) << "dt=" << aDts[i];
	}
}

TEST(UiAnim, SetTargetPreservesValueAndVelocity)
{
	CSpring Spring(UiAnim::ESpringPreset::SNAPPY);
	Spring.Set(0.0f, 0.0f);
	Spring.SetTarget(1.0f);
	Spring.Update(0.05f);
	const float Value = Spring.Value();
	const float Velocity = Spring.Velocity();
	ASSERT_FALSE(Spring.IsSettled());

	Spring.SetTarget(0.0f);
	EXPECT_FLOAT_EQ(Spring.Value(), Value);
	EXPECT_FLOAT_EQ(Spring.Velocity(), Velocity);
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
