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

#endif // WITH_DEV_AUTOMATION_TESTS
