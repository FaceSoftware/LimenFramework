// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenGraphicSettingsTestFlags.h"
#include "Misc/AutomationTest.h"
#include "Settings/LimenResolutionSetting.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenResolutionConfirmationTest, "Limen.Settings.Resolution.Confirmation",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenResolutionConfirmationTest::RunTest(const FString& Parameters)
{
	ULimenResolutionSetting* Setting = NewObject<ULimenResolutionSetting>();
	Setting->CurrentTime = 10.f;
	Setting->ResolutionConfirmationReceived(nullptr, false);
	TestFalse(TEXT("Cancel does not confirm the new resolution"), Setting->bIsResolutionChangeConfirmed);
	TestTrue(TEXT("Cancel expires the revert timer"), Setting->CurrentTime < 0.f);
	Setting->ResolutionConfirmationReceived(nullptr, true);
	TestTrue(TEXT("Accept confirms the new resolution"), Setting->bIsResolutionChangeConfirmed);
	Setting->bShouldTick = true;
	Setting->Tick(0.1f);
	TestFalse(TEXT("Missing modal stops ticking without a dereference"), Setting->IsTickable());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenResolutionFormattingTest, "Limen.Settings.Resolution.Formatting",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenResolutionFormattingTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Resolution label"), ULimenResolutionSetting::FormatResolution(1920, 1080), FString(TEXT("1920x1080")));
	for (const FIntPoint Resolution : { FIntPoint(640, 480), FIntPoint(1920, 1080), FIntPoint(3840, 2160) })
	{
		TestEqual(TEXT("Resolution round trip"), ULimenResolutionSetting::DeFormatResolution(
			ULimenResolutionSetting::FormatResolution(Resolution.X, Resolution.Y)), Resolution);
	}
	return true;
}

#endif