// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "LimenGraphicSettingsTestFlags.h"
#include "Misc/ScopeExit.h"
#include "Settings/LimenFramesPerSecondLimitSetting.h"
#include "Settings/LimenScreenPercentageSetting.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRuntimeFrameLimitTest, "LimenIntegration.Settings.Graphics.FrameLimit",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenRuntimeFrameLimitTest::RunTest(const FString& Parameters)
{
	if (!GEngine || !TestNotNull(TEXT("Initialized runtime GameUserSettings"), GEngine->GetGameUserSettings())) { return false; }
	UGameUserSettings* Original = GEngine->GetGameUserSettings();
	IConsoleVariable* MaxFPS = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
	if (!TestNotNull(TEXT("Engine runtime frame limiter"), MaxFPS)) { return false; }
	const float OriginalFPS = MaxFPS->GetFloat();
	const auto OriginalPriority = static_cast<EConsoleVariableFlags>(MaxFPS->GetFlags() & ECVF_SetByMask);
	FObjectProperty* Property = FindFProperty<FObjectProperty>(UEngine::StaticClass(), TEXT("GameUserSettings"));
	if (!TestNotNull(TEXT("Engine GameUserSettings property"), Property)) { return false; }
	TStrongObjectPtr<UGameUserSettings> TransientSettings(DuplicateObject<UGameUserSettings>(Original, GetTransientPackage()));
	TransientSettings->SetFlags(RF_Transient);
	for (const TCHAR* Name : {TEXT("r.TemporalAA.Quality"), TEXT("r.TSR.History.R11G11B10"), TEXT("r.TSR.History.ScreenPercentage"),
		TEXT("r.TSR.History.UpdateQuality"), TEXT("r.TSR.ShadingRejection.Flickering"), TEXT("r.TSR.RejectionAntiAliasingQuality"), TEXT("r.TSR.Resurrection")})
	{
		AddExpectedMessage(FString::Printf(TEXT("Setting the console variable '%s' with 'SetByScalability' was ignored as it is lower priority than the previous 'SetByGameOverride'."), Name),
			ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1, false);
	}
	Property->SetObjectPropertyValue_InContainer(GEngine, TransientSettings.Get());
	ON_SCOPE_EXIT
	{
		Property->SetObjectPropertyValue_InContainer(GEngine, Original);
		Original->ApplySettings(false);
		MaxFPS->ClearFlags(ECVF_SetByMask);
		MaxFPS->Set(OriginalFPS, OriginalPriority);
	};
	TStrongObjectPtr<ULimenFramesPerSecondLimitSetting> Setting(NewObject<ULimenFramesPerSecondLimitSetting>());
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	for (float Value : {75.f, 120.f, 0.f, 30.f})
	{
		if (!TestTrue(TEXT("Frame limit selection accepted"), Setting->SetNewValue(Value))) { return false; }
		Setting->ApplySetting();
		TestEqual(TEXT("Setting applies through actual GameUserSettings"), TransientSettings->GetFrameRateLimit(), Value);
		TestEqual(TEXT("Runtime engine limiter receives selected value"), MaxFPS->GetFloat(), Value);
	}
	AddInfo(TEXT("Transient GameUserSettings; verifies t.MaxFPS, not actual frame pacing. ApplySettings may persist engine user settings: use disposable profile."));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRuntimeScreenPercentageTest, "LimenIntegration.Settings.Graphics.ScreenPercentage",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenRuntimeScreenPercentageTest::RunTest(const FString& Parameters)
{
	IConsoleVariable* Percentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
	if (!TestNotNull(TEXT("Real renderer screen-percentage cvar"), Percentage)) { return false; }
	const float Original = Percentage->GetFloat();
	const auto Priority = static_cast<EConsoleVariableFlags>(Percentage->GetFlags() & ECVF_SetByMask);
	ON_SCOPE_EXIT { Percentage->ClearFlags(ECVF_SetByMask); Percentage->Set(Original, Priority); };
	TStrongObjectPtr<ULimenScreenPercentageSetting> Setting(NewObject<ULimenScreenPercentageSetting>());
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	for (float Value : {50.f, 75.f, 100.f})
	{
		if (!TestTrue(TEXT("Screen-percentage selection accepted"), Setting->SetNewValue(Value))) { return false; }
		Setting->ApplySetting();
		TestEqual(TEXT("Real renderer cvar follows setting"), Percentage->GetFloat(), Value);
	}
	AddInfo(TEXT("Transient setting verifies real console-variable application; does not assert rendered resolution/GPU work under NullRHI. Do not pre-override r.ScreenPercentage at higher cvar priority."));
	return true;
}

#endif