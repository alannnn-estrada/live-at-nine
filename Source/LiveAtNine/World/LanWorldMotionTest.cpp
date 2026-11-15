#include <limits>
#include "Misc/AutomationTest.h"
#include "World/LanCityMood.h"
#include "World/LanWorldMotion.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionEaseTest, "LiveAtNine.World.Motion.Ease", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionEaseTest::RunTest(const FString& Parameters)
{
	TestEqual("ease start", LanWorldMotion::EaseInOutCubic(0.0f), 0.0f);
	TestEqual("ease midpoint", LanWorldMotion::EaseInOutCubic(0.5f), 0.5f);
	TestEqual("ease end", LanWorldMotion::EaseInOutCubic(1.0f), 1.0f);
	TestEqual("prop enters", LanWorldMotion::EventScaleEnvelope(0.0f, 1.0f), 0.0f);
	TestEqual("prop rests", LanWorldMotion::EventScaleEnvelope(0.5f, 1.0f), 1.0f);
	TestEqual("prop exits", LanWorldMotion::EventScaleEnvelope(1.0f, 1.0f), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionSpringTest, "LiveAtNine.World.Motion.Spring", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionSpringTest::RunTest(const FString& Parameters)
{
	float Velocity = 0.0f;
	float Value = 0.0f;
	for (int32 Step = 0; Step < 120; ++Step)
	{
		Value = LanWorldMotion::CriticallyDampedStep(Value, 1.0f, Velocity, 1.0f / 60.0f);
	}
	TestTrue("spring converges", FMath::IsNearlyEqual(Value, 1.0f, 0.001f));
	TestTrue("spring does not overshoot", Value <= 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionCatHopTest, "LiveAtNine.World.Motion.CatHop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionCatHopTest::RunTest(const FString& Parameters)
{
	TestEqual("hop starts grounded", ALanCityMood::CatHopHeight(0.0f, 0.0f, 0.35f), 0.0f);
	TestTrue("hop rises", ALanCityMood::CatHopHeight(0.175f, 0.0f, 0.35f) > 0.0f);
	TestEqual("hop ends grounded", ALanCityMood::CatHopHeight(0.35f, 0.0f, 0.35f), 0.0f);
	const FVector Scale = ALanCityMood::CatHopScale(0.175f, 0.0f, 0.35f);
	TestTrue("hop stretches vertically", Scale.Z > 1.0f && Scale.X < 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionFunnelTest, "LiveAtNine.World.Motion.Funnel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionFunnelTest::RunTest(const FString& Parameters)
{
	TArray<FTransform> Transforms;
	LanWorldMotion::BuildFunnelTransforms(80, 1000.0f, 900.0f, 2.0f, 2.0f, false, false, Transforms);
	TestEqual("funnel preserves count", Transforms.Num(), 80);

	float PreviousRadius = 0.0f;
	float PreviousHeight = -1.0f;
	for (int32 Layer = 0; Layer < 8; ++Layer)
	{
		float LayerRadius = 0.0f;
		FVector2D Centroid = FVector2D::ZeroVector;
		const float LayerHeight = Transforms[Layer * 10 + 1].GetLocation().Z;
		TestTrue("funnel has stacked layers", LayerHeight > PreviousHeight);
		for (int32 Index = Layer * 10; Index < (Layer + 1) * 10; ++Index)
		{
			const FVector Location = Transforms[Index].GetLocation();
			TestTrue("funnel location is finite", FMath::IsFinite(Location.X) && FMath::IsFinite(Location.Y) && FMath::IsFinite(Location.Z));
			Centroid += FVector2D(Location.X, Location.Y) / 10.0f;
		}
		// Radius around the layer's own centre (the axis wanders and sways, so measure relative to it).
		for (int32 Index = Layer * 10; Index < (Layer + 1) * 10; ++Index)
		{
			const FVector Location = Transforms[Index].GetLocation();
			LayerRadius += FVector2D(Location.X - Centroid.X, Location.Y - Centroid.Y).Size();
		}
		LayerRadius /= 10.0f;
		TestTrue("funnel radius grows with height", Layer == 0 || LayerRadius > PreviousRadius);
		PreviousRadius = LayerRadius;
		PreviousHeight = LayerHeight;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionTrafficSpacingTest, "LiveAtNine.World.Motion.TrafficSpacing", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionTrafficSpacingTest::RunTest(const FString& Parameters)
{
	TArray<float> Occupied = { -1100.0f, -300.0f };
	TestFalse("van footprint is blocked", LanWorldMotion::IsTrafficPositionClear(-650.0f, 380.0f, Occupied));
	TestFalse("car spacing is blocked", LanWorldMotion::IsTrafficPositionClear(40.0f, 380.0f, Occupied));
	TestTrue("exact spacing is allowed", LanWorldMotion::IsTrafficPositionClear(80.0f, 380.0f, Occupied));
	TestFalse("non-finite position is blocked", LanWorldMotion::IsTrafficPositionClear(std::numeric_limits<float>::infinity(), 380.0f, Occupied));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionObstacleTest, "LiveAtNine.World.Motion.Obstacles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionObstacleTest::RunTest(const FString& Parameters)
{
	const TArray<LanWorldMotion::FLanObstacleCircle> Obstacles =
	{
		{ FVector2D(0.0f, 0.0f), 50.0f }
	};
	TestFalse("obstacle footprint is blocked", LanWorldMotion::IsObstaclePositionClear(FVector2D(20.0f, 0.0f), 20.0f, Obstacles));
	const FVector2D Escaped = LanWorldMotion::AvoidObstacles(FVector2D(20.0f, 0.0f), 20.0f, Obstacles);
	TestTrue("avoidance finds a clear point", LanWorldMotion::IsObstaclePositionClear(Escaped, 20.0f, Obstacles));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionWalkerTest, "LiveAtNine.World.Motion.Walker", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionWalkerTest::RunTest(const FString& Parameters)
{
	const TArray<LanWorldMotion::FLanObstacleCircle> Blockers =
	{
		{ FVector2D(0.0f, 0.0f), 50.0f }
	};
	const FVector2D Escaped = LanWorldMotion::PushOutOfObstacles(FVector2D(20.0f, 0.0f), 20.0f, Blockers);
	TestTrue("blocker push-out is clear", LanWorldMotion::IsObstaclePositionClear(Escaped, 20.0f, Blockers));
	TestEqual("reference speed is one", LanWorldMotion::WalkerPlayRate(120.0f), 1.0f);
	TestEqual("half speed is half rate", LanWorldMotion::WalkerPlayRate(60.0f), 0.5f);
	TestEqual("invalid reference speed stops", LanWorldMotion::WalkerPlayRate(120.0f, 0.0f), 0.0f);
	TestEqual("crowd walker platform cap", LanWorldMotion::CrowdWalkerCount(99),
#if PLATFORM_ANDROID
		10
#else
		12
#endif
	);
	TestEqual("crowd kind maps to rigged key", LanWorldMotion::CrowdWalkerKey(4), FName(TEXT("rg_woman_bags")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionPedestrianReactionTest, "LiveAtNine.World.Motion.PedestrianReaction", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionPedestrianReactionTest::RunTest(const FString& Parameters)
{
	TestTrue("scary event flees", LanWorldMotion::ChoosePedestrianReaction(FName(TEXT("ufo")), 500.0f) == LanWorldMotion::ELanPedestrianReaction::Flee);
	TestTrue("cute event observes", LanWorldMotion::ChoosePedestrianReaction(FName(TEXT("cat")), 500.0f) == LanWorldMotion::ELanPedestrianReaction::Observe);
	TestTrue("rain has its own reaction", LanWorldMotion::ChoosePedestrianReaction(FName(TEXT("rain")), 500.0f) == LanWorldMotion::ELanPedestrianReaction::Rain);
	TestTrue("far pedestrians ignore event", LanWorldMotion::ChoosePedestrianReaction(FName(TEXT("hurricane")), 1801.0f) == LanWorldMotion::ELanPedestrianReaction::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanWorldMotionSteadyPushOutTest, "LiveAtNine.World.Motion.SteadyPushOut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanWorldMotionSteadyPushOutTest::RunTest(const FString& Parameters)
{
	// A walker crossing a crew blocker must slide round it: no frame may move it much further than it walks.
	const TArray<LanWorldMotion::FLanObstacleCircle> Obstacles = { { FVector2D(0.0f, 0.0f), 170.0f } };
	const float Speed = 120.0f;
	const float Step = 1.0f / 60.0f;
	FVector2D Previous = LanWorldMotion::PushOutOfObstacles(FVector2D(-600.0f, 10.0f), 32.0f, Obstacles);
	float MaxJump = 0.0f;
	for (float X = -600.0f; X <= 600.0f; X += Speed * Step)
	{
		const FVector2D Point = LanWorldMotion::PushOutOfObstacles(FVector2D(X, 10.0f), 32.0f, Obstacles);
		MaxJump = FMath::Max(MaxJump, FVector2D::Distance(Previous, Point));
		TestTrue("never inside the blocker", FVector2D::Distance(Point, FVector2D::ZeroVector) >= 170.0f + 32.0f - 0.5f);
		Previous = Point;
	}
	// The path flips side once when the centre line is crossed; a ring search would jump 70 uu or more every time.
	TestTrue("steady slide, no ring jumps", MaxJump < 70.0f);
	return true;
}

#endif
