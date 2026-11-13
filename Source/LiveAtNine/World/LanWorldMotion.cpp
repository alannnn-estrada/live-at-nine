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
		// FVector components are doubles in UE5; the scalar step works on floats.
		float Vx = static_cast<float>(Velocity.X), Vy = static_cast<float>(Velocity.Y), Vz = static_cast<float>(Velocity.Z);
		const FVector Next(
			CriticallyDampedStep(static_cast<float>(Current.X), static_cast<float>(Target.X), Vx, DeltaSeconds, Frequency),
			CriticallyDampedStep(static_cast<float>(Current.Y), static_cast<float>(Target.Y), Vy, DeltaSeconds, Frequency),
			CriticallyDampedStep(static_cast<float>(Current.Z), static_cast<float>(Target.Z), Vz, DeltaSeconds, Frequency));
		Velocity = FVector(Vx, Vy, Vz);
		return Next;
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
