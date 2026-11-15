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

	bool IsTrafficPositionClear(const float CandidateX, const float MinSpacing, const TArray<float>& OccupiedX,
		const float VehicleHalfLength, const float VanCenterX, const float VanHalfLength)
	{
		if (!FMath::IsFinite(CandidateX))
		{
			return false;
		}

		const float RequiredSpacing = FMath::Max(FMath::Max(MinSpacing, 0.0f), VehicleHalfLength * 2.0f);
		for (const float ExistingX : OccupiedX)
		{
			if (FMath::Abs(CandidateX - ExistingX) < RequiredSpacing)
			{
				return false;
			}
		}

		return FMath::Abs(CandidateX - VanCenterX) >= VehicleHalfLength + FMath::Max(VanHalfLength, 0.0f);
	}

	bool IsObstaclePositionClear(const FVector2D& Candidate, const float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles)
	{
		if (!FMath::IsFinite(Candidate.X) || !FMath::IsFinite(Candidate.Y) || !FMath::IsFinite(CandidateRadius))
		{
			return false;
		}

		const float SafeRadius = FMath::Max(CandidateRadius, 0.0f);
		for (const FLanObstacleCircle& Obstacle : Obstacles)
		{
			if ((Candidate - Obstacle.Center).SizeSquared()
				< FMath::Square(SafeRadius + FMath::Max(Obstacle.Radius, 0.0f)))
			{
				return false;
			}
		}
		return true;
	}

	FVector2D AvoidObstacles(const FVector2D& Candidate, const float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles)
	{
		if (IsObstaclePositionClear(Candidate, CandidateRadius, Obstacles))
		{
			return Candidate;
		}

		// Spawn-time only: a small deterministic search keeps the hot tick allocation-free.
		const FVector2D Directions[] =
		{
			FVector2D(1.0f, 0.0f), FVector2D(-1.0f, 0.0f),
			FVector2D(0.0f, 1.0f), FVector2D(0.0f, -1.0f),
			FVector2D(0.7071f, 0.7071f), FVector2D(-0.7071f, 0.7071f),
			FVector2D(0.7071f, -0.7071f), FVector2D(-0.7071f, -0.7071f)
		};
		for (int32 Ring = 1; Ring <= 4; ++Ring)
		{
			const float Distance = static_cast<float>(Ring) * 70.0f;
			for (const FVector2D& Direction : Directions)
			{
				const FVector2D CandidateOffset = Candidate + Direction * Distance;
				if (IsObstaclePositionClear(CandidateOffset, CandidateRadius, Obstacles))
				{
					return CandidateOffset;
				}
			}
		}
		return Candidate;
	}

	FVector2D PushOutOfObstacles(const FVector2D& Candidate, const float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles)
	{
		if (!FMath::IsFinite(Candidate.X) || !FMath::IsFinite(Candidate.Y) || !FMath::IsFinite(CandidateRadius))
		{
			return Candidate;
		}

		FVector2D Result = Candidate;
		const float SafeRadius = FMath::Max(CandidateRadius, 0.0f);
		for (const FLanObstacleCircle& Obstacle : Obstacles)
		{
			const FVector2D Delta = Result - Obstacle.Center;
			const float Distance = Delta.Size();
			const float RequiredDistance = SafeRadius + FMath::Max(Obstacle.Radius, 0.0f);
			if (Distance < RequiredDistance)
			{
				const FVector2D Direction = Distance > KINDA_SMALL_NUMBER ? Delta / Distance : FVector2D(1.0f, 0.0f);
				Result = Obstacle.Center + Direction * (RequiredDistance + 0.5f);
			}
		}
		return Result;
	}

	float WalkerPlayRate(const float Speed, const float ReferenceSpeed)
	{
		if (!FMath::IsFinite(Speed) || !FMath::IsFinite(ReferenceSpeed) || ReferenceSpeed <= 0.0f)
		{
			return 0.0f;
		}
		return FMath::Abs(Speed) / ReferenceSpeed;
	}

	int32 CrowdWalkerCount(const int32 PieceCount)
	{
#if PLATFORM_ANDROID
		constexpr int32 MaxCrowdWalkers = 10;
#else
		constexpr int32 MaxCrowdWalkers = 12;
#endif
		return FMath::Clamp(PieceCount, 0, MaxCrowdWalkers);
	}

	FName CrowdWalkerKey(const int32 Kind)
	{
		static const FName Keys[] =
		{
			FName(TEXT("rg_man")), FName(TEXT("rg_woman_dress")), FName(TEXT("rg_kid")),
			FName(TEXT("rg_elder")), FName(TEXT("rg_woman_bags")), FName(TEXT("rg_courier"))
		};
		return Keys[FMath::Clamp(Kind, 0, 5)];
	}

	ELanPedestrianReaction ChoosePedestrianReaction(const FName EventId, const float Distance, const float Radius)
	{
		if (!FMath::IsFinite(Distance) || Distance > FMath::Max(Radius, 0.0f))
		{
			return ELanPedestrianReaction::None;
		}
		static const FName ScaryIds[] =
		{
			FName(TEXT("hurricane")), FName(TEXT("ufo")), FName(TEXT("giantcat")), FName(TEXT("flood")),
			FName(TEXT("sinkhole")), FName(TEXT("fishrain")), FName(TEXT("flying")), FName(TEXT("blackout"))
		};
		for (const FName Id : ScaryIds)
		{
			if (EventId == Id)
			{
				return ELanPedestrianReaction::Flee;
			}
		}
		if (EventId == FName(TEXT("rain")))
		{
			return ELanPedestrianReaction::Rain;
		}
		static const FName ObserveIds[] =
		{
			FName(TEXT("cat")), FName(TEXT("catparade")), FName(TEXT("zoompop")),
			FName(TEXT("pigeons")), FName(TEXT("crowd"))
		};
		for (const FName Id : ObserveIds)
		{
			if (EventId == Id)
			{
				return ELanPedestrianReaction::Observe;
			}
		}
		return ELanPedestrianReaction::None;
	}

	void BuildFunnelTransforms(const int32 Count, const float Radius, const float Height, const float Elapsed, const float AngularSpeed, const bool bFlying, const bool bReduceMotion, TArray<FTransform>& OutTransforms)
	{
		const int32 SafeCount = FMath::Max(Count, 0);
		OutTransforms.Reset();
		OutTransforms.SetNumUninitialized(SafeCount);
		if (SafeCount == 0)
		{
			return;
		}

		const float SafeRadius = FMath::Max(Radius, 1.0f);
		const float SafeHeight = FMath::Max(Height, 1.0f);
		const int32 LayerCount = FMath::Clamp((SafeCount + 9) / 10, 5, 8);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		const float MotionSpeed = bReduceMotion ? 0.0f : AngularSpeed;
		const float BaseRadius = bFlying ? SafeRadius * 0.30f : SafeRadius * 0.10f;
		const float TopRadius = bFlying ? SafeRadius * 1.10f : SafeRadius * 0.62f;
		const FVector BaseWander(
			FMath::Sin(MotionTime * 0.55f) * SafeRadius * (bFlying ? 0.12f : 0.18f),
			FMath::Cos(MotionTime * 0.43f) * SafeRadius * (bFlying ? 0.10f : 0.13f),
			0.0f);

		for (int32 Index = 0; Index < SafeCount; ++Index)
		{
			const int32 Layer = FMath::Min(LayerCount - 1, (Index * LayerCount) / SafeCount);
			const float LayerAlpha = (static_cast<float>(Layer) + 0.5f) / static_cast<float>(LayerCount);
			const float LayerRadius = FMath::Lerp(BaseRadius, TopRadius, LayerAlpha);
			const bool bDebris = (Index % 7) == 0;
			const float DebrisRadius = bDebris ? LayerRadius * 1.22f : LayerRadius;
			const float LayerSpeed = MotionSpeed * (1.55f - LayerAlpha * 0.75f) + (bDebris ? MotionSpeed * 0.8f : 0.0f);
			const float Angle = static_cast<float>(Index) * 2.399963f + MotionTime * LayerSpeed;
			const float AxisAlpha = bDebris ? FMath::Min(1.0f, LayerAlpha + 0.12f) : LayerAlpha;
			const FVector AxisSway(
				FMath::Sin(MotionTime * 0.31f) * SafeRadius * 0.07f * AxisAlpha,
				FMath::Cos(MotionTime * 0.27f) * SafeRadius * 0.05f * AxisAlpha,
				0.0f);
			const float Z = SafeHeight * LayerAlpha + (bDebris ? SafeHeight * 0.08f * FMath::Sin(Angle * 0.7f) : 0.0f);
			const FVector Location = BaseWander + AxisSway + FVector(FMath::Cos(Angle) * DebrisRadius, FMath::Sin(Angle) * DebrisRadius, Z);

			const float Wisp = FMath::Lerp(0.55f, 1.25f, LayerAlpha); // wisps grow with height so the cone stays solid
			FVector Scale(Wisp, Wisp, Wisp * 0.8f); // puffy lumps, not flat discs
			FRotator Rotation = FRotator::ZeroRotator;
			if (bDebris)
			{
				Scale = FVector(0.5f, 0.35f, 0.5f);
				if (!bReduceMotion)
				{
					Rotation = FRotator(
						FMath::Fmod(MotionTime * 71.0f + Index * 37.0f, 360.0f),
						FMath::Fmod(MotionTime * 97.0f + Index * 53.0f, 360.0f),
						FMath::Fmod(MotionTime * 59.0f + Index * 19.0f, 360.0f));
				}
			}
			else if (!bReduceMotion)
			{
				Rotation = FRotator(0.0f, FMath::RadiansToDegrees(Angle), FMath::Sin(Angle * 0.5f) * 12.0f);
			}

			OutTransforms[Index] = FTransform(Rotation, Location, Scale);
		}
	}
}
