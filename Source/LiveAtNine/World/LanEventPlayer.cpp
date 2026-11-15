#include "World/LanEventPlayer.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/LanUiMotion.h"
#include "UObject/ConstructorHelpers.h"
#include "World/LanAmbientMotion.h"
#include "World/LanPedestrians.h"
#include "World/LanWorldMotion.h"

namespace
{
	const FName HurricaneId(TEXT("hurricane"));
	const FName FlyingId(TEXT("flying"));
	const FName RainId(TEXT("rain"));
	const FName FishRainId(TEXT("fishrain"));
	const FName FloodId(TEXT("flood"));
	const FName PigeonsId(TEXT("pigeons"));
	const FName CatParadeId(TEXT("catparade"));
	const FName TrafficId(TEXT("traffic"));
	const FName CrowdId(TEXT("crowd"));
	const FName BlackoutId(TEXT("blackout"));
	const FName SinkholeId(TEXT("sinkhole"));
	const FName UfoId(TEXT("ufo"));
	const FName GiantCatId(TEXT("giantcat"));
	const FName CatBeatId(TEXT("cat"));
	const FName ZoomPopBeatId(TEXT("zoompop"));
	const FName ExpertBeatId(TEXT("expert"));

	// "Cat on a roof": the cat sits on top of the Suburb shop (Tools/build_diorama.py, label ShopS). Keep in sync with that script.
	const FVector CatRoofXY(2120.0f, 560.0f, 0.0f);
	constexpr float CatRoofTopZ = 380.0f;
	constexpr float RoadDeckZ = 16.0f;

	float StableUnit(const int32 Index, const uint32 Salt)
	{
		uint32 Value = static_cast<uint32>(Index) * 1103515245u + Salt;
		Value ^= Value >> 13;
		Value *= 1274126177u;
		return static_cast<float>(Value & 0x00FFFFFFu) / 16777215.0f;
	}

	float WrapPositive(const float Value, const float Range)
	{
		return FMath::Fmod(FMath::Fmod(Value, Range) + Range, Range);
	}

	/** The tornado drifts along the avenue from west to east over the beat (local to the beat centre). */
	FVector FunnelPosition(const float Elapsed, const float Duration, const bool bReduceMotion)
	{
		if (bReduceMotion)
		{
			return FVector::ZeroVector;
		}
		const float Alpha = FMath::Clamp(Elapsed / FMath::Max(Duration, 0.1f), 0.0f, 1.0f);
		return FVector(FMath::Lerp(-1500.0f, 1500.0f, FMath::SmoothStep(0.0f, 1.0f, Alpha)), FMath::Sin(Elapsed * 0.9f) * 70.0f, 0.0f);
	}

	void BuildRainTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bFish, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float Width = FMath::Max(Radius * 2.2f, 1200.0f);
		const float Depth = FMath::Max(Radius * 1.6f, 900.0f);
		const float Height = FMath::Max(Radius * 1.1f, 700.0f);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float X = (StableUnit(Index, 0x1A2B3C4Du) - 0.5f) * Width;
			const float Y = (StableUnit(Index, 0x55667788u) - 0.5f) * Depth;
			const float Travel = MotionTime * FMath::Max(Speed, 0.25f) * (bFish ? 190.0f : 280.0f) + Index * (Height / FMath::Max(Count, 1));
			const float Z = 35.0f + WrapPositive(Height - Travel, Height);
			const float Wind = (Height - Z) * (bFish ? 0.10f : 0.16f);
			const FVector Location(X + Wind, Y + Wind * 0.25f, Z);
			const FVector Scale = bFish ? FVector(0.3f, 0.3f, 0.5f) : FVector(0.05f, 0.05f, 0.5f); // thin streaks (was 0.3 x 3.0: read as carrots up close)
			const FRotator Rotation = bReduceMotion ? FRotator::ZeroRotator : FRotator(-7.0f, StableUnit(Index, 0xBEEFu) * 360.0f, -4.0f);
			Out[Index] = FTransform(Rotation, Location, Scale);
		}
	}

	// One Meshy fish per instance (its long axis is local Y). Sizes are final world units (caller divides by PropScale).
	void BuildFishRain(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Fish)
	{
		Fish.Reset();
		Fish.SetNumUninitialized(FMath::Max(Count, 0));
		const float Width = FMath::Max(Radius * 2.2f, 1200.0f);
		const float Depth = FMath::Max(Radius * 1.6f, 900.0f);
		const float Height = FMath::Max(Radius * 1.1f, 700.0f);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float X = (StableUnit(Index, 0x1A2B3C4Du) - 0.5f) * Width;
			const float Y = (StableUnit(Index, 0x55667788u) - 0.5f) * Depth;
			const float Travel = MotionTime * FMath::Max(Speed, 0.25f) * 190.0f + Index * (Height / FMath::Max(Count, 1));
			const float Z = 35.0f + WrapPositive(Height - Travel, Height);
			const float Wind = (Height - Z) * 0.10f;
			const float Phase = StableUnit(Index, 0xF155u);
			const FVector Pos(X + Wind, Y + Wind * 0.25f, Z);
			// Fish tumble nose-down-ish while they fall and wriggle.
			const float Pitch = bReduceMotion ? 0.0f : -35.0f + FMath::Sin(MotionTime * 3.0f + Phase * 9.0f) * 30.0f;
			const float Yaw = StableUnit(Index, 0xBEEFu) * 360.0f + (bReduceMotion ? 0.0f : MotionTime * 40.0f);
			const float Roll = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 9.0f + Phase * 7.0f) * 28.0f;
			const FQuat Rot = FQuat(FRotator(Pitch, Yaw, Roll)) * FQuat(FRotator(0.0f, -90.0f, 0.0f)); // nose (+Y of the mesh) along the heading
			const float Size = 0.45f + 0.25f * StableUnit(Index, 0x5173u);
			Fish[Index] = FTransform(Rot, Pos, FVector(Size));
		}
	}

	void BuildFloodTransforms(const int32 Count, const float Radius, const float Elapsed, const float Duration, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		if (Out.Num() == 0)
		{
			return;
		}
		const float Alpha = bReduceMotion ? 1.0f : FMath::Clamp(Elapsed / FMath::Max(Duration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
		const float SlabRadius = FMath::Max(Radius, 300.0f);
		Out[0] = FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, 8.0f + Alpha * 24.0f), FVector(SlabRadius * 0.008f, SlabRadius * 0.006f, 0.08f));
		for (int32 Index = 1; Index < Out.Num(); ++Index)
		{
			const float Angle = StableUnit(Index, 0xB00Bu) * UE_TWO_PI;
			const float Ring = SlabRadius * (0.15f + 0.7f * StableUnit(Index, 0xC0DEu));
			const float Ripple = 1.0f + (bReduceMotion ? 0.25f : 0.35f * FMath::Sin(Elapsed * 2.0f + Index));
			Out[Index] = FTransform(FRotator::ZeroRotator, FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, 10.0f + Alpha * 24.0f), FVector(0.75f * Ripple, 0.75f * Ripple, 0.025f));
		}
	}

	constexpr int32 UfoBeamParts = 25; // 24 additive rings (overlap = a brighter, near-solid column) + the glow disc
	constexpr float PigeonSize = 0.6f; // uniform scale of the Meshy pigeon (190 uu wide at 1.0)

	/** Flock centre: back and forth along the avenue canyon (no building edge is closer than 350 uu to its axis), above the lamp tops. */
	FVector PigeonFlockCentre(const float Radius, const float Time, FVector& OutHeading)
	{
		const float R = FMath::Max(Radius, 300.0f);
		const float Sx = Time * 0.42f;
		const float Sy = Time * 0.63f;
		const FVector Centre(FMath::Sin(Sx) * R * 1.1f, FMath::Sin(Sy) * 45.0f, 480.0f + FMath::Sin(Time * 0.9f) * 50.0f);
		OutHeading = FVector(FMath::Cos(Sx) * 0.42f * R * 1.1f, FMath::Cos(Sy) * 0.63f * 45.0f, 0.0f).GetSafeNormal();
		if (OutHeading.IsNearlyZero())
		{
			OutHeading = FVector::XAxisVector;
		}
		return Centre;
	}

	/** One instance per bird. Sizes are final world units (caller divides by PropScale). */
	void BuildPigeonFlock(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Birds)
	{
		Birds.Reset();
		Birds.SetNumUninitialized(FMath::Max(Count, 0));
		const float Time = bReduceMotion ? 0.0f : Elapsed * FMath::Clamp(Speed, 0.5f, 2.0f);
		FVector Heading;
		const FVector Flock = PigeonFlockCentre(Radius, Time, Heading);
		const float FlockYaw = FMath::RadiansToDegrees(FMath::Atan2(Heading.Y, Heading.X));
		const float LengthSpread = FMath::Max(Radius * 0.9f, 300.0f);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Phase = StableUnit(Index, 0xFACEu) * UE_TWO_PI;
			// Stable slot inside a long thin cloud that thins out towards the tail, kept inside the avenue canyon (|y| < 140).
			const float Back = StableUnit(Index, 0xA11CEu);
			const FVector Slot(
				-Back * LengthSpread + (StableUnit(Index, 0x51u) - 0.5f) * 120.0f,
				(StableUnit(Index, 0xC0FFEEu) - 0.5f) * 220.0f,
				(StableUnit(Index, 0xB16u) - 0.5f) * 150.0f);
			const FVector Wander(FMath::Sin(Time * 1.3f + Phase) * 40.0f, FMath::Cos(Time * 1.1f + Phase * 1.7f) * 22.0f, FMath::Sin(Time * 2.1f + Phase) * 25.0f);
			const FQuat FlockRot(FRotator(0.0f, FlockYaw, 0.0f));
			const FVector Pos = Flock + FlockRot.RotateVector(Slot) + Wander;
			const float Flap = bReduceMotion ? 0.0f : FMath::Sin(Elapsed * 11.0f + Phase * 3.0f);
			const float Pitch = bReduceMotion ? 0.0f : FMath::Cos(Time * 2.1f + Phase) * 8.0f + Flap * 6.0f;
			const float Bank = bReduceMotion ? 0.0f : FMath::Sin(Time * 1.1f + Phase) * 14.0f + Flap * 10.0f;
			// The Meshy pigeon's nose points along local Y: turn it onto the flock heading.
			const FQuat Rot = FQuat(FRotator(Pitch, FlockYaw + FMath::Sin(Time * 1.3f + Phase) * 10.0f, Bank)) * FQuat(FRotator(0.0f, -90.0f, 0.0f));
			// Wings beat: the span (local X) breathes in and out and the body bobs.
			const float Span = PigeonSize * (1.0f + 0.14f * Flap);
			Birds[Index] = FTransform(Rot, Pos + FVector(0.0f, 0.0f, Flap * 9.0f), FVector(Span, PigeonSize, PigeonSize * (1.0f - 0.10f * Flap)));
		}
	}

	/** The march pieces are shrunk to street size by this factor in ApplyPattern (the taper below is carried in the same scale). */
	constexpr float CrowdWalkerScale = 0.38f;

	void BuildMarchTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float LineLength = FMath::Max(Radius * 2.0f, 900.0f);
		const float Spacing = LineLength / FMath::Max(Count, 1);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float X = WrapPositive(MotionTime * FMath::Max(Speed, 0.1f) * 110.0f + Index * Spacing + Radius, LineLength) - Radius;
			const float Lane = static_cast<float>((Index % 3) - 1) * 85.0f;
			const float Bob = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 4.0f + Index * 0.8f) * 7.0f;
			// The line wraps from one end to the other: shrink to nothing near the ends so the wrap is invisible instead of a 1000 uu teleport.
			const float EdgeDistance = FMath::Min(X + Radius, LineLength - (X + Radius));
			const float Taper = bReduceMotion ? 1.0f : FMath::Clamp(EdgeDistance / 120.0f, 0.0f, 1.0f);
			Out[Index] = FTransform(FRotator::ZeroRotator, FVector(X, Lane, Bob),
				FVector(Taper, Taper, Taper * (1.0f + (bReduceMotion ? 0.0f : 0.03f * FMath::Sin(MotionTime * 4.0f + Index)))));
		}
	}

	void BuildTrafficTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion,
		TArray<float>& OccupiedX, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		OccupiedX.Reset();
		OccupiedX.Reserve(FMath::Max(Count, 0));
		TArray<float> OtherLaneX;
		const float Spacing = 380.0f;
		const float LineLength = FMath::Max(FMath::Max(Radius * 2.0f, 760.0f), (Count - 1) * Spacing + Spacing);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float Lane = (Index & 1) == 0 ? -55.0f : 55.0f;
			const float Direction = Lane < 0.0f ? 1.0f : -1.0f;
			const float Base = -LineLength * 0.5f + Index * Spacing;
			float Candidate = WrapPositive(Base + Direction * MotionTime * FMath::Max(Speed, 0.1f) * 110.0f + LineLength * 0.5f, LineLength) - LineLength * 0.5f;
			// Each lane keeps its own occupancy (opposite directions pass each other freely). A blocked car (the parked van) is
			// hidden until clear instead of being pushed 380 uu ahead, which made it flicker back and forth every frame.
			TArray<float>& LaneOccupied = (Index & 1) == 0 ? OccupiedX : OtherLaneX;
			if (!LanWorldMotion::IsTrafficPositionClear(Candidate, Spacing, LaneOccupied))
			{
				Out[Index] = FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector::ZeroVector);
				continue;
			}

			LaneOccupied.Add(Candidate);
			const float Bob = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 4.0f + Index * 0.8f) * 4.0f;
			// The line wraps end to end: shrink to nothing near the ends so the wrap is not a visible teleport.
			const float EdgeDistance = LineLength * 0.5f - FMath::Abs(Candidate);
			const float Taper = bReduceMotion ? 1.0f : FMath::Clamp(EdgeDistance / 150.0f, 0.0f, 1.0f);
			// The Meshy taxi has its nose along local -X (cabin sits towards +X), so it must be turned 180 deg to drive towards +X.
			Out[Index] = FTransform(FRotator(0.0f, Direction > 0.0f ? 180.0f : 0.0f, 0.0f), FVector(Candidate, Lane, Bob), FVector(Taper));
		}
	}

	void BuildCatParadeTransforms(const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float LineLength = FMath::Max(Radius * 2.0f, 900.0f);
		const float Spacing = LineLength / FMath::Max(Count, 1);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float X = WrapPositive(MotionTime * FMath::Max(Speed, 0.1f) * 110.0f + Index * Spacing + Radius, LineLength) - Radius;
			const float Gait = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * UE_TWO_PI * 3.0f + Index * 0.7f);
			const bool bHop = StableUnit(Index, 0xCA7u) > 0.82f;
			const float Hop = bReduceMotion || !bHop ? 0.0f : FMath::Max(0.0f, FMath::Sin(MotionTime * UE_TWO_PI * 1.2f + Index)) * 20.0f;
			// Strictly upright: only a small yaw waddle (a pitch rock made the seated cats look like they were lying down).
			Out[Index] = FTransform(FRotator(0.0f, bReduceMotion ? 0.0f : Gait * 6.0f, 0.0f),
				FVector(X, (Index & 1) == 0 ? -35.0f : 35.0f, bReduceMotion ? 0.0f : Gait * 5.0f + Hop), FVector::OneVector);
		}
	}

	void BuildFizzTransforms(const int32 Count, const float Elapsed, const bool bReduceMotion, const bool bTeal, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float Burst = bReduceMotion ? 0.0f : FMath::Clamp((Elapsed - 0.65f) / 1.25f, 0.0f, 1.0f);
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float Phase = StableUnit(Index, bTeal ? 0x7EA1u : 0xF177u) * UE_TWO_PI;
			const float Radius = Burst * (35.0f + StableUnit(Index, 0xBEEFu) * 100.0f);
			const float Height = Burst * (180.0f + StableUnit(Index, 0xCAFEu) * 260.0f) - Burst * Burst * 420.0f;
			const FVector Location(FMath::Cos(Phase) * Radius, FMath::Sin(Phase) * Radius, 280.0f + Height);
			const float Size = Burst <= 0.0f ? 0.0f : 0.08f + StableUnit(Index, 0x51u) * 0.05f;
			Out[Index] = FTransform(FRotator::ZeroRotator, Location, FVector(Size));
		}
	}

	void BuildStompTransforms(const FName Id, const int32 Count, const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Out)
	{
		Out.Reset();
		Out.SetNumUninitialized(FMath::Max(Count, 0));
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed;
		if (Id == SinkholeId)
		{
			const FVector Scale(FMath::Max(Radius * 0.010f, 1.5f), FMath::Max(Radius * 0.010f, 1.5f), 0.12f);
			for (int32 Index = 0; Index < Out.Num(); ++Index)
			{
				const float Angle = Out.Num() > 1 ? static_cast<float>(Index) / static_cast<float>(Out.Num()) * UE_TWO_PI : 0.0f;
				const float Ring = Index == 0 ? 0.0f : Radius * 0.007f;
				// The pit opens on top of the deck (z 14 > deck top 12) and grows to full size: sinking below the deck made it invisible.
				const float Growth = bReduceMotion ? 1.0f : FMath::Clamp(Elapsed * FMath::Max(Speed, 0.1f) * 0.8f, 0.05f, 1.0f);
				const FVector Ringed = Index == 0 ? Scale : FVector(Scale.X * 1.15f, Scale.Y * 1.15f, 0.05f);
				Out[Index] = FTransform(FRotator::ZeroRotator, FVector(FMath::Cos(Angle) * Ring, FMath::Sin(Angle) * Ring, Index == 0 ? 16.0f : 14.0f), FVector(Ringed.X * Growth, Ringed.Y * Growth, Ringed.Z));
			}
			return;
		}

		const bool bGiantCat = Id == GiantCatId;
		const float Footfall = bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed * (bGiantCat ? 0.55f : 1.0f), 0.3f)));
		for (int32 Index = 0; Index < Out.Num(); ++Index)
		{
			const float Step = bGiantCat ? Footfall : (bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed, 1.0f))));
			const float Size = bGiantCat ? 1.9f : 1.0f; // giant: towers over the harbor containers (544 uu) at 2.2 x 1.9 x 190 = 790 uu, without filling the whole frame
			Out[Index] = FTransform(FRotator(0.0f, bGiantCat && !bReduceMotion ? FMath::Sin(MotionTime * 0.3f) * 4.0f : 0.0f, 0.0f), FVector(0.0f, 0.0f, Step * Radius * (bGiantCat ? 0.08f : 0.15f)), FVector(Size + Step * 0.12f, Size - Step * 0.08f, Size + Step * 0.20f));
		}
	}

	void BuildBeamTransforms(const float Radius, const float Speed, const float Elapsed, const bool bReduceMotion, TArray<FTransform>& Saucer, TArray<FTransform>& Beam)
	{
		Saucer.Reset();
		Saucer.SetNumUninitialized(1);
		const float MotionTime = bReduceMotion ? 0.0f : Elapsed * FMath::Max(Speed, 0.1f);
		const float Altitude = 620.0f; // saucer bottom (altitude - 133) is above the lamp tops (361); it hovers inside the avenue canyon (|y| < 260 < building fronts at 350)
		const FVector SaucerLocation(FMath::Sin(MotionTime * 0.45f) * Radius * 0.5f, FMath::Cos(MotionTime * 0.31f) * 50.0f, Altitude + FMath::Sin(MotionTime * 0.9f) * 25.0f);
		Saucer[0] = FTransform(FRotator(0.0f, bReduceMotion ? 0.0f : MotionTime * 12.0f, bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 0.7f) * 4.0f), SaucerLocation, FVector(0.85f, 0.85f, 0.85f)); // uniform (x2.2 prop scale = 355 uu wide): the Meshy saucer was squashed into a flat disc
		// Beam: a cone of thin rings widening towards the street plus a glow disc on the ground (a solid cylinder read as a pole).
		// Sizes are final world units (the caller divides by PropScale).
		Beam.Reset();
		Beam.SetNumUninitialized(UfoBeamParts);
		const int32 Rings = UfoBeamParts - 1;
		for (int32 Index = 0; Index < Rings; ++Index)
		{
			const float Alpha = (Index + 0.5f) / Rings; // 0 at the saucer, 1 at the street
			const float Wide = FMath::Lerp(120.0f, 340.0f, Alpha) + (bReduceMotion ? 0.0f : 14.0f * FMath::Sin(MotionTime * 4.0f + Index));
			const float Z = FMath::Lerp(SaucerLocation.Z - 125.0f, 30.0f, Alpha);
			Beam[Index] = FTransform(FRotator::ZeroRotator, FVector(SaucerLocation.X, SaucerLocation.Y, Z), FVector(Wide * 0.01f, Wide * 0.01f, 0.16f));
		}
		Beam[Rings] = FTransform(FRotator::ZeroRotator, FVector(SaucerLocation.X, SaucerLocation.Y, 26.0f), FVector(4.2f, 4.2f, 0.06f));
	}
}

ALanEventPlayer::ALanEventPlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ToyMat(TEXT("/Game/_Game/Core/Materials/M_Toy.M_Toy"));
	if (ToyMat.Succeeded())
	{
		ToneMaterial = ToyMat.Object;
	}
	FrameTransforms.Reserve(512);
	AuxTransforms.Reserve(6);
	FizzTransforms.Reserve(20);
	FizzAltTransforms.Reserve(20);
	TrafficOccupiedX.Reserve(64);

	// Same x as the district hotspots / buildings of the diorama (Tools/build_diorama.py): an event must play over its own district.
	DistrictCenters.Add(TEXT("Harbor"), FVector(-2400.0f, 0.0f, 0.0f));
	DistrictCenters.Add(TEXT("Downtown"), FVector::ZeroVector);
	DistrictCenters.Add(TEXT("Suburb"), FVector(2400.0f, 0.0f, 0.0f));
}

void ALanEventPlayer::PlayBeat(const FLanEventRow& Row, const ETone Tone, const int32 BeatIndex)
{
	StopAll();

	ActiveRow = Row;
	ActivePattern = Row.Pattern;
	ActiveBeatIndex = BeatIndex;
	ActiveElapsed = 0.0f;
	ActiveCount = FMath::Clamp(Row.Id == RainId ? Row.Count * 3 : (Row.Id == HurricaneId ? Row.Count * 3 : Row.Count), 0, 512); // rain: 3x the CSV count of (now shorter) streaks
	ActiveDarkCount = Row.Id == HurricaneId && ActiveCount > 0 ? FMath::Min(6, FMath::Max(1, ActiveCount / 12)) : 0;
	ActivePrimaryCount = ActiveCount - ActiveDarkCount;
	ActiveAuxCount = ActiveDarkCount;
	ActiveFizzCount = 0;
	ActiveFizzAltCount = 0;
	ActiveShapeScale = 1.0f;
	ActiveMeshNormalize = 1.0f;
	bool bCatSit = false;
	ActiveFizzAltPool = nullptr;
	if (Row.Id == PigeonsId)
	{
		ActiveCount = FMath::Min(ActiveCount + ActiveCount / 2, 100); // a swarm: 1.5x the CSV count, one Meshy pigeon each
		ActivePrimaryCount = ActiveCount;
		ActiveAuxCount = 0;
	}
	else if (Row.Id == FishRainId)
	{
		ActivePrimaryCount = ActiveCount; // one Meshy fish each
		ActiveAuxCount = 0;
	}
	else if (Row.Id == CrowdId)
	{
		// Rigged walkers take the first capped pieces; the rest retain the six-kind ISM fallback.
		bCrowdProps = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/pw_man_suit/StaticMeshes/pw_man_suit.pw_man_suit")) != nullptr;
		EnsureCrowdWalkers();
		CrowdStaticCounts.Init(0, 6);
		for (int32 Index = 0; Index < ActiveCount; ++Index)
		{
			const bool bRigged = CrowdWalkerReady.IsValidIndex(Index) && CrowdWalkerReady[Index] != 0;
			if (!bRigged)
			{
				CrowdStaticCounts[bCrowdProps ? Index % 6 : 0]++;
			}
		}
		ActivePrimaryCount = CrowdStaticCounts[0];
		ActiveAuxCount = bCrowdProps ? CrowdStaticCounts[1] : 0;
	}
	else if (Row.Id == FlyingId)
	{
		bFlyingProps = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/fl_crate/StaticMeshes/fl_crate.fl_crate")) != nullptr;
		if (bFlyingProps)
		{
			// Six Tripo props in rotation: crate, armchair, bicycle, umbrella, cone, bin (piece i is kind i % 6).
			ActivePrimaryCount = (ActiveCount + 5) / 6;
			ActiveAuxCount = (ActiveCount + 4) / 6;
		}
		else
		{
			ActiveAuxCount = (ActiveCount + 2) / 3; // fallback: every third piece is a barrel (cylinder pool), the rest crates/planks (cube pool)
			ActivePrimaryCount = ActiveCount - ActiveAuxCount;
		}
	}
	ActiveAuxPool = nullptr;
	HideExtraPools();
	bFlyingProps = bFlyingProps && Row.Id == FlyingId;
	bCrowdProps = bCrowdProps && Row.Id == CrowdId;
	bFloodProps = false;
	ActiveCenter = FVector::ZeroVector;
	if (const FVector* DistrictCenter = DistrictCenters.Find(Row.District))
	{
		ActiveCenter = *DistrictCenter;
	}
	if (Row.Id == CatBeatId)
	{
		ActiveCenter = CatRoofXY;
	}

	const FName RequestedKey = Row.Mesh;
	UStaticMesh* Mesh = ResolveMesh(RequestedKey);
	const TSoftObjectPtr<UStaticMesh>* RequestedMesh = MeshByKey.Find(RequestedKey);
	FName PoolKey = RequestedMesh && !RequestedMesh->IsNull() ? RequestedKey : NAME_None;
	bool bImportedEventMesh = false;
	// Composite props are built from engine primitives: the mapped placeholder mesh would read as a bare sphere / cube / cylinder.
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Row.Id == PigeonsId || Row.Id == FishRainId)
	{
		const TCHAR* Kind = Row.Id == PigeonsId ? TEXT("pigeon") : TEXT("fish");
		UStaticMesh* Meshy = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Meshy/city_%s/StaticMeshes/city_%s.city_%s"), Kind, Kind, Kind));
		PoolKey = Meshy ? FName(Row.Id == PigeonsId ? TEXT("__pigeon_mesh") : TEXT("__fish_mesh")) : FName(TEXT("__body_sphere"));
		Mesh = Meshy ? Meshy : Sphere;
	}
	else if (Row.Id == CrowdId && bCrowdProps)
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/pw_man_suit/StaticMeshes/pw_man_suit.pw_man_suit"));
		PoolKey = FName(TEXT("__crowd_pw_man_suit"));
		bImportedEventMesh = Mesh != nullptr;
		if (!Mesh)
		{
			bCrowdProps = false;
			Mesh = ResolveMesh(RequestedKey);
		}
	}
	else if (Row.Id == FlyingId)
	{
		UStaticMesh* Crate = bFlyingProps ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/fl_crate/StaticMeshes/fl_crate.fl_crate")) : nullptr;
		PoolKey = Crate ? FName(TEXT("__fly_fl_crate")) : FName(TEXT("__junk_cube"));
		Mesh = Crate ? Crate : Cube;
		bImportedEventMesh = Crate != nullptr;
	}
	else if (Row.Id == CatBeatId || Row.Id == CatParadeId || Row.Id == GiantCatId)
	{
		// Upright sitting cat (same model as the roof cats): the Tripo walking cat reads as a flat, horizontal animal from the high camera.
		if (UStaticMesh* CatSit = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Meshy/toy_cat_sit/StaticMeshes/toy_cat_sit.toy_cat_sit")))
		{
			Mesh = CatSit;
			PoolKey = FName(TEXT("__toy_cat_sit"));
			// not flagged imported: it takes the tone material so the colour can be set below
			bCatSit = true;
			const FBoxSphereBounds SitBounds = CatSit->GetBounds();
			ActiveMeshNormalize = 0.5f * 190.0f / FMath::Max(SitBounds.BoxExtent.GetMax() * 2.0f, 1.0f); // 0.8: smaller now the base plate is gone; keeps the 190 uu footprint the walking cat was tuned for
			if (Row.Id == GiantCatId) { ActiveMeshNormalize *= 0.6f; } // the seated model is taller than the walking one: keep the giant inside the frame
		}
		else if (UStaticMesh* CatWalk = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/cat_walk/StaticMeshes/cat_walk.cat_walk")))
		{
			Mesh = CatWalk;
			PoolKey = FName(TEXT("__tripo_cat_walk"));
			bImportedEventMesh = true;
		}
	}
	else if (Row.Id == ZoomPopBeatId)
	{
		if (UStaticMesh* SodaCan = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/soda_can/StaticMeshes/soda_can.soda_can")))
		{
			Mesh = SodaCan;
			PoolKey = FName(TEXT("__tripo_soda_can"));
			bImportedEventMesh = true;
		}
		ActiveAuxCount = 20;
		ActiveFizzCount = 20;
		ActiveFizzAltCount = 20;
	}
	ActivePool = EnsurePool(PoolKey, Mesh);
	if (!ActivePool)
	{
		HideCrowdWalkers();
		return;
	}

	// The Meshy / toy meshes have a centred pivot: lift the ones that stand on the street so they do not sink into the deck.
	ActiveMeshLift = 0.0f;
	ActiveGroundZ = Row.Id == CatBeatId ? CatRoofTopZ : RoadDeckZ;
	if (Row.Id == TrafficId || Row.Id == CrowdId || Row.Id == CatBeatId || Row.Id == CatParadeId || Row.Id == GiantCatId || Row.Id == ZoomPopBeatId || Row.Id == ExpertBeatId)
	{
		const FBoxSphereBounds MeshBounds = Mesh->GetBounds();
		ActiveMeshLift = MeshBounds.BoxExtent.Z - MeshBounds.Origin.Z;
		if (Row.Id == CatBeatId)
		{
			const float CatLength = FMath::Max(MeshBounds.BoxExtent.X * 2.0f, MeshBounds.BoxExtent.Y * 2.0f);
			ActiveShapeScale = 46.0f / FMath::Max(CatLength * PropScale, 1.0f);
		}
		if (Row.Id == ZoomPopBeatId)
		{
			ActiveShapeScale = 600.0f / FMath::Max(MeshBounds.BoxExtent.Z * 2.0f * PropScale, 1.0f);
		}
	}
	if (Row.Id == HurricaneId && !LanMotion::ReduceMotion())
	{
		GatherLiftables();
	}

	ActivePool->ClearInstances();
	ActivePool->SetVisibility(true);
	if (!bImportedEventMesh)
	{
		ApplyToneTint(ActivePool, Tone);
	}
	if (Row.Id == HurricaneId)
	{
		// Storm clouds read grey whatever the tone: keep only a hint of the tone colour.
		SetPoolTint(ActivePool, FLinearColor(0.085f, 0.08f, 0.095f, 1.0f));
	}
	else if (Row.Id == PigeonsId && Mesh != Sphere)
	{
		ApplyMeshyMaterial(ActivePool, TEXT("pigeon"));
	}
	else if (Row.Id == FishRainId && Mesh != Sphere)
	{
		ApplyMeshyMaterial(ActivePool, TEXT("fish"));
	}
	else if (Row.Id == FlyingId)
	{
		if (bFlyingProps)
		{
			ApplyTripoMaterial(ActivePool, TEXT("fl_crate"));
		}
		else
		{
			SetPoolTint(ActivePool, FLinearColor(0.34f, 0.17f, 0.07f, 1.0f)); // crates and planks
		}
	}
	else if (Row.Id == RainId)
	{
		SetPoolTint(ActivePool, FLinearColor(0.60f, 0.78f, 0.96f, 1.0f));
	}
	else if (Row.Id == UfoId)
	{
		SetPoolTint(ActivePool, FLinearColor(0.16f, 0.78f, 0.90f, 1.0f)); // a bright teal saucer whatever the tone: it was a flat salmon blob
	}
	else if (Row.Id == FloodId)
	{
		SetPoolTint(ActivePool, FLinearColor(0.10f, 0.42f, 0.85f, 1.0f)); // water is blue whatever the tone
	}
	else if (Row.Id == SinkholeId)
	{
		SetPoolTint(ActivePool, FLinearColor(0.13f, 0.10f, 0.17f, 1.0f)); // a dark pit
	}
	else if (Row.Id == ZoomPopBeatId)
	{
		SetPoolTint(ActivePool, FLinearColor(1.0f, 0.56f, 0.72f, 1.0f));
	}
	if (Row.Id == CatBeatId)
	{
		ActiveMeshNormalize = 1.0f; // the single cat is sized from the mesh bounds above
	}
	if ((Row.Id == CatBeatId || Row.Id == CatParadeId || Row.Id == GiantCatId) && !bCatSit)
	{
		ApplyTripoMaterial(ActivePool, TEXT("cat_walk"));
	}
	else if (bCatSit)
	{
		SetPoolTint(ActivePool, FLinearColor(0.62f, 0.30f, 0.09f, 1.0f)); // tabby brown, like the roof cats
	}
	else if (Row.Id == ZoomPopBeatId && bImportedEventMesh)
	{
		ApplyTripoMaterial(ActivePool, TEXT("soda_can"));
	}
	else if (Row.Id == CrowdId && bCrowdProps)
	{
		ApplyTripoMaterial(ActivePool, TEXT("pw_man_suit"));
	}
	for (int32 Index = 0; Index < ActivePrimaryCount; ++Index)
	{
		ActivePool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, LanMotion::ReduceMotion() ? FVector(PropScale) : FVector::ZeroVector));
	}

	FName AuxKey = NAME_None;
	UStaticMesh* AuxMesh = nullptr;
	FLinearColor AuxTint = FLinearColor::White;
	if (Row.Id == UfoId)
	{
		AuxKey = FName(TEXT("__ufo_beam"));
		AuxMesh = Cylinder;
		AuxTint = FLinearColor(1.0f, 0.94f, 0.55f, 1.0f);
		ActiveAuxCount = UfoBeamParts;
	}
	else if (Row.Id == SinkholeId)
	{
		AuxKey = FName(TEXT("__sink_rim"));
		AuxMesh = Cylinder;
		AuxTint = FLinearColor(1.0f, 0.55f, 0.18f, 1.0f);
		ActiveAuxCount = 1;
	}
	else if (Row.Id == HurricaneId && ActiveDarkCount > 0)
	{
		AuxKey = FName(TEXT("__hurricane_base"));
		AuxMesh = Mesh;
		AuxTint = FLinearColor(0.40f, 0.29f, 0.19f, 1.0f); // dust ring at the foot of the funnel
	}
	else if (Row.Id == CrowdId && bCrowdProps)
	{
		AuxMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/pw_woman_dress/StaticMeshes/pw_woman_dress.pw_woman_dress"));
		AuxKey = FName(TEXT("__crowd_pw_woman_dress"));
		if (!AuxMesh)
		{
			bCrowdProps = false;
		}
	}
	else if (Row.Id == FlyingId)
	{
		AuxMesh = bFlyingProps ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/_Game/ThirdParty/Tripo/fl_armchair/StaticMeshes/fl_armchair.fl_armchair")) : nullptr;
		AuxKey = AuxMesh ? FName(TEXT("__fly_fl_armchair")) : FName(TEXT("__junk_barrel"));
		if (!AuxMesh)
		{
			AuxMesh = Cylinder;
			bFlyingProps = false;
		}
		AuxTint = FLinearColor(0.60f, 0.12f, 0.09f, 1.0f);
	}
	else if (Row.Id == ZoomPopBeatId)
	{
		AuxKey = FName(TEXT("__zoom_fizz_pink"));
		AuxMesh = Sphere;
		AuxTint = FLinearColor(1.0f, 0.56f, 0.72f, 1.0f);
	}
	if (AuxMesh && ActiveAuxCount > 0)
	{
		ActiveAuxPool = EnsurePool(AuxKey, AuxMesh);
		if (ActiveAuxPool)
		{
			ActiveAuxPool->ClearInstances();
			ApplyToneTint(ActiveAuxPool, Tone);
			SetPoolTint(ActiveAuxPool, AuxTint);
			if (Row.Id == FlyingId && bFlyingProps)
			{
				ApplyTripoMaterial(ActiveAuxPool, TEXT("fl_armchair"));
			}
			if (Row.Id == CrowdId && bCrowdProps)
			{
				ApplyTripoMaterial(ActiveAuxPool, TEXT("pw_woman_dress"));
			}
			if (Row.Id == UfoId)
			{
				if (UMaterialInterface* Beam = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_Beam.M_Beam")))
				{
					ActiveAuxPool->SetMaterial(0, Beam); // additive: the stacked rings blend into a soft glowing column
				}
			}
			for (int32 Index = 0; Index < ActiveAuxCount; ++Index)
			{
				ActiveAuxPool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, LanMotion::ReduceMotion() ? FVector(PropScale) : FVector::ZeroVector));
			}
			ActiveAuxPool->SetVisibility(true);
		}
	}
	if (Row.Id == ZoomPopBeatId && ActiveFizzAltCount > 0)
	{
		ActiveFizzAltPool = EnsurePool(FName(TEXT("__zoom_fizz_teal")), Sphere);
		if (ActiveFizzAltPool)
		{
			ActiveFizzAltPool->ClearInstances();
			ApplyToneTint(ActiveFizzAltPool, Tone);
			SetPoolTint(ActiveFizzAltPool, FLinearColor(0.56f, 0.90f, 0.84f, 1.0f));
			for (int32 Index = 0; Index < ActiveFizzAltCount; ++Index)
			{
				ActiveFizzAltPool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, FVector::ZeroVector));
			}
			ActiveFizzAltPool->SetVisibility(true);
		}
	}
	if (bFlyingProps || bCrowdProps || Row.Id == FloodId)
	{
		static const TCHAR* FlyKinds[] = { TEXT("fl_bicycle"), TEXT("fl_umbrella"), TEXT("fl_cone"), TEXT("fl_bin") };
		static const TCHAR* CrowdKinds[] = { TEXT("pw_kid"), TEXT("pw_elder"), TEXT("pw_teen"), TEXT("pw_woman_bags") };
		static const TCHAR* FloodKinds[] = { TEXT("fl_duck"), TEXT("fl_boat") };
		const bool bFlood = Row.Id == FloodId;
		const int32 KindCount = bFlood ? 2 : 4;
		ExtraTransforms.SetNum(KindCount);
		for (int32 Kind = 0; Kind < KindCount; ++Kind)
		{
			const TCHAR* Name = bFlood ? FloodKinds[Kind] : (bCrowdProps ? CrowdKinds[Kind] : FlyKinds[Kind]);
			UStaticMesh* ExtraMesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/StaticMeshes/%s.%s"), Name, Name, Name));
			UInstancedStaticMeshComponent* ExtraPool = ExtraMesh ? EnsurePool(FName(*FString::Printf(TEXT("__fly_%s"), Name)), ExtraMesh) : nullptr;
			ExtraPools.Add(ExtraPool);
			if (!ExtraPool)
			{
				continue;
			}
			ExtraPool->ClearInstances();
			ApplyTripoMaterial(ExtraPool, Name);
			const int32 Instances = bFlood ? (Kind == 0 ? 5 : 2)
				: (CrowdStaticCounts.IsValidIndex(Kind + 2) ? CrowdStaticCounts[Kind + 2] : (ActiveCount - (Kind + 2) + 5) / 6);
			for (int32 Index = 0; Index < Instances; ++Index)
			{
				ExtraPool->AddInstance(FTransform(FRotator::ZeroRotator, ActiveCenter, FVector::ZeroVector));
			}
			ExtraPool->SetVisibility(true);
		}
		bFloodProps = bFlood;
	}
	SetPedestrianFocus(true);

	if (ActiveRow.Duration <= 0.0f)
	{
		HideExtraPools();
		HideCrowdWalkers();
		SetPedestrianFocus(false);
		ActivePool->SetVisibility(false);
		if (ActiveAuxPool)
		{
			ActiveAuxPool->SetVisibility(false);
		}
		if (ActiveFizzAltPool)
		{
			ActiveFizzAltPool->SetVisibility(false);
		}
		ActivePool = nullptr;
		ActiveAuxPool = nullptr;
		ActiveFizzAltPool = nullptr;
		ActiveBeatIndex = INDEX_NONE;
		OnBeatFinished.Broadcast(BeatIndex);
		return;
	}

	bBeatActive = true;
	SetActorTickEnabled(true);
}

void ALanEventPlayer::HideExtraPools()
{
	for (UInstancedStaticMeshComponent* Pool : ExtraPools)
	{
		if (Pool)
		{
			Pool->SetVisibility(false);
		}
	}
	ExtraPools.Reset();
	bFloodProps = false;
}

void ALanEventPlayer::EnsureCrowdWalkers()
{
	const int32 WalkerCount = LanWorldMotion::CrowdWalkerCount(ActiveCount);
	CrowdWalkers.SetNum(WalkerCount);
	CrowdWalkerReady.SetNumZeroed(WalkerCount);
	CrowdWalkerYaw.SetNumZeroed(WalkerCount);
	for (int32 Index = 0; Index < WalkerCount; ++Index)
	{
		USkeletalMeshComponent* Walker = CrowdWalkers[Index].Get();
		if (!Walker)
		{
			const FName ComponentName = *FString::Printf(TEXT("CrowdWalker_%d"), Index);
			Walker = NewObject<USkeletalMeshComponent>(this, ComponentName);
			if (!Walker)
			{
				continue;
			}
			Walker->RegisterComponent();
			Walker->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
			CrowdWalkers[Index] = Walker;
		}

		const bool bConfigured = ULanPedestriansComponent::ConfigureWalker(
			Walker, LanWorldMotion::CrowdWalkerKey(Index % 6), StableUnit(Index, 0xC70Du) * 2.37f);
		CrowdWalkerReady[Index] = bConfigured ? 1 : 0;
		Walker->SetVisibility(false); // shown by the first ApplyPattern frame, once placed: no one-frame pop at the default location
		Walker->SetComponentTickEnabled(bConfigured);
		if (!bConfigured)
		{
			Walker->SetPlayRate(0.0f);
		}
	}
}

void ALanEventPlayer::HideCrowdWalkers()
{
	for (USkeletalMeshComponent* Walker : CrowdWalkers)
	{
		if (Walker)
		{
			Walker->SetVisibility(false);
			Walker->SetComponentTickEnabled(false);
			Walker->SetPlayRate(0.0f);
		}
	}
}

void ALanEventPlayer::DimWorldLights(const float Factor)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (DimmedLights.Num() == 0)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			TInlineComponentArray<ULightComponent*> Lights;
			It->GetComponents(Lights);
			for (ULightComponent* Light : Lights)
			{
				if (Light && (Light->IsA<UDirectionalLightComponent>() || Light->IsA<USkyLightComponent>()))
				{
					DimmedLights.Add(Light, Light->Intensity);
				}
			}
		}
	}
	for (const TPair<TWeakObjectPtr<ULightComponent>, float>& Pair : DimmedLights)
	{
		if (ULightComponent* Light = Pair.Key.Get())
		{
			Light->SetIntensity(Pair.Value * Factor);
		}
	}
}

void ALanEventPlayer::RestoreWorldLights()
{
	for (const TPair<TWeakObjectPtr<ULightComponent>, float>& Pair : DimmedLights)
	{
		if (ULightComponent* Light = Pair.Key.Get())
		{
			Light->SetIntensity(Pair.Value);
		}
	}
	DimmedLights.Reset();
}

void ALanEventPlayer::StopAll()
{
	RestoreWorldLights();
	HideExtraPools();
	HideCrowdWalkers();
	SetPedestrianFocus(false);
	RestoreLift();
	bBeatActive = false;
	SetActorTickEnabled(false);
	ActiveBeatIndex = INDEX_NONE;
	ActivePool = nullptr;
	ActiveAuxPool = nullptr;
	ActiveFizzAltPool = nullptr;

	for (TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : Pools)
	{
		if (Pair.Value)
		{
			Pair.Value->SetVisibility(false);
		}
	}
}

bool ALanEventPlayer::GetDistrictCenter(const FName District, FVector& Out) const
{
	if (const FVector* Center = DistrictCenters.Find(District))
	{
		Out = *Center;
		return true;
	}

	// Rows with District "Any" (rain, flying objects...) play at the origin (see ActiveCenter): focus the camera there too,
	// otherwise it stays on the previous beat's district and the effect is out of frame.
	Out = FVector::ZeroVector;
	return true;
}

void ALanEventPlayer::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBeatActive || !ActivePool)
	{
		return;
	}

	ActiveElapsed += DeltaSeconds;
	const float Duration = FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER);
	if (ActiveElapsed >= Duration)
	{
		ActiveElapsed = Duration;
	}

	UpdatePattern();
	ApplyCameraShake();

	if (ActiveElapsed >= Duration)
	{
		const int32 FinishedBeat = ActiveBeatIndex;
		RestoreWorldLights();
		HideExtraPools();
		HideCrowdWalkers();
		SetPedestrianFocus(false);
		RestoreLift();
		ActivePool->SetVisibility(false);
		if (ActiveAuxPool)
		{
			ActiveAuxPool->SetVisibility(false);
		}
		if (ActiveFizzAltPool)
		{
			ActiveFizzAltPool->SetVisibility(false);
		}
		ActivePool = nullptr;
		ActiveAuxPool = nullptr;
		ActiveFizzAltPool = nullptr;
		ActiveBeatIndex = INDEX_NONE;
		bBeatActive = false;
		SetActorTickEnabled(false);
		OnBeatFinished.Broadcast(FinishedBeat);
	}
}

UInstancedStaticMeshComponent* ALanEventPlayer::EnsurePool(const FName PoolKey, UStaticMesh* Mesh)
{
	if (!Mesh)
	{
		return nullptr;
	}

	if (TObjectPtr<UInstancedStaticMeshComponent>* Existing = Pools.Find(PoolKey))
	{
		return Existing->Get();
	}

	const FName ComponentName = *FString::Printf(TEXT("EventPool_%s"), *PoolKey.ToString());
	UInstancedStaticMeshComponent* Pool = NewObject<UInstancedStaticMeshComponent>(this, ComponentName);
	Pool->SetupAttachment(SceneRoot);
	Pool->SetStaticMesh(Mesh);
	Pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pool->SetMobility(EComponentMobility::Movable);
	Pool->RegisterComponent();
	Pool->SetVisibility(false);
	Pools.Add(PoolKey, Pool);
	return Pool;
}

UStaticMesh* ALanEventPlayer::ResolveMesh(const FName MeshKey) const
{
	if (const TSoftObjectPtr<UStaticMesh>* SoftMesh = MeshByKey.Find(MeshKey))
	{
		if (UStaticMesh* Mesh = SoftMesh->LoadSynchronous())
		{
			return Mesh;
		}
	}

	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

void ALanEventPlayer::ApplyToneTint(UInstancedStaticMeshComponent* Pool, const ETone Tone) const
{
	if (!Pool)
	{
		return;
	}

	UMaterialInterface* BaseMaterial = ToneMaterial ? ToneMaterial.Get() : Pool->GetMaterial(0);
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Pool);
		Material->SetVectorParameterValue(TEXT("Tint"), ToneColor(Tone));
		Pool->SetMaterial(0, Material);
	}
}

void ALanEventPlayer::UnscaleProps(TArray<FTransform>& Transforms) const
{
	const float Inverse = 1.0f / FMath::Max(PropScale, 0.01f);
	for (FTransform& Transform : Transforms)
	{
		Transform.SetScale3D(Transform.GetScale3D() * Inverse);
	}
}

void ALanEventPlayer::SetPoolTint(UInstancedStaticMeshComponent* Pool, const FLinearColor& Color) const
{
	if (Pool)
	{
		if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Pool->GetMaterial(0)))
		{
			Material->SetVectorParameterValue(TEXT("Tint"), Color);
		}
	}
}

void ALanEventPlayer::ApplyTransforms(UInstancedStaticMeshComponent* Pool, const TArray<FTransform>& Transforms, const float EventScale, const bool bMarkRenderStateDirty, const bool bApplyMeshLift) const
{
	if (!Pool)
	{
		return;
	}

	const int32 Count = FMath::Min(Pool->GetInstanceCount(), Transforms.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTransform Transform = Transforms[Index];
		Transform.SetTranslation(Transform.GetTranslation() + ActiveCenter);
		Transform.SetScale3D(Transform.GetScale3D() * (PropScale * EventScale * ActiveMeshNormalize));
		if (bApplyMeshLift && !FMath::IsNearlyZero(ActiveMeshLift))
		{
			Transform.AddToTranslation(FVector(0.0f, 0.0f, ActiveGroundZ + ActiveMeshLift * Transform.GetScale3D().Z));
		}
		Pool->UpdateInstanceTransform(Index, Transform, false, false, true);
	}
	if (bMarkRenderStateDirty)
	{
		Pool->MarkRenderStateDirty();
	}
}

FLinearColor ALanEventPlayer::ToneColor(const ETone Tone)
{
	switch (Tone)
	{
	case ETone::Cute:
		return FLinearColor(1.0f, 0.559f, 0.718f);
	case ETone::Outrage:
		return FLinearColor(1.0f, 0.541f, 0.235f);
	case ETone::Humor:
		return FLinearColor(1.0f, 0.949f, 0.478f);
	case ETone::Fear:
	default:
		return FLinearColor(1.0f, 0.353f, 0.235f);
	}
}

void ALanEventPlayer::UpdatePattern()
{
	if (!ActivePool)
	{
		return;
	}

	const float Alpha = FMath::Clamp(ActiveElapsed / FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
	const bool bReduceMotion = LanMotion::ReduceMotion();
	const float Speed = bReduceMotion ? 0.0f : ActiveRow.Speed;
	const float Radius = FMath::Max(ActiveRow.Radius, 0.0f);
	const float MotionTime = bReduceMotion ? 0.0f : ActiveElapsed;
	const float EnvelopeTransition = (ActiveRow.Id == HurricaneId || ActiveRow.Id == FlyingId) ? ActiveRow.Duration * 0.15f : 0.25f;
	const float EventScale = bReduceMotion ? 1.0f : LanWorldMotion::EventScaleEnvelope(ActiveElapsed, ActiveRow.Duration, EnvelopeTransition);
	const float PatternAlpha = bReduceMotion ? 0.0f : Alpha;

	if (ActiveRow.Id == BlackoutId)
	{
		const float Flicker = FMath::Sin(MotionTime * FMath::Max(ActiveRow.Speed, 0.1f) * 7.1f + FMath::Sin(MotionTime * 2.3f) * 1.9f)
			+ 0.35f * FMath::Sin(MotionTime * 17.7f + 0.7f);
		ActivePool->SetVisibility(bReduceMotion || Flicker > 0.0f);
		// The event has no props: the blackout IS the light. Dim the sun and sky, flickering back on (steady dim with reduced motion).
		DimWorldLights(bReduceMotion ? 0.18f : (Flicker > 0.0f ? 0.7f : 0.12f));
	}
	else
	{
		ActivePool->SetVisibility(true);
	}

	if (ActiveRow.Id == HurricaneId || ActiveRow.Id == FlyingId)
	{
		LanWorldMotion::BuildFunnelTransforms(ActiveCount, Radius, ActiveRow.Id == FlyingId ? 1100.0f : 1500.0f, MotionTime, Speed, ActiveRow.Id == FlyingId, bReduceMotion, FrameTransforms);
			if (ActiveRow.Id == HurricaneId)
			{
				// Three times the lumps at 50% size: a granular, turbulent funnel instead of a few big bubbles.
				for (FTransform& Lump : FrameTransforms)
				{
					Lump.SetScale3D(Lump.GetScale3D() * FVector(0.9f, 0.9f, 0.28f)); // flat discs stacked along the cone read as cloud layers, not a caterpillar of balls
				}
			}
		if (ActiveRow.Id == HurricaneId && ActiveCount > 0)
		{
			const int32 DustCount = FMath::Min(6, FMath::Max(1, ActiveCount / 12));
			const FVector DustOrigin(
				FMath::Sin(MotionTime * 0.55f) * Radius * 0.18f,
				FMath::Cos(MotionTime * 0.43f) * Radius * 0.13f,
				8.0f);
			for (int32 Index = 0; Index < DustCount; ++Index)
			{
				const float Angle = static_cast<float>(Index) / static_cast<float>(DustCount) * UE_TWO_PI + MotionTime * 0.8f;
				FrameTransforms[Index] = FTransform(FRotator::ZeroRotator, DustOrigin + FVector(FMath::Cos(Angle) * Radius * 0.38f, FMath::Sin(Angle) * Radius * 0.38f, 0.0f), FVector(2.8f, 2.8f, 0.15f));
			}
		}
		if (ActiveRow.Id == HurricaneId && ActiveCount > 0)
		{
			// Dark cloud deck on top of the funnel: the last few lumps become wide flat clouds (a tornado hangs from a storm cloud).
			const int32 Deck = FMath::Min(5, FMath::Max(ActiveCount - ActiveDarkCount, 0));
			for (int32 Index = 0; Index < Deck; ++Index)
			{
				const float Angle = static_cast<float>(Index) / static_cast<float>(Deck) * UE_TWO_PI + MotionTime * 0.35f;
				FrameTransforms[ActiveCount - 1 - Index] = FTransform(FRotator(0.0f, FMath::RadiansToDegrees(Angle), 0.0f),
					FVector(FMath::Cos(Angle) * Radius * 0.34f, FMath::Sin(Angle) * Radius * 0.34f, 1500.0f + 45.0f * (Index % 2)), FVector(2.6f, 2.6f, 0.9f));
			}
			// The whole funnel travels down the avenue and picks up what is next to it.
			const FVector Funnel = FunnelPosition(ActiveElapsed, ActiveRow.Duration, bReduceMotion);
			for (FTransform& Lump : FrameTransforms)
			{
				Lump.AddToTranslation(Funnel);
			}
			UpdateLift(Funnel + ActiveCenter, EventScale);
		}
	}
	else if (ActiveRow.Id == FishRainId)
	{
		BuildFishRain(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
		UnscaleProps(FrameTransforms);
	}
	else if (ActiveRow.Id == RainId)
	{
		BuildRainTransforms(ActiveCount, Radius, Speed, MotionTime, false, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == FloodId)
	{
		BuildFloodTransforms(ActiveCount, Radius, MotionTime, ActiveRow.Duration, bReduceMotion, FrameTransforms);
	}
	else if (ActiveRow.Id == PigeonsId)
	{
		BuildPigeonFlock(ActiveCount, Radius, Speed, ActiveElapsed, bReduceMotion, FrameTransforms);
		UnscaleProps(FrameTransforms);
	}
	else if (ActiveRow.Id == TrafficId)
	{
		BuildTrafficTransforms(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, TrafficOccupiedX, FrameTransforms);
		for (FTransform& Car : FrameTransforms)
		{
			Car.SetScale3D(Car.GetScale3D() * 0.45f);
			// 115 uu hid 6 of 8 cars (people everywhere on the avenue); a car at 0.45 scale only needs about half of that.
			if (!IsPropLocationClear(ActiveCenter + Car.GetLocation(), 55.0f))
			{
				Car.SetScale3D(FVector::ZeroVector);
			}
		}
#if !UE_BUILD_SHIPPING
		{
			// QA probe (-LanWalkProbe): a car that is visible both frames but moved more than a drive step is a teleport.
			static const bool bCarJumpProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
			static TArray<FVector> PreviousCars;
			if (bCarJumpProbe)
			{
				if (PreviousCars.Num() == FrameTransforms.Num())
				{
					for (int32 Car = 0; Car < FrameTransforms.Num(); ++Car)
					{
						const FVector Now = FrameTransforms[Car].GetLocation();
						const float CarScale = FrameTransforms[Car].GetScale3D().X;
						if (CarScale > 0.1f && PreviousCars[Car].Z > -9000.0f && FVector::Dist2D(PreviousCars[Car], Now) > 200.0f)
						{
							UE_LOG(LogTemp, Warning, TEXT("CarJump car=%d step=%.0f scale=%.3f"), Car, FVector::Dist2D(PreviousCars[Car], Now), CarScale);
						}
					}
				}
				PreviousCars.SetNum(FrameTransforms.Num());
				for (int32 Car = 0; Car < FrameTransforms.Num(); ++Car)
				{
					PreviousCars[Car] = FrameTransforms[Car].GetScale3D().X > 0.1f ? FrameTransforms[Car].GetLocation() : FVector(0.0f, 0.0f, -10000.0f);
				}
			}
		}
		{
			// QA probe (-LanWalkProbe): how many of the cars survive the clearance filter, and where they are.
			static const bool bProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
			static double LastProbe = 0.0;
			if (bProbe && FPlatformTime::Seconds() - LastProbe > 1.0)
			{
				LastProbe = FPlatformTime::Seconds();
				int32 Shown = 0;
				int32 Clear0 = 0, Clear20 = 0;
				for (const FTransform& Car : FrameTransforms)
				{
					Shown += Car.GetScale3D().IsNearlyZero() ? 0 : 1;
					Clear0 += IsPropLocationClear(ActiveCenter + Car.GetLocation(), 1.0f) ? 1 : 0;
					Clear20 += IsPropLocationClear(ActiveCenter + Car.GetLocation(), 20.0f) ? 1 : 0;
				}
				UE_LOG(LogTemp, Warning, TEXT("TrafficProbe shown=%d/%d clear@1=%d clear@20=%d first=%s"), Shown, FrameTransforms.Num(), Clear0, Clear20, FrameTransforms.Num() > 0 ? *(ActiveCenter + FrameTransforms[0].GetLocation()).ToString() : TEXT("-"));
			}
		}
#endif
	}
	else if (ActiveRow.Id == CatBeatId)
	{
		FrameTransforms.Reset();
		FrameTransforms.SetNumUninitialized(1);
		const float LoopRadius = FMath::Clamp(FMath::Max(Radius, 500.0f) * 0.22f, 120.0f, 220.0f);
		const float CatTime = bReduceMotion ? 0.0f : ActiveElapsed * FMath::Max(Speed, 0.4f) * 0.45f;
		const float Angle = CatTime;
		const FVector2D LocalLocation(FMath::Cos(Angle) * LoopRadius, FMath::Sin(Angle) * LoopRadius * 0.55f);
		const FVector2D Tangent(-FMath::Sin(Angle), FMath::Cos(Angle) * 0.55f);
		const float Gait = bReduceMotion ? 0.0f : FMath::Sin(CatTime * UE_TWO_PI * 1.8f);
		const bool bPause = !bReduceMotion && FMath::Fmod(ActiveElapsed, 8.0f) > 6.4f;
		const float Bob = bPause ? 0.0f : Gait * 2.5f;
		const float Squash = bPause ? 1.12f : 1.0f;
		const FVector Scale(ActiveShapeScale * Squash, ActiveShapeScale * (bPause ? 0.94f : 1.0f), ActiveShapeScale * (bPause ? 0.86f : 1.0f));
		FrameTransforms[0] = FTransform(
			FRotator(bPause ? 4.0f : FMath::Sin(CatTime * 2.0f) * 3.0f,
				FMath::RadiansToDegrees(FMath::Atan2(Tangent.Y, Tangent.X)), bPause ? 0.0f : Gait * 4.0f),
			FVector(LocalLocation.X, LocalLocation.Y, Bob), Scale);
	}
	else if (ActiveRow.Id == CatParadeId)
	{
		BuildCatParadeTransforms(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
		for (FTransform& Cat : FrameTransforms)
		{
			Cat.SetScale3D(Cat.GetScale3D() * 0.35f);
		}
	}
	else if (ActiveRow.Id == CrowdId)
	{
		BuildMarchTransforms(ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
		// The toy meshes are ~190 uu x 2.2 prop scale = 420 uu: far too big for a 300 uu wide avenue. Shrink each walker to street size.
		const float WalkerScale = CrowdWalkerScale;
		for (FTransform& Walker : FrameTransforms)
		{
			Walker.SetScale3D(Walker.GetScale3D() * WalkerScale);
		}
	}
	else if (ActiveRow.Id == SinkholeId || ActiveRow.Id == GiantCatId)
	{
		BuildStompTransforms(ActiveRow.Id, ActiveCount, Radius, Speed, MotionTime, bReduceMotion, FrameTransforms);
		if (ActiveRow.Id == SinkholeId && FrameTransforms.Num() > 0)
		{
			// Pit (primary) sits on top of a wider orange rim (aux) so it reads on the dark road.
			const FVector PitScale = FrameTransforms[0].GetScale3D();
			AuxTransforms.Reset();
			AuxTransforms.Add(FTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, 12.0f), FVector(PitScale.X * 1.3f, PitScale.Y * 1.3f, 0.1f)));
			FrameTransforms[0].SetTranslation(FVector(0.0f, 0.0f, 24.0f));
		}
	}
	else if (ActiveRow.Id == UfoId)
	{
		BuildBeamTransforms(Radius, Speed, MotionTime, bReduceMotion, FrameTransforms, AuxTransforms);
		UnscaleProps(AuxTransforms);
	}
	else if (ActiveRow.Id == ZoomPopBeatId)
	{
		FrameTransforms.Reset();
		FrameTransforms.SetNumUninitialized(1);
		const float Wobble = bReduceMotion ? 0.0f : FMath::Sin(MotionTime * 6.0f) * 8.0f * FMath::Clamp(Alpha * 2.0f, 0.0f, 1.0f);
		const float Squash = bReduceMotion ? 1.0f : 1.0f + 0.03f * FMath::Sin(MotionTime * 4.0f);
		FrameTransforms[0] = FTransform(FRotator(Wobble * 0.7f, 0.0f, Wobble), FVector::ZeroVector,
			FVector(ActiveShapeScale * Squash, ActiveShapeScale * Squash, ActiveShapeScale));
		BuildFizzTransforms(ActiveFizzCount, ActiveElapsed, bReduceMotion, false, FizzTransforms);
		BuildFizzTransforms(ActiveFizzAltCount, ActiveElapsed, bReduceMotion, true, FizzAltTransforms);
	}
	else
	{
		FrameTransforms.Reset();
		FrameTransforms.SetNumUninitialized(ActiveCount);
		for (int32 Index = 0; Index < FrameTransforms.Num(); ++Index)
		{
			const float NormalizedIndex = ActiveCount > 0 ? static_cast<float>(Index) / static_cast<float>(ActiveCount) : 0.0f;
			const float Angle = NormalizedIndex * UE_TWO_PI + MotionTime * Speed;
			FVector Location(0.0f, 0.0f, 0.0f);
			FVector Scale = FVector::OneVector;
			switch (ActivePattern)
			{
			case EEventPattern::Fall:
				Location = FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 400.0f - Speed * MotionTime - Index * 20.0f);
				break;
			case EEventPattern::Swirl:
				Location = FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Radius * 0.5f + Index * 8.0f);
				break;
			case EEventPattern::Rise:
				Location = FVector((NormalizedIndex - 0.5f) * Radius * 2.0f, 0.0f, Speed * MotionTime);
				break;
			case EEventPattern::March:
				Location = FVector(-Radius + WrapPositive(Speed * MotionTime + Index * Radius * 0.25f, FMath::Max(Radius * 2.0f, 1.0f)), (NormalizedIndex - 0.5f) * Radius, 0.0f);
				break;
			case EEventPattern::Stomp:
				Location = FVector(0.0f, 0.0f, FMath::Abs(FMath::Sin(MotionTime * FMath::Max(Speed, 1.0f))) * Radius * 0.15f);
				Scale = FVector(1.0f + 0.1f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f - 0.08f * FMath::Sin(Alpha * UE_TWO_PI), 1.0f);
				break;
			case EEventPattern::Beam:
				Location = FVector(FMath::Cos(Angle) * Radius * 0.25f, FMath::Sin(Angle) * Radius * 0.25f, Speed * MotionTime);
				break;
			case EEventPattern::Pop:
			default:
				Location = FVector(0.0f, 0.0f, FMath::Sin(PatternAlpha * PI) * Radius);
				Scale = FVector(1.0f + 0.15f * FMath::Sin(PatternAlpha * PI), 1.0f + 0.15f * FMath::Sin(PatternAlpha * PI), 1.0f + 0.25f * FMath::Sin(PatternAlpha * PI));
				break;
			}
			FrameTransforms[Index] = FTransform(FRotator::ZeroRotator, Location, bReduceMotion ? FVector::OneVector : Scale);
		}
	}

	if (ActiveRow.Id == CrowdId && ActiveCount > 0)
	{
		// Rigged walkers use the original piece transform; failed loads stay in the old ISM path.
		static const float KindScale[6] = { 1.0f, 0.97f, 0.72f, 0.9f, 0.95f, 0.97f };
		const float PersonScale = 190.0f / (100.0f * PropScale);
		AuxTransforms.Reset();
		for (TArray<FTransform>& Extra : ExtraTransforms)
		{
			Extra.Reset();
		}
		int32 Out = 0;
		for (int32 Index = 0; Index < ActiveCount; ++Index)
		{
			const int32 Kind = Index % 6;
			const bool bRigged = CrowdWalkerReady.IsValidIndex(Index) && CrowdWalkerReady[Index] != 0
				&& CrowdWalkers.IsValidIndex(Index) && CrowdWalkers[Index];
			if (bRigged)
			{
				USkeletalMeshComponent* Walker = CrowdWalkers[Index].Get();
				const FVector WorldLocation = ActiveCenter + FrameTransforms[Index].GetTranslation() + FVector(0.0f, 0.0f, ActiveGroundZ);
				if (!FMath::IsNearlyZero(Speed))
				{
					CrowdWalkerYaw[Index] = Speed > 0.0f ? 0.0f : 180.0f;
				}
#if !UE_BUILD_SHIPPING
				{
					// QA probe (-LanWalkProbe): a visible crowd walker that moves farther than a march step in one frame is a teleport.
					static const bool bCrowdProbe = FParse::Param(FCommandLine::Get(), TEXT("LanWalkProbe"));
					const float Jump = FVector::Dist2D(Walker->GetComponentLocation(), WorldLocation);
					if (bCrowdProbe && Jump > 150.0f && Walker->IsVisible() && Walker->GetComponentScale().X > 0.2f && FMath::Abs(Speed) > 0.0f)
					{
						UE_LOG(LogTemp, Warning, TEXT("CrowdJump walker=%d step=%.0f scale=%.3f"), Index, Jump, Walker->GetComponentScale().X);
					}
				}
#endif
				Walker->SetWorldLocation(WorldLocation);
				Walker->SetVisibility(true);
				Walker->SetWorldRotation(FRotator(0.0f, CrowdWalkerYaw[Index] + 90.0f, 0.0f));
				const float Taper = FMath::Clamp(FrameTransforms[Index].GetScale3D().X / CrowdWalkerScale, 0.0f, 1.0f);
				Walker->SetWorldScale3D(FVector(PersonScale * PropScale * KindScale[Kind] * EventScale * Taper));
				if (bReduceMotion || FMath::IsNearlyZero(Speed))
				{
					Walker->SetPlayRate(0.0f);
					Walker->SetPosition(0.0f, false);
				}
				else
				{
					Walker->SetPlayRate(LanWorldMotion::WalkerPlayRate(FMath::Abs(Speed) * 110.0f));
				}
			}
			else
			{
				FTransform Walker = FrameTransforms[Index];
				if (bCrowdProps)
				{
					const float Taper = FMath::Clamp(Walker.GetScale3D().X / CrowdWalkerScale, 0.0f, 1.0f);
					Walker.SetScale3D(FVector(PersonScale * KindScale[Kind] * Taper));
				}
				if (!bCrowdProps || Kind == 0)
				{
					FrameTransforms[Out++] = Walker;
				}
				else if (Kind == 1)
				{
					AuxTransforms.Add(Walker);
				}
				else if (ExtraTransforms.IsValidIndex(Kind - 2))
				{
					ExtraTransforms[Kind - 2].Add(Walker);
				}
			}
		}
		FrameTransforms.SetNum(Out, EAllowShrinking::No);
	}
	else if (ActiveRow.Id == FlyingId && ActiveCount > 0 && bFlyingProps)
	{
		// Six Tripo props tumbling in the funnel: kind = piece index % 6 (crate, armchair, bicycle, umbrella, cone, bin).
		static const float KindScale[6] = { 1.5f, 1.5f, 1.7f, 1.4f, 1.3f, 1.3f };
		AuxTransforms.Reset();
		for (TArray<FTransform>& Extra : ExtraTransforms)
		{
			Extra.Reset();
		}
		int32 Out = 0;
		for (int32 Index = 0; Index < ActiveCount; ++Index)
		{
			const int32 Kind = Index % 6;
			const float Size = 0.7f + 0.5f * StableUnit(Index, 0x71u);
			const FRotator Tumble = bReduceMotion ? FRotator::ZeroRotator : FRotator(MotionTime * (60.0f + 40.0f * StableUnit(Index, 0x72u)) + Index * 37.0f, MotionTime * (80.0f + 50.0f * StableUnit(Index, 0x73u)) + Index * 53.0f, MotionTime * 50.0f + Index * 19.0f);
			const FTransform Piece(Tumble, FrameTransforms[Index].GetTranslation(), FVector(KindScale[Kind] * Size));
			if (Kind == 0)
			{
				FrameTransforms[Out++] = Piece;
			}
			else if (Kind == 1)
			{
				AuxTransforms.Add(Piece);
			}
			else if (ExtraTransforms.IsValidIndex(Kind - 2))
			{
				ExtraTransforms[Kind - 2].Add(Piece);
			}
		}
		FrameTransforms.SetNum(Out, EAllowShrinking::No);
	}
	else if (ActiveRow.Id == FlyingId && ActiveCount > 0)
	{
		// Debris: tumbling crates / planks (cube pool) and every third piece a barrel (cylinder pool).
		AuxTransforms.Reset();
		int32 Out = 0;
		for (int32 Index = 0; Index < ActiveCount; ++Index)
		{
			FTransform Piece = FrameTransforms[Index];
			const float Size = 0.4f + 0.35f * StableUnit(Index, 0x71u);
			const FRotator Tumble = bReduceMotion ? FRotator::ZeroRotator : FRotator(MotionTime * (60.0f + 40.0f * StableUnit(Index, 0x72u)) + Index * 37.0f, MotionTime * (80.0f + 50.0f * StableUnit(Index, 0x73u)) + Index * 53.0f, MotionTime * 50.0f + Index * 19.0f);
			if (Index % 3 == 0)
			{
				Piece = FTransform(Tumble, Piece.GetTranslation(), FVector(0.45f * Size + 0.2f, 0.45f * Size + 0.2f, 0.7f * Size + 0.2f));
				AuxTransforms.Add(Piece);
			}
			else
			{
				const bool bPlank = Index % 5 == 0;
				const FVector Scale = bPlank ? FVector(2.0f * Size, 0.22f, 0.16f) : FVector(0.8f * Size, 0.65f * Size, 0.5f * Size);
				FrameTransforms[Out++] = FTransform(Tumble, Piece.GetTranslation(), Scale);
			}
		}
		FrameTransforms.SetNum(Out, EAllowShrinking::No);
	}
	if (ActiveDarkCount > 0 && ActiveRow.Id == HurricaneId)
	{
		AuxTransforms.SetNumUninitialized(ActiveDarkCount);
		for (int32 Index = 0; Index < ActiveDarkCount; ++Index)
		{
			AuxTransforms[Index] = FrameTransforms[Index];
		}
		for (int32 Index = ActiveDarkCount; Index < ActiveCount; ++Index)
		{
			FrameTransforms[Index - ActiveDarkCount] = FrameTransforms[Index];
		}
		FrameTransforms.SetNum(ActivePrimaryCount, EAllowShrinking::No);
	}

	if (bFloodProps && FrameTransforms.Num() > 0 && ExtraTransforms.Num() == 2)
	{
		// A rubber duck flotilla and two rowing boats ride the rising water slab (cube top = z + half the z scale * 100).
		const float WaterTop = FrameTransforms[0].GetTranslation().Z + FrameTransforms[0].GetScale3D().Z * 50.0f;
		for (TArray<FTransform>& Extra : ExtraTransforms)
		{
			Extra.Reset();
		}
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float Phase = MotionTime * 0.9f + Index * 1.7f;
			const FVector At(-900.0f + 450.0f * Index + (bReduceMotion ? 0.0f : 60.0f * FMath::Sin(Phase)), -120.0f + 70.0f * FMath::Cos(Phase * 0.7f + Index), WaterTop + 18.0f + (bReduceMotion ? 0.0f : 7.0f * FMath::Sin(Phase * 2.0f)));
			ExtraTransforms[0].Add(FTransform(FRotator(0.0f, Index * 70.0f + (bReduceMotion ? 0.0f : 12.0f * FMath::Sin(Phase)), bReduceMotion ? 0.0f : 6.0f * FMath::Sin(Phase * 1.5f)), At, FVector(0.9f)));
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const float Phase = MotionTime * 0.6f + Index * 2.3f;
			const FVector At(-450.0f + 1100.0f * Index, 140.0f * (Index == 0 ? 1.0f : -1.0f), WaterTop + 22.0f + (bReduceMotion ? 0.0f : 6.0f * FMath::Sin(Phase * 1.8f)));
			ExtraTransforms[1].Add(FTransform(FRotator(0.0f, 25.0f + Index * 140.0f, bReduceMotion ? 0.0f : 5.0f * FMath::Sin(Phase)), At, FVector(2.0f)));
		}
	}

	ApplyTransforms(ActivePool, FrameTransforms, EventScale, false);
	for (int32 Kind = 0; Kind < ExtraPools.Num() && Kind < ExtraTransforms.Num(); ++Kind)
	{
		if (ExtraPools[Kind])
		{
			ApplyTransforms(ExtraPools[Kind], ExtraTransforms[Kind], EventScale, true, bCrowdProps);
		}
	}
	if (ActiveAuxPool && (ActiveRow.Id == UfoId || ActiveRow.Id == HurricaneId || ActiveRow.Id == PigeonsId || ActiveRow.Id == FishRainId || ActiveRow.Id == FlyingId || ActiveRow.Id == SinkholeId || ActiveRow.Id == ZoomPopBeatId || (ActiveRow.Id == CrowdId && bCrowdProps)))
	{
		const TArray<FTransform>& Aux = ActiveRow.Id == ZoomPopBeatId ? FizzTransforms : AuxTransforms;
		ApplyTransforms(ActiveAuxPool, Aux, EventScale, true, ActiveRow.Id != ZoomPopBeatId);
	}
	if (ActiveFizzAltPool && ActiveRow.Id == ZoomPopBeatId)
	{
		ApplyTransforms(ActiveFizzAltPool, FizzAltTransforms, EventScale, true, false);
	}
	ActivePool->MarkRenderStateDirty();
}

void ALanEventPlayer::ApplyMeshyMaterial(UInstancedStaticMeshComponent* Pool, const TCHAR* Kind) const
{
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"));
	UTexture* Texture = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Meshy/city_%s/Textures/city_%s_texture_0.city_%s_texture_0"), Kind, Kind, Kind));
	if (Pool && Master && Texture)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Master, Pool);
		Material->SetTextureParameterValue(TEXT("Tex"), Texture);
		Pool->SetMaterial(0, Material);
	}
}

void ALanEventPlayer::ApplyTripoMaterial(UInstancedStaticMeshComponent* Pool, const TCHAR* Kind) const
{
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/_Game/Core/Materials/M_MeshyTex.M_MeshyTex"));
	UTexture* Texture = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/_Game/ThirdParty/Tripo/%s/Textures/T_%s.T_%s"), Kind, Kind, Kind));
	if (Pool && Master && Texture)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Master, Pool);
		Material->SetTextureParameterValue(TEXT("Tex"), Texture);
		Pool->SetMaterial(0, Material);
	}
}

void ALanEventPlayer::SetPedestrianFocus(const bool bActive) const
{
	if (!GetWorld())
	{
		return;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (ULanPedestriansComponent* Pedestrians = It->FindComponentByClass<ULanPedestriansComponent>())
		{
			Pedestrians->SetEventFocus(ActiveCenter, ActiveRow.Id, bActive);
		}
	}
}

bool ALanEventPlayer::IsPropLocationClear(const FVector& Location, const float Radius) const
{
	if (!GetWorld())
	{
		return true;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (const ULanPedestriansComponent* Pedestrians = It->FindComponentByClass<ULanPedestriansComponent>())
		{
			if (!Pedestrians->IsPropLocationClear(Location, Radius))
			{
				return false;
			}
		}
	}
	return true;
}

void ALanEventPlayer::GatherLiftables()
{
	RestoreLift();
	LiftItems.Reset();
	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> Tagged;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("Liftable"), Tagged);
	for (AActor* Actor : Tagged)
	{
		USceneComponent* Root = Actor ? Actor->GetRootComponent() : nullptr;
		if (!Root)
		{
			continue;
		}
		Root->SetMobility(EComponentMobility::Movable); // level actors are placed Static
		FLiftItem Item;
		Item.Actor = Actor;
		Item.Home = Actor->GetActorTransform();
		Item.Ambient = Actor->FindComponentByClass<ULanAmbientMotion>();
		const int32 Seed = static_cast<int32>(LiftItems.Num());
		Item.OrbitRadius = 110.0f + 110.0f * StableUnit(Seed, 0x1F1u);
		Item.MaxLift = 380.0f + 520.0f * StableUnit(Seed, 0x2F2u);
		Item.Omega = (1.5f + 1.3f * StableUnit(Seed, 0x3F3u)) * (StableUnit(Seed, 0x4F4u) > 0.5f ? 1.0f : 1.0f);
		Item.Phase = StableUnit(Seed, 0x5F5u) * UE_TWO_PI;
		Item.ReleaseTime = ActiveRow.Duration * (0.70f + 0.15f * StableUnit(Seed, 0x6F6u));
		LiftItems.Add(Item);
	}
}

void ALanEventPlayer::UpdateLift(const FVector& FunnelWorld, const float EventScale)
{
	constexpr float GrabRadius = 950.0f;
	constexpr float RiseTime = 1.4f;
	constexpr float DropTime = 1.1f;
	constexpr int32 MaxAirborne = 16;
	int32 Airborne = 0;
	for (const FLiftItem& Item : LiftItems)
	{
		if (Item.GrabTime >= 0.0f && ActiveElapsed < Item.GrabTime + 1000.0f && ActiveElapsed < Item.ReleaseTime + DropTime)
		{
			++Airborne;
		}
	}

	for (FLiftItem& Item : LiftItems)
	{
		AActor* Actor = Item.Actor.Get();
		if (!Actor)
		{
			continue;
		}

		const FVector HomeLocation = Item.Home.GetLocation();
		if (Item.GrabTime < 0.0f)
		{
			const FVector2D Offset(HomeLocation.X - FunnelWorld.X, HomeLocation.Y - FunnelWorld.Y);
			if (EventScale > 0.4f && ActiveElapsed < Item.ReleaseTime - RiseTime && Offset.Size() < GrabRadius && Airborne < MaxAirborne)
			{
				Item.GrabTime = ActiveElapsed;
				Item.StartRadius = Offset.Size();
				Item.StartAngle = FMath::Atan2(Offset.Y, Offset.X);
				Item.AirLocation = HomeLocation;
				Item.AirRotation = Item.Home.GetRotation();
				++Airborne;
				if (ULanAmbientMotion* Ambient = Item.Ambient.Get())
				{
					Ambient->SetComponentTickEnabled(false); // its sway/bob would overwrite the lift
				}
			}
			else
			{
				continue;
			}
		}

		const float Up = ActiveElapsed - Item.GrabTime;
		FVector Location;
		FQuat Rotation;
		if (ActiveElapsed < Item.ReleaseTime)
		{
			const float K = FMath::SmoothStep(0.0f, 1.0f, Up / RiseTime);
			const float Radius = FMath::Lerp(Item.StartRadius, Item.OrbitRadius, K);
			const float Angle = Item.StartAngle + Item.Omega * Up;
			const FVector Orbit(FunnelWorld.X + FMath::Cos(Angle) * Radius, FunnelWorld.Y + FMath::Sin(Angle) * Radius,
				HomeLocation.Z + Item.MaxLift * K + FMath::Sin(Up * 2.0f + Item.Phase) * 40.0f * K);
			Location = FMath::Lerp(HomeLocation, Orbit, K);
			const FRotator Tumble(FMath::Cos(Up * 1.3f + Item.Phase) * 22.0f * K, Up * Item.Omega * 70.0f * K, FMath::Sin(Up * 1.7f + Item.Phase) * 28.0f * K);
			Rotation = Item.Home.GetRotation() * FQuat(Tumble);
			Item.AirLocation = Location;
			Item.AirRotation = Rotation;
		}
		else
		{
			const float Fall = FMath::Clamp((ActiveElapsed - Item.ReleaseTime) / DropTime, 0.0f, 1.0f);
			const float Ease = Fall * Fall; // gravity: slow at first, fast at the end
			Location = FMath::Lerp(Item.AirLocation, HomeLocation, Ease);
			Rotation = FQuat::Slerp(Item.AirRotation, Item.Home.GetRotation(), Ease);
		}
		Actor->SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ALanEventPlayer::RestoreLift()
{
	for (FLiftItem& Item : LiftItems)
	{
		if (AActor* Actor = Item.Actor.Get())
		{
			if (Item.GrabTime >= 0.0f)
			{
				Actor->SetActorTransform(Item.Home, false, nullptr, ETeleportType::TeleportPhysics);
				if (ULanAmbientMotion* Ambient = Item.Ambient.Get())
				{
					Ambient->SetComponentTickEnabled(Actor->ActorHasTag(TEXT("Sway")) || Actor->ActorHasTag(TEXT("Bob")) || Actor->ActorHasTag(TEXT("Spin")));
				}
			}
		}
	}
	LiftItems.Reset();
}

void ALanEventPlayer::ApplyCameraShake() const
{
	if (LanMotion::ReduceMotion() || ActiveRow.ShakeAmount <= 0.0f || !GetWorld())
	{
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	const float Duration = FMath::Max(ActiveRow.Duration, KINDA_SMALL_NUMBER);
	const float Envelope = 1.0f - FMath::Clamp(ActiveElapsed / Duration, 0.0f, 1.0f);
	float Wave = FMath::Sin(ActiveElapsed * 35.0f);
	if (ActiveRow.Id == GiantCatId)
	{
		const float Footfall = FMath::Abs(FMath::Sin(ActiveElapsed * FMath::Max(ActiveRow.Speed * 0.55f, 0.3f)));
		Wave *= FMath::Pow(Footfall, 8.0f);
	}
	const float Amount = ActiveRow.ShakeAmount * Envelope * Wave;
	PlayerController->PlayerCameraManager->ViewTarget.POV.Location += FVector(Amount, -Amount * 0.5f, Amount * 0.25f);
	PlayerController->PlayerCameraManager->ViewTarget.POV.Rotation += FRotator(Amount * 0.05f, Amount * 0.04f, 0.0f);
}
