#include "Misc/AutomationTest.h"
#include "World/LanCitySprawl.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlBoardTest, "LiveAtNine.World.CitySprawl.BoardClear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlBoardTest::RunTest(const FString& Parameters)
{
	for (const FIntPoint& Grid : LanCitySprawl::BuildBlockGrid(30000.0f, 800.0f, 360.0f))
	{
		const FVector2D Center = LanCitySprawl::BlockCenter(Grid, 800.0f, 360.0f);
		TestFalse("block stays outside board clearance", LanCitySprawl::IsBoardOverlap(Center, FVector2D(400.0f)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlDeterminismTest, "LiveAtNine.World.CitySprawl.Determinism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlDeterminismTest::RunTest(const FString& Parameters)
{
	const TArray<FIntPoint> A = LanCitySprawl::BuildBlockGrid(30000.0f, 800.0f, 360.0f);
	const TArray<FIntPoint> B = LanCitySprawl::BuildBlockGrid(30000.0f, 800.0f, 360.0f);
	TestEqual("grid count is deterministic", A.Num(), B.Num());
	for (int32 Index = 0; Index < A.Num(); ++Index)
	{
		TestEqual("grid X is deterministic", A[Index].X, B[Index].X);
		TestEqual("grid Y is deterministic", A[Index].Y, B[Index].Y);
		TestEqual("pick is deterministic", LanCitySprawl::DeterministicPick(1947, A[Index], 17), LanCitySprawl::DeterministicPick(1947, B[Index], 17));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlBudgetTest, "LiveAtNine.World.CitySprawl.Budget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlBudgetTest::RunTest(const FString& Parameters)
{
	TestTrue("default sprawl stays within instance budget",
		LanCitySprawl::EstimateInstanceCount(30000.0f, 800.0f, 360.0f, 1947) <= LanCitySprawl::MaxInstanceBudget);
	TestTrue("tower scale grows into ring five", LanCitySprawl::TowerHeightScale(5) > LanCitySprawl::TowerHeightScale(4));
	TestTrue("tower scale grows into ring six", LanCitySprawl::TowerHeightScale(6) > LanCitySprawl::TowerHeightScale(5));
	return true;
}

#endif
