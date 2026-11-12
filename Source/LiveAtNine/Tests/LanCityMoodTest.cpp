// Automation tests LiveAtNine.CityMood.*  (run: Automation RunTests LiveAtNine.CityMood)
// Pure threshold helpers from ALanCityMood (GAME_DESIGN section 7 city-mood layer).
#include "Misc/AutomationTest.h"
#include "Core/LanTypes.h"
#include "World/LanCityMood.h"

#if WITH_DEV_AUTOMATION_TESTS

#define LAN_MOOD_TEST(Class, Path) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "LiveAtNine.CityMood." Path, EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter) \
	bool Class::RunTest(const FString& Parameters)

namespace
{
	constexpr float CityMoodTol = 0.0001f;

	FLanStats MakeStats(float Fear, float Trust, float Catness, float Buzz)
	{
		FLanStats S;
		S.Fear = Fear;
		S.Trust = Trust;
		S.Catness = Catness;
		S.Buzz = Buzz;
		return S;
	}
}

// CatsOnRoofs: floor(Catness / 10), never negative.
LAN_MOOD_TEST(FLanCityMoodCatsOnRoofs, "CatsOnRoofs")
{
	TestEqual("0", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 0.f, 0.f)), 0);
	TestEqual("9", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 9.f, 0.f)), 0);
	TestEqual("10", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 10.f, 0.f)), 1);
	TestEqual("19", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 19.9f, 0.f)), 1);
	TestEqual("80", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 80.f, 0.f)), 8);
	TestEqual("100", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 100.f, 0.f)), 10);
	TestEqual("negative Catness clamps to 0 cats", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, -5.f, 0.f)), 0);
	return true;
}

// ShowGiantCat: Catness >= 80.
LAN_MOOD_TEST(FLanCityMoodShowGiantCat, "ShowGiantCat")
{
	TestFalse("79.9", ALanCityMood::ShowGiantCat(MakeStats(0.f, 0.f, 79.9f, 0.f)));
	TestTrue("80", ALanCityMood::ShowGiantCat(MakeStats(0.f, 0.f, 80.f, 0.f)));
	TestTrue("100", ALanCityMood::ShowGiantCat(MakeStats(0.f, 0.f, 100.f, 0.f)));
	return true;
}

// FearTint: clamp((Fear - 60) / 40, 0, 1).
LAN_MOOD_TEST(FLanCityMoodFearTint, "FearTint")
{
	TestEqual("below 60", ALanCityMood::FearTint(MakeStats(60.f, 0.f, 0.f, 0.f)), 0.f, CityMoodTol);
	TestEqual("40", ALanCityMood::FearTint(MakeStats(40.f, 0.f, 0.f, 0.f)), 0.f, CityMoodTol);
	TestEqual("80", ALanCityMood::FearTint(MakeStats(80.f, 0.f, 0.f, 0.f)), 0.5f, CityMoodTol);
	TestEqual("100", ALanCityMood::FearTint(MakeStats(100.f, 0.f, 0.f, 0.f)), 1.f, CityMoodTol);
	TestEqual("above 100 clamps", ALanCityMood::FearTint(MakeStats(140.f, 0.f, 0.f, 0.f)), 1.f, CityMoodTol);
	return true;
}

// ShowBlimp: Buzz >= 70.
LAN_MOOD_TEST(FLanCityMoodShowBlimp, "ShowBlimp")
{
	TestFalse("69.9", ALanCityMood::ShowBlimp(MakeStats(0.f, 0.f, 0.f, 69.9f)));
	TestTrue("70", ALanCityMood::ShowBlimp(MakeStats(0.f, 0.f, 0.f, 70.f)));
	TestTrue("100", ALanCityMood::ShowBlimp(MakeStats(0.f, 0.f, 0.f, 100.f)));
	return true;
}

// TrustSigns: Trust > 30 (strict).
LAN_MOOD_TEST(FLanCityMoodTrustSigns, "TrustSigns")
{
	TestFalse("30", ALanCityMood::TrustSigns(MakeStats(0.f, 30.f, 0.f, 0.f)));
	TestTrue("30.1", ALanCityMood::TrustSigns(MakeStats(0.f, 30.1f, 0.f, 0.f)));
	TestTrue("70", ALanCityMood::TrustSigns(MakeStats(0.f, 70.f, 0.f, 0.f)));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
