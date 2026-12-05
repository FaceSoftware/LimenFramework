// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Settings/LimenCultureSetting.h"
#include "Internationalization/Culture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenCultureDefaultsTest, "Limen.Settings.Culture.Defaults",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenCultureDefaultsTest::RunTest(const FString& Parameters)
{
	ULimenCultureSetting* Setting = NewObject<ULimenCultureSetting>();
	Setting->SetDefaults();
	const int32 InitialCount = Setting->GetSettingValues().Num();
	TestTrue(TEXT("At least the current culture is available"), InitialCount > 0);
	Setting->SetDefaults();
	TestEqual(TEXT("Reinitializing does not duplicate options"), Setting->GetSettingValues().Num(), InitialCount);
	TSet<FName> Ids;
	for (const FSelectionSettingEntry& Entry : Setting->GetSettingValues())
	{
		TestFalse(TEXT("Each culture has one option"), Ids.Contains(Entry.Id));
		Ids.Add(Entry.Id);
	}
	Setting->SetDefaultValue();
	TestEqual(TEXT("Default is the current culture"), Setting->GetCurrentValue().Id,
		FName(FInternationalization::Get().GetCurrentCulture()->GetName()));
	return true;
}

#endif