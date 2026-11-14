#include "Misc/AutomationTest.h"
#include "World/LanCitySprawl.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlBoardTest, "LiveAtNine.World.CitySprawl.BoardClear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlBoardTest::RunTest(const FString& Parameters)
{
	for (const FIntPoint& Grid : LanCitySprawl::BuildBlockGrid(30000.0f))
	{
		const FVector2D Center = LanCitySprawl::BlockCenter(Grid);
		TestFalse("block stays outside board clearance", LanCitySprawl::IsBoardOverlap(Center, FVector2D(LanCitySprawl::BlockHalfX, LanCitySprawl::BlockHalfY)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlStreetGridTest, "LiveAtNine.World.CitySprawl.StreetGrid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlStreetGridTest::RunTest(const FString& Parameters)
{
	using namespace LanCitySprawl;
	// The board's own streets (avenue y = 0, cross streets x = +-1500, side streets y = +-1500) must be lines of the generated grid.
	TestTrue("blocks sit half a cell between E-W streets", FMath::IsNearlyEqual(BlockCenter(FIntPoint(0, 1)).Y, static_cast<double>(CellY) * 1.5, 0.01));
	TestTrue("block rows are symmetric about the avenue", FMath::IsNearlyEqual(BlockCenter(FIntPoint(0, -2)).Y, -BlockCenter(FIntPoint(0, 1)).Y, 0.01));
	TestTrue("block columns are centred on x = 0, so streets are at +-1500", FMath::IsNearlyEqual(BlockCenter(FIntPoint(1, 0)).X - BlockHalfX - StreetWidthNS * 0.5, static_cast<double>(CellX) * 0.5, 0.01));
	TestTrue("board edge in X is the outer edge of the third block", FMath::IsNearlyEqual(BoardHalfExtentX, CellX + BlockHalfX, 0.01f));
	TestTrue("board edge in Y is the outer edge of the E-W street", FMath::IsNearlyEqual(BoardHalfExtentY, CellY + StreetWidthEW * 0.5f, 0.01f));
	for (int32 Lot = 0; Lot < LotsPerBlock; ++Lot)
	{
		const FVector2D Lotc = LotCenter(FIntPoint(0, 1), Lot);
		TestTrue("lot is inside its block", FMath::Abs(Lotc.X) + LotWidth * 0.5f <= BlockHalfX + 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlSidewalkSearchTest, "LiveAtNine.World.CitySprawl.SidewalkSearch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlSidewalkSearchTest::RunTest(const FString& Parameters)
{
	const TArray<FVector2D> Candidates = LanCitySprawl::BuildSidewalkCandidates(FVector2D::ZeroVector, 2);
	TestTrue("sidewalk search returns candidates", Candidates.Num() >= 4);
	for (int32 Index = 1; Index < Candidates.Num(); ++Index)
	{
		TestTrue("sidewalk candidates are nearest first",
			FVector2D::DistSquared(Candidates[Index - 1], FVector2D::ZeroVector)
			<= FVector2D::DistSquared(Candidates[Index], FVector2D::ZeroVector));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanCitySprawlDeterminismTest, "LiveAtNine.World.CitySprawl.Determinism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanCitySprawlDeterminismTest::RunTest(const FString& Parameters)
{
	const TArray<FIntPoint> A = LanCitySprawl::BuildBlockGrid(30000.0f);
	const TArray<FIntPoint> B = LanCitySprawl::BuildBlockGrid(30000.0f);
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
		LanCitySprawl::EstimateInstanceCount(22000.0f, 1947) <= LanCitySprawl::MaxInstanceBudget);
	TestTrue("tower scale grows into ring five", LanCitySprawl::TowerHeightScale(5) > LanCitySprawl::TowerHeightScale(4));
	TestTrue("tower scale grows into ring six", LanCitySprawl::TowerHeightScale(6) > LanCitySprawl::TowerHeightScale(5));
	return true;
}

#endif
