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

#endif
