// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Settings/LimenCultureSetting.h"
#include "Internationalization/Culture.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenCultureRuntimeApplyTest, "LimenIntegration.Settings.Culture.RuntimeApply",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenCultureRuntimeApplyTest::RunTest(const FString& Parameters)
{
	FInternationalization& Internationalization = FInternationalization::Get();
	FInternationalization::FCultureStateSnapshot Original;
	Internationalization.BackupCultureState(Original);
	ON_SCOPE_EXIT { Internationalization.RestoreCultureState(Original); };
	TStrongObjectPtr<ULimenCultureSetting> Setting(NewObject<ULimenCultureSetting>());
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	const TArray<FSelectionSettingEntry> Choices = Setting->GetSettingValues();
	if (!TestTrue(TEXT("Runtime exposes at least one supported culture"), !Choices.IsEmpty())) { return false; }
	for (const FSelectionSettingEntry& Choice : Choices)
	{
		if (!TestTrue(TEXT("Authored culture can be selected"), Setting->SetNewValue(Choice.Id))) { return false; }
		Setting->ApplySetting();
		TestEqual(TEXT("Real internationalization culture follows setting"), Internationalization.GetCurrentCulture()->GetName(), Choice.Id.ToString());
		TestEqual(TEXT("Real localization language follows setting"), Internationalization.GetCurrentLanguage()->GetName(), Choice.Id.ToString());
	}
	AddInfo(FString::Printf(TEXT("Applied %d runtime culture choices; original language/locale/asset-group state restored. Translation quality is not asserted."), Choices.Num()));
	return true;
}

#endif