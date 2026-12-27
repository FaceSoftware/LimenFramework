// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenSettingsTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"

#include <limits>

#if UE_VERSION_OLDER_THAN(5, 5, 0)
#define LIMEN_TEST_APPLICATION_CONTEXT_MASK EAutomationTestFlags::ApplicationContextMask
#else
#define LIMEN_TEST_APPLICATION_CONTEXT_MASK EAutomationTestFlags_ApplicationContextMask
#endif

/** @brief Verifies selection validation, pending state, apply, and reset behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSelectionStateTest, "Limen.ModularSettings.Selection.ApplyState",
	LIMEN_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

/** @brief Runs selection setting validation, apply, and reset assertions. */
bool FLimenSelectionStateTest::RunTest(const FString& Parameters)
{
	ULimenTestSelectionSetting* Setting = NewObject<ULimenTestSelectionSetting>();
	Setting->SetDefaultValue();
	TestEqual(TEXT("Authored default selected"), Setting->GetCurrentValue().Id, FName(TEXT("First")));
	TestFalse(TEXT("Unknown selection rejected by validation"), Setting->IsValueValid(FSelectionSettingEntry(FName(TEXT("Missing")))));
	Setting->ApplySetting();
	TestTrue(TEXT("Applied default is clean"), Setting->IsApplied());
	TestTrue(TEXT("Existing selection accepted"), Setting->SetNewValue(FName(TEXT("Second"))));
	TestFalse(TEXT("Editing an applied selection makes it dirty"), Setting->IsApplied());
	TestEqual(TEXT("Editing preserves applied selection"), Setting->GetAppliedValue().Id, FName(TEXT("First")));
	Setting->ApplySetting(true);
	TestEqual(TEXT("Apply stores pending selection"), Setting->GetAppliedValue().Id, FName(TEXT("Second")));
	TestTrue(TEXT("Applied edit is clean"), Setting->IsApplied());
	Setting->SetDefaultValue();
	TestFalse(TEXT("Reset to a different default is pending"), Setting->IsApplied());
	TestEqual(TEXT("Reset restores authored selection"), Setting->GetCurrentValue().Id, FName(TEXT("First")));
	return true;
}

/** @brief Verifies numeric range validation, precision, and applied versus pending state. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenValueStateTest, "Limen.ModularSettings.Value.BoundsAndApplyState",
	LIMEN_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

/** @brief Runs numeric setting bounds, precision, and applied-state assertions. */
bool FLimenValueStateTest::RunTest(const FString& Parameters)
{
	ULimenTestValueSetting* Setting = NewObject<ULimenTestValueSetting>();
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	TestEqual(TEXT("Decimal precision produces expected step"), Setting->GetMinValuePerChange(), 0.01f);
	TestTrue(TEXT("Minimum is inclusive"), Setting->IsValueValid(-1.f));
	TestTrue(TEXT("Maximum is inclusive"), Setting->IsValueValid(1.f));
	TestFalse(TEXT("Below minimum rejected"), Setting->IsValueValid(-1.01f));
	TestFalse(TEXT("Above maximum rejected"), Setting->IsValueValid(1.01f));
	Setting->ApplySetting();
	TestEqual(TEXT("Authored default applied"), Setting->GetAppliedValue(), 0.25f);
	TestTrue(TEXT("Valid edit accepted"), Setting->SetNewValue(0.75f));
	TestFalse(TEXT("Editing an applied value makes it dirty"), Setting->IsApplied());
	TestEqual(TEXT("Pending edit does not alter applied value"), Setting->GetAppliedValue(), 0.25f);
	Setting->ApplySetting();
	TestEqual(TEXT("Apply commits value"), Setting->GetAppliedValue(), 0.75f);
	Setting->SetDefaultValue();
	TestEqual(TEXT("Reset restores authored value"), Setting->GetCurrentValue(), 0.25f);
	return true;
}

/** @brief Verifies setting registration, lookup, editability, and individual/bulk resets. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSettingsRegistryTest, "Limen.ModularSettings.RegisterAndReset",
	LIMEN_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

/** @brief Runs subsystem registration, lookup, editability, and reset assertions. */
bool FLimenSettingsRegistryTest::RunTest(const FString& Parameters)
{
	ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
	ULimenTestSettingsSubsystem* Subsystem = NewObject<ULimenTestSettingsSubsystem>(Player);
	ULimenTestSelectionSetting* Selection = NewObject<ULimenTestSelectionSetting>(Subsystem);
	ULimenTestValueSetting* Value = NewObject<ULimenTestValueSetting>(Subsystem);
	Subsystem->RegisterForTest(Selection);
	Subsystem->RegisterForTest(Value);
	Selection->InitializeSetting(Subsystem);
	Value->InitializeSetting(Subsystem);
	Selection->InitializeSetting(Subsystem);
	TestEqual(TEXT("Initialization applies exactly once"), Selection->ApplyCount, 1);
	TestTrue(TEXT("Registered setting lookup"), Subsystem->GetSetting(ULimenTestSelectionSetting::StaticClass()) == Selection);
	TestTrue(TEXT("Registered setting editable"), Subsystem->CanEditSetting(ULimenTestValueSetting::StaticClass()));
	TestNull(TEXT("Absent setting lookup"), Subsystem->GetSetting(ULimenToggleSetting::StaticClass()));
	TestFalse(TEXT("Absent setting not editable"), Subsystem->CanEditSetting(ULimenToggleSetting::StaticClass()));
	Subsystem->ResetSettingToDefault(ULimenToggleSetting::StaticClass());
	Subsystem->ResetSettingToDefault(nullptr);
	TestEqual(TEXT("Missing resets do not reapply registered setting"), Selection->ApplyCount, 1);
	Selection->SetNewValue(FName(TEXT("Second")));
	Selection->ApplySetting();
	Subsystem->ResetSettingToDefault(ULimenTestSelectionSetting::StaticClass());
	TestEqual(TEXT("Single reset applies default"), Selection->GetAppliedValue().Id, FName(TEXT("First")));
	Value->SetNewValue(1.f);
	Value->ApplySetting();
	Subsystem->ResetAllToDefault();
	TestEqual(TEXT("Bulk reset applies value default"), Value->GetAppliedValue(), 0.25f);
	return true;
}

/** @brief Verifies malformed and non-finite numeric ranges are rejected without changing setting state. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenValueInvalidRangeTest, "Limen.ModularSettings.Value.InvalidRanges",
	LIMEN_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

/** @brief Runs malformed and non-finite numeric range validation assertions. */
bool FLimenValueInvalidRangeTest::RunTest(const FString& Parameters)
{
	ULimenTestValueSetting* Setting = NewObject<ULimenTestValueSetting>();
	Setting->SetDefaultValue();
	Setting->ApplySetting();
	TestFalse(TEXT("NaN rejected"), Setting->IsValueValid(std::numeric_limits<float>::quiet_NaN()));
	TestFalse(TEXT("Infinity rejected"), Setting->IsValueValid(std::numeric_limits<float>::infinity()));
	Setting->SetRangeForTest({ -1.f, std::numeric_limits<float>::infinity() });
	TestFalse(TEXT("Infinite bound rejected"), Setting->IsValueValid(0.f));
	Setting->SetRangeForTest({});
	TestFalse(TEXT("Empty range rejects validation without indexing"), Setting->IsValueValid(0.f));
	Setting->SetRangeForTest({ -1.f });
	TestFalse(TEXT("Single bound rejects validation without indexing"), Setting->IsValueValid(0.f));
	Setting->SetRangeForTest({ 1.f, -1.f });
	TestFalse(TEXT("Reversed range rejects value"), Setting->IsValueValid(0.f));
	Setting->SetRangeForTest({ -1.f, 1.f, 2.f });
	TestFalse(TEXT("Malformed extra bounds rejected"), Setting->IsValueValid(0.f));
	TestTrue(TEXT("Validation alone preserves clean state"), Setting->IsApplied());
	TestEqual(TEXT("Validation preserves applied value"), Setting->GetAppliedValue(), 0.25f);
	return true;
}

#undef LIMEN_TEST_APPLICATION_CONTEXT_MASK

#endif