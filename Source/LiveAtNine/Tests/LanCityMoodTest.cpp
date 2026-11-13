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

// CatsOnRoofs (T31): floor(Catness / 3), capped at 60, never negative.
LAN_MOOD_TEST(FLanCityMoodCatsOnRoofs, "CatsOnRoofs")
{
	TestEqual("0", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 0.f, 0.f)), 0);
	TestEqual("2.9", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 2.9f, 0.f)), 0);
	TestEqual("3", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 3.f, 0.f)), 1);
	TestEqual("20", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 20.f, 0.f)), 6);
	TestEqual("80", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 80.f, 0.f)), 26);
	TestEqual("100", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 100.f, 0.f)), 33);
	TestEqual("cap", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, 500.f, 0.f)), 60);
	TestEqual("negative Catness clamps to 0 cats", ALanCityMood::CatsOnRoofs(MakeStats(0.f, 0.f, -5.f, 0.f)), 0);
	return true;
}

// CatScale (T31): 1x at 0 Catness, 2.5x at 60+.
LAN_MOOD_TEST(FLanCityMoodCatScale, "CatScale")
{
	TestEqual("0", ALanCityMood::CatScale(MakeStats(0.f, 0.f, 0.f, 0.f)), 1.f, CityMoodTol);
	TestEqual("30", ALanCityMood::CatScale(MakeStats(0.f, 0.f, 30.f, 0.f)), 1.75f, CityMoodTol);
	TestEqual("60", ALanCityMood::CatScale(MakeStats(0.f, 0.f, 60.f, 0.f)), 2.5f, CityMoodTol);
	TestEqual("100 stays 2.5", ALanCityMood::CatScale(MakeStats(0.f, 0.f, 100.f, 0.f)), 2.5f, CityMoodTol);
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

// FearTint (T31): smoothstep((Fear - 30) / 70).
LAN_MOOD_TEST(FLanCityMoodFearTint, "FearTint")
{
	TestEqual("30", ALanCityMood::FearTint(MakeStats(30.f, 0.f, 0.f, 0.f)), 0.f, CityMoodTol);
	TestEqual("below 30", ALanCityMood::FearTint(MakeStats(10.f, 0.f, 0.f, 0.f)), 0.f, CityMoodTol);
	TestEqual("65", ALanCityMood::FearTint(MakeStats(65.f, 0.f, 0.f, 0.f)), 0.5f, CityMoodTol);
	TestEqual("100", ALanCityMood::FearTint(MakeStats(100.f, 0.f, 0.f, 0.f)), 1.f, CityMoodTol);
	TestEqual("above 100 clamps", ALanCityMood::FearTint(MakeStats(140.f, 0.f, 0.f, 0.f)), 1.f, CityMoodTol);
	TestEqual("fog density at 0 fear", ALanCityMood::FogDensity(MakeStats(0.f, 0.f, 0.f, 0.f)), 0.004f, CityMoodTol);
	TestEqual("fog density at 100 fear", ALanCityMood::FogDensity(MakeStats(100.f, 0.f, 0.f, 0.f)), 0.022f, CityMoodTol);
	TestEqual("vignette at 100 fear", ALanCityMood::FearVignette(MakeStats(100.f, 0.f, 0.f, 0.f)), 0.95f, CityMoodTol);
	TestEqual("saturation at 100 fear", ALanCityMood::FearSaturation(MakeStats(100.f, 0.f, 0.f, 0.f)), 0.35f, CityMoodTol);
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

// TrustSigns (T31): Trust >= 30; BlimpDrifts: Buzz >= 40.
LAN_MOOD_TEST(FLanCityMoodTrustSigns, "TrustSigns")
{
	TestFalse("29.9", ALanCityMood::TrustSigns(MakeStats(0.f, 29.9f, 0.f, 0.f)));
	TestTrue("30", ALanCityMood::TrustSigns(MakeStats(0.f, 30.f, 0.f, 0.f)));
	TestTrue("70", ALanCityMood::TrustSigns(MakeStats(0.f, 70.f, 0.f, 0.f)));
	TestFalse("drift 39.9", ALanCityMood::BlimpDrifts(MakeStats(0.f, 0.f, 0.f, 39.9f)));
	TestTrue("drift 40", ALanCityMood::BlimpDrifts(MakeStats(0.f, 0.f, 0.f, 40.f)));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
