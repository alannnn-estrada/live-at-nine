#include "Misc/AutomationTest.h"
#include "World/LanStudio.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanStudioGestureTest, "LiveAtNine.World.Studio.Gesture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanStudioGestureTest::RunTest(const FString& Parameters)
{
	const LanStudioMotion::FLanStudioGesture Reduce = LanStudioMotion::GestureAt(1.0f, true, true);
	TestEqual("reduce motion removes nod", Reduce.NodDegrees, 0.0f);
	TestEqual("reduce motion removes lean", Reduce.LeanUU, 0.0f);
	TestEqual("reduce motion removes emphasis bounce", Reduce.BounceUU, 0.0f);

	const LanStudioMotion::FLanStudioGesture Talking = LanStudioMotion::GestureAt(0.35f, true, false);
	TestTrue("talking nod stays within five degrees", FMath::Abs(Talking.NodDegrees) <= 5.0f + KINDA_SMALL_NUMBER);
	TestTrue("talking leans toward the camera", Talking.LeanUU < 0.0f);
	const LanStudioMotion::FLanStudioGesture Idle = LanStudioMotion::GestureAt(0.35f, false, false);
	TestEqual("idle does not lean", Idle.LeanUU, 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanStudioPlacementTest, "LiveAtNine.World.Studio.Placement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanStudioPlacementTest::RunTest(const FString& Parameters)
{
	TestTrue("default studio is beyond the city far-cull", LanStudioTuning::DefaultWorldX > 22000.0f + 45000.0f);
	TestEqual("default studio uses the documented x placement", LanStudioTuning::DefaultWorldX, 70000.0f);
	return true;
}

#endif
