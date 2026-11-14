// Automation test LiveAtNine.UI.SpeakLineSeconds
#include "Misc/AutomationTest.h"
#include "UI/LanUiManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanSpeakLineSecondsTest, "LiveAtNine.UI.SpeakLineSeconds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanSpeakLineSecondsTest::RunTest(const FString& Parameters)
{
	TestEqual("explicit seconds win", ULanUiManager::SpeakLineSeconds(500, 4.f), 4.f);
	TestEqual("short line clamps up", ULanUiManager::SpeakLineSeconds(10), 2.5f);
	TestEqual("empty line clamps up", ULanUiManager::SpeakLineSeconds(0), 2.5f);
	TestEqual("0.06 s per char", ULanUiManager::SpeakLineSeconds(100), 6.f);
	TestEqual("long line clamps down", ULanUiManager::SpeakLineSeconds(1000), 9.f);
	TestEqual("zero seconds = auto", ULanUiManager::SpeakLineSeconds(100, 0.f), 6.f);
	return true;
}

#endif
