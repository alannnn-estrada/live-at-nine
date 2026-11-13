// Motion helpers for the code-built UI: easing, a spring, the reduce-motion flag.
// Rules: animate render transform + opacity only, no per-frame allocation, tick only while animating.
#pragma once

#include "CoreMinimal.h"

class UWidget;

namespace LanMotion
{
	/** Accessibility: when true every animation duration is 0 (state snaps to its end value). Persisted in GameUserSettings.ini. */
	bool ReduceMotion();
	void SetReduceMotion(bool bOn);
	/** Duration after the reduce-motion rule. */
	inline float Dur(float Seconds) { return ReduceMotion() ? 0.f : Seconds; }

	inline float EaseOutQuad(float T) { T = FMath::Clamp(T, 0.f, 1.f); return 1.f - (1.f - T) * (1.f - T); }
	inline float EaseOutCubic(float T) { T = FMath::Clamp(T, 0.f, 1.f); const float U = 1.f - T; return 1.f - U * U * U; }
	/** Overshoots 1 then settles (S = overshoot strength). */
	inline float EaseOutBack(float T, float S = 1.70158f)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		const float U = T - 1.f;
		return 1.f + (S + 1.f) * U * U * U + S * U * U;
	}

	/** Damped spring toward Target. Underdamped by default (a little overshoot). Step() returns true while still moving. */
	struct FSpring
	{
		float X = 1.f;
		float V = 0.f;
		float Target = 1.f;
		float Stiffness = 420.f;
		float Damping = 21.f;

		bool Step(float Dt)
		{
			Dt = FMath::Min(Dt, 1.f / 30.f);
			V += (Stiffness * (Target - X) - Damping * V) * Dt;
			X += V * Dt;
			if (FMath::Abs(Target - X) < 0.0005f && FMath::Abs(V) < 0.005f)
			{
				X = Target;
				V = 0.f;
				return false;
			}
			return true;
		}
	};

	/** One call for translation + uniform scale + rotation (degrees) around the widget's pivot. */
	void SetXform(UWidget* Widget, FVector2D Translation, float Scale, float AngleDeg);
}
