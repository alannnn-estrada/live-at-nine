#pragma once

#include "CoreMinimal.h"

namespace LanWorldMotion
{
	struct FLanObstacleCircle
	{
		FVector2D Center = FVector2D::ZeroVector;
		float Radius = 0.0f;
	};

	enum class ELanPedestrianReaction : uint8
	{
		None,
		Flee,
		Observe,
		Rain
	};

	/** One critically damped step. Velocity is kept by the caller between frames. */
	LIVEATNINE_API float CriticallyDampedStep(float Current, float Target, float& Velocity, float DeltaSeconds, float Frequency = 10.0f);
	LIVEATNINE_API FVector CriticallyDampedStep(const FVector& Current, const FVector& Target, FVector& Velocity, float DeltaSeconds, float Frequency = 10.0f);
	LIVEATNINE_API float EaseInOutCubic(float Alpha);
	LIVEATNINE_API float EventScaleEnvelope(float Elapsed, float Duration, float TransitionSeconds = 0.25f);
	LIVEATNINE_API float HotspotPopScale(float Elapsed, float Duration = 0.35f);
	/** Returns false when a traffic car would overlap an existing car or the parked news van. */
	LIVEATNINE_API bool IsTrafficPositionClear(float CandidateX, float MinSpacing, const TArray<float>& OccupiedX,
		float VehicleHalfLength = 150.0f, float VanCenterX = -650.0f, float VanHalfLength = 240.0f);
	LIVEATNINE_API bool IsObstaclePositionClear(const FVector2D& Candidate, float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles);
	LIVEATNINE_API FVector2D AvoidObstacles(const FVector2D& Candidate, float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles);
	LIVEATNINE_API FVector2D PushOutOfObstacles(const FVector2D& Candidate, float CandidateRadius,
		const TArray<FLanObstacleCircle>& Obstacles);
	LIVEATNINE_API float WalkerPlayRate(float Speed, float ReferenceSpeed = 120.0f);
	LIVEATNINE_API int32 CrowdWalkerCount(int32 PieceCount);
	LIVEATNINE_API FName CrowdWalkerKey(int32 Kind);
	LIVEATNINE_API ELanPedestrianReaction ChoosePedestrianReaction(FName EventId, float Distance, float Radius = 1800.0f);

	/** Builds a deterministic tapered funnel. OutTransforms is reused by the caller. */
	LIVEATNINE_API void BuildFunnelTransforms(int32 Count, float Radius, float Height, float Elapsed, float AngularSpeed, bool bFlying, bool bReduceMotion, TArray<FTransform>& OutTransforms);
}
