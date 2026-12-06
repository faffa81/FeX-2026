/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */
// Copyright (c) 2026 faffa81 - Licensed under the zlib/libpng license (see LICENSE_CUSTOM.md)
#ifndef GAME_CLIENT_UI_ANIM_TOKENS_H
#define GAME_CLIENT_UI_ANIM_TOKENS_H

/**
 * All motion values live here. Keep durations, travel distances and easing
 * presets out of individual menus so the whole interface can be tuned in one
 * place and the reduced-motion profile can scale everything consistently.
 */
namespace UiAnim
{
	constexpr float DUR_FAST = 0.12f;
	constexpr float DUR_BASE = 0.20f;
	constexpr float DUR_SLOW = 0.32f;

	constexpr float TRAVEL_S = 2.0f;
	constexpr float TRAVEL_M = 6.0f;
	constexpr float TRAVEL_L = 12.0f;
	constexpr float OVERSHOOT_MAX = 0.04f;

	constexpr float SETTLE_EPSILON = 0.001f;
	constexpr float SETTLE_VELOCITY = 0.06f;
	constexpr float MAX_SUBSTEP = 1.0f / 240.0f;
	constexpr float MAX_DT = 0.1f;

	constexpr int STAGGER_MAX = 12;
	constexpr float STAGGER_MS = 20.0f;
	constexpr float STAGGER_WHOLE_MAX = 0.25f;

	// Each preset is a duration for a smoothstep curve: slow at both ends and
	// fastest in the middle. No overshoot, so a value never passes its target.
	struct SSpringPreset
	{
		float m_Duration;
	};

	constexpr SSpringPreset SPRING_SMOOTH{0.24f};
	constexpr SSpringPreset SPRING_SNAPPY{0.14f};
	constexpr SSpringPreset SPRING_GEL{0.30f};
	constexpr SSpringPreset SPRING_BOUNCY{0.32f};
	constexpr SSpringPreset SPRING_CALM{0.38f};

	enum class ESpringPreset
	{
		SMOOTH,
		SNAPPY,
		GEL,
		BOUNCY,
		CALM,
	};

	inline const SSpringPreset &Preset(ESpringPreset Preset)
	{
		switch(Preset)
		{
		case ESpringPreset::SNAPPY: return SPRING_SNAPPY;
		case ESpringPreset::GEL: return SPRING_GEL;
		case ESpringPreset::BOUNCY: return SPRING_BOUNCY;
		case ESpringPreset::CALM: return SPRING_CALM;
		case ESpringPreset::SMOOTH:
		default: return SPRING_SMOOTH;
		}
	}
} // namespace UiAnim

#endif
