// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include <limits>

#include "LimenGraphicSettingsTestFlags.h"
#include "Misc/AutomationTest.h"
#include "Settings/LimenBrightnessSetting.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBrightnessValidationTest, "Limen.Settings.Brightness.Validation",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenBrightnessValidationTest::RunTest(const FString& Parameters)
{
	// Rejected values are logged as errors by the setting.
	AddExpectedError(TEXT("Error setting 'Brightness' value"), EAutomationExpectedErrorFlags::Contains, -1);

	// SetDefaults is not called: it requires an owning subsystem.
	ULimenBrightnessSetting* Setting = NewObject<ULimenBrightnessSetting>();
	const auto MakeData = [](const float HighTone, const float LowTone)
	{
		FUserBrightnessData Data;
		Data.HighToneValue = HighTone;
		Data.LowToneValue = LowTone;
		return Data;
	};

	// Includes both inclusive limits.
	for (const FUserBrightnessData& Data : { MakeData(0.5f, 0.f), MakeData(2.f, 1.5f), MakeData(1.25f, 0.75f) })
	{
		TestTrue(TEXT("In-range value is accepted"), Setting->SetNewValue(Data));
	}

	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const FUserBrightnessData& Data : {
		MakeData(NaN, 1.f), MakeData(1.f, NaN),
		MakeData(Infinity, 1.f), MakeData(1.f, -Infinity),
		MakeData(0.49f, 1.f), MakeData(2.01f, 1.f),
		MakeData(1.f, -0.01f), MakeData(1.f, 1.51f) })
	{
		TestFalse(TEXT("Invalid value is rejected"), Setting->SetNewValue(Data));
	}

	FUserBrightnessData WidenedLimits = MakeData(3.f, 1.f);
	WidenedLimits.HighToneLimits = FVector2D(0.f, 10.f);
	TestFalse(TEXT("Limits supplied by the caller are ignored"), Setting->SetNewValue(WidenedLimits));

	TestEqual(TEXT("Rejected values leave the high tone unchanged"), Setting->GetCurrentValue().HighToneValue, 1.25f);
	TestEqual(TEXT("Rejected values leave the low tone unchanged"), Setting->GetCurrentValue().LowToneValue, 0.75f);
	return true;
}

#endif
