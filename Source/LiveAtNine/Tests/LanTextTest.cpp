// Automation tests LiveAtNine.Text.*
#include "Misc/AutomationTest.h"
#include "Core/LanText.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanTextFallbackTest, "LiveAtNine.Text.Fallback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanTextFallbackTest::RunTest(const FString& Parameters)
{
	LanText::ResetForTest();
	LanText::AddForTest("test.both", TEXT("Hello"), TEXT("Hola"));
	LanText::AddForTest("test.noes", TEXT("Only English"), TEXT(""));

	TestTrue("default language is English", LanText::GetLanguage() == ELanLanguage::English);
	TestEqual("en", LanText::T("test.both").ToString(), FString(TEXT("Hello")));

	LanText::SetLanguage(ELanLanguage::Spanish);
	TestEqual("es", LanText::T("test.both").ToString(), FString(TEXT("Hola")));
	AddExpectedError(TEXT("Missing es for key 'test.noes'"), EAutomationExpectedErrorFlags::Contains, 1);
	TestEqual("es empty falls back to en", LanText::T("test.noes").ToString(), FString(TEXT("Only English")));
	TestEqual("fallback warns once", LanText::T("test.noes").ToString(), FString(TEXT("Only English")));
	TestFalse("HasSpanish false while a key lacks es", LanText::HasSpanish());

	LanText::ResetForTest();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLanTextUnknownKeyTest, "LiveAtNine.Text.UnknownKey",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLanTextUnknownKeyTest::RunTest(const FString& Parameters)
{
	LanText::ResetForTest();
	TestEqual("unknown key returns [key]", LanText::T("no.such.key").ToString(), FString(TEXT("[no.such.key]")));
	LanText::SetLanguage(ELanLanguage::Spanish);
	TestEqual("same in Spanish", LanText::T("no.such.key").ToString(), FString(TEXT("[no.such.key]")));
	LanText::ResetForTest();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
