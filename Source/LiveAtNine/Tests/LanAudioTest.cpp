// Automation test LiveAtNine.Audio.Synth  (run: Automation RunTests LiveAtNine.Audio)
#include "Misc/AutomationTest.h"
#include "Audio/LanAudioSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanAudioSynthTest, "LiveAtNine.Audio.Synth", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanAudioSynthTest::RunTest(const FString& Parameters)
{
	for (int32 i = 0; i < LanAudio::NumSfx; ++i)
	{
		const TArray<int16> Pcm = LanAudio::Synthesize(static_cast<ELanSfx>(i));
		const FString Name = FString::Printf(TEXT("sfx %d"), i);
		TestTrue(Name + " non-empty", Pcm.Num() > 0);
		TestTrue(Name + " 0.05..1.5 s", Pcm.Num() >= LanAudio::SampleRate / 20 && Pcm.Num() <= LanAudio::SampleRate * 3 / 2);
		int32 PeakI = 0;
		for (int16 S : Pcm) { PeakI = FMath::Max(PeakI, FMath::Abs(static_cast<int32>(S))); }
		const float Peak = PeakI / 32767.f; // int16 cannot hold NaN; Synthesize zeroes non-finite samples before conversion
		TestTrue(Name + " peak 0.05..1.0", Peak >= 0.05f && Peak <= 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanAudioMapTest, "LiveAtNine.Audio.Mapping", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanAudioMapTest::RunTest(const FString& Parameters)
{
	TestEqual("NumSfx", LanAudio::NumSfx, 20);
	TestEqual("last enum is Pop", static_cast<int32>(ELanSfx::Pop), LanAudio::NumSfx - 1);
	TestEqual("append-only: StingerLose index", static_cast<int32>(ELanSfx::StingerLose), 10);
	TSet<FString> Names;
	for (int32 i = 0; i < LanAudio::NumSfx; ++i)
	{
		const FString N = LanAudio::AssetName(static_cast<ELanSfx>(i));
		TestFalse(FString::Printf(TEXT("sfx %d has asset name"), i), N.IsEmpty());
		Names.Add(N);
	}
	TestEqual("asset names unique", Names.Num(), LanAudio::NumSfx);
	TestEqual("UiClick", FString(LanAudio::AssetName(ELanSfx::UiClick)), FString(TEXT("ui_click")));
	TestEqual("Place", FString(LanAudio::AssetName(ELanSfx::Place)), FString(TEXT("card_place")));
	TestEqual("SlotSnap", FString(LanAudio::AssetName(ELanSfx::SlotSnap)), FString(TEXT("slot_snap")));
	TestEqual("Meow v0", FString(LanAudio::AssetName(ELanSfx::Meow, 0)), FString(TEXT("meow_1")));
	TestEqual("Meow v1", FString(LanAudio::AssetName(ELanSfx::Meow, 1)), FString(TEXT("meow_2")));
	TestEqual("Meow v2", FString(LanAudio::AssetName(ELanSfx::Meow, 2)), FString(TEXT("meow_3")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanAudioVoiceNameTest, "LiveAtNine.Audio.VoiceName", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanAudioVoiceNameTest::RunTest(const FString& Parameters)
{
	TestEqual("en", LanAudio::VoiceAssetName(FName("reporter.3.intro"), ELanLanguage::English).ToString(), FString(TEXT("voice_en_reporter_3_intro")));
	TestEqual("es", LanAudio::VoiceAssetName(FName("event.hurricane.anchor"), ELanLanguage::Spanish).ToString(), FString(TEXT("voice_es_event_hurricane_anchor")));
	TestEqual("no dots", LanAudio::VoiceAssetName(FName("anchor.generic.2"), ELanLanguage::English).ToString().Contains(TEXT(".")), false);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
