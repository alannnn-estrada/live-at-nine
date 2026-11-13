#include "World/LanWorldMotion.h"

namespace LanWorldMotion
{
	float CriticallyDampedStep(const float Current, const float Target, float& Velocity, const float DeltaSeconds, const float Frequency)
	{
		const float Delta = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);
		if (Delta <= 0.0f)
		{
			return Current;
		}

		const float Omega = FMath::Max(Frequency, 0.01f);
		const float Error = Current - Target;
		const float Exponential = FMath::Exp(-Omega * Delta);
		const float Temp = (Velocity + Omega * Error) * Delta;
		const float Next = Target + (Error + Temp) * Exponential;
		Velocity = (Velocity - Omega * Temp) * Exponential;
		return Next;
	}

	FVector CriticallyDampedStep(const FVector& Current, const FVector& Target, FVector& Velocity, const float DeltaSeconds, const float Frequency)
	{
		return FVector(
			CriticallyDampedStep(Current.X, Target.X, Velocity.X, DeltaSeconds, Frequency),
			CriticallyDampedStep(Current.Y, Target.Y, Velocity.Y, DeltaSeconds, Frequency),
			CriticallyDampedStep(Current.Z, Target.Z, Velocity.Z, DeltaSeconds, Frequency));
	}

	float EaseInOutCubic(const float Alpha)
	{
		const float T = FMath::Clamp(Alpha, 0.0f, 1.0f);
		return T < 0.5f ? 4.0f * T * T * T : 1.0f - FMath::Pow(-2.0f * T + 2.0f, 3.0f) * 0.5f;
	}

	float EventScaleEnvelope(const float Elapsed, const float Duration, const float TransitionSeconds)
	{
		if (Duration <= 0.0f)
		{
			return 0.0f;
		}

		const float Transition = FMath::Max(TransitionSeconds, KINDA_SMALL_NUMBER);
		const float In = EaseInOutCubic(Elapsed / Transition);
		const float Out = EaseInOutCubic((Duration - Elapsed) / Transition);
		return FMath::Min(In, Out);
	}

	float HotspotPopScale(const float Elapsed, const float Duration)
	{
		const float Alpha = EaseInOutCubic(Elapsed / FMath::Max(Duration, KINDA_SMALL_NUMBER));
		return 1.4f * (1.0f - Alpha);
	}
}
