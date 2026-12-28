// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "GenericPlatform/GenericApplication.h"
#include "LimenGraphicSettingsTestFlags.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Settings/LimenDisplayMonitorSetting.h"

struct FLimenDisplayMonitorTestAccess
{
	static const FMonitorInfo* Resolve(const FDisplayMetrics& Metrics, FName Id)
	{
		return ULimenDisplayMonitorSetting::ResolveMonitor(Metrics, Id);
	}
	static FName DefaultId(const ULimenDisplayMonitorSetting* Setting) { return Setting->DefaultSelectionId; }
	static bool CanMoveWindow() { return ULimenDisplayMonitorSetting::CanMoveGameWindow(); }
	static void DisableWindowedEditing(ULimenDisplayMonitorSetting* Setting) { Setting->bAllowEditIfWindowed = false; }
	static void SetStaleSelection(ULimenDisplayMonitorSetting* Setting)
	{
		const FName Default = Setting->DefaultSelectionId;
		Setting->DefaultSelectionId = TEXT("DisconnectedRegressionMonitor");
		Setting->SetDefaultValue();
		Setting->DefaultSelectionId = Default;
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDisplayMonitorFallbackTest, "Limen.Settings.DisplayMonitor.Fallback",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenDisplayMonitorFallbackTest::RunTest(const FString& Parameters)
{
	FDisplayMetrics Metrics;
	TestTrue(TEXT("No monitor is a supported state"), FLimenDisplayMonitorTestAccess::Resolve(Metrics, NAME_None) == nullptr);
	TestTrue(TEXT("Disconnected saved monitor with no displays is safe"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, TEXT("Disconnected")) == nullptr);
	FMonitorInfo Secondary;
	Secondary.ID = TEXT("Secondary");
	Secondary.bIsPrimary = false;
	Metrics.MonitorInfo.Add(Secondary);
	FMonitorInfo Primary;
	Primary.ID = TEXT("Primary");
	Primary.bIsPrimary = true;
	Metrics.MonitorInfo.Add(Primary);
	TestTrue(TEXT("Exact secondary selection takes precedence over primary"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, TEXT("Secondary")) == &Metrics.MonitorInfo[0]);
	TestTrue(TEXT("Stale selection falls back to primary"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, TEXT("Disconnected")) == &Metrics.MonitorInfo[1]);
	TestTrue(TEXT("Unset selection falls back to primary"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, NAME_None) == &Metrics.MonitorInfo[1]);
	Metrics.MonitorInfo[1].bIsPrimary = false;
	TestTrue(TEXT("Missing primary falls back to first available display"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, TEXT("Disconnected")) == &Metrics.MonitorInfo[0]);
	Metrics.MonitorInfo.Reset();
	TestTrue(TEXT("All monitors may disappear between applications"),
		FLimenDisplayMonitorTestAccess::Resolve(Metrics, TEXT("Primary")) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDisplayMonitorDefaultsTest, "Limen.Settings.DisplayMonitor.DefaultsLifecycle",
	LIMEN_GRAPHICS_TEST_APPLICATION_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenDisplayMonitorDefaultsTest::RunTest(const FString& Parameters)
{
	ULimenDisplayMonitorSetting* Setting = NewObject<ULimenDisplayMonitorSetting>();
	FLimenDisplayMonitorTestAccess::DisableWindowedEditing(Setting);
	Setting->SetDefaults();
	const TArray<FSelectionSettingEntry> First = Setting->GetSettingValues();
	Setting->SetDefaults();
	TestEqual(TEXT("Repeated defaults do not append duplicate monitors"), Setting->GetSettingValues().Num(), First.Num());
	TSet<FName> Ids;
	for (const FSelectionSettingEntry& Entry : Setting->GetSettingValues())
	{
		TestFalse(TEXT("Monitor IDs are unique"), Ids.Contains(Entry.Id));
		Ids.Add(Entry.Id);
	}
	TestTrue(TEXT("Default belongs to available monitors, or is unset when none exist"),
		Ids.IsEmpty() ? FLimenDisplayMonitorTestAccess::DefaultId(Setting).IsNone() :
		Ids.Contains(FLimenDisplayMonitorTestAccess::DefaultId(Setting)));
	Setting->SetDefaultValue();
	TestEqual(TEXT("Default selection is initialized before first application"),
		Setting->GetCurrentValue().Id, FLimenDisplayMonitorTestAccess::DefaultId(Setting));
	// An automation run must never move a developer's physical game window.
	if (!FLimenDisplayMonitorTestAccess::CanMoveWindow())
	{
		Setting->PostDataLoaded();
		TestEqual(TEXT("Uninitialized saved selection falls back without an error"),
			Setting->GetAppliedValue().Id, FLimenDisplayMonitorTestAccess::DefaultId(Setting));
		FLimenDisplayMonitorTestAccess::SetStaleSelection(Setting);
		Setting->ApplySetting();
		TestEqual(TEXT("Fixture stores a disconnected saved selection"), Setting->GetAppliedValue().Id,
			FName(TEXT("DisconnectedRegressionMonitor")));
		Setting->PostDataLoaded();
		TestEqual(TEXT("Disconnected saved selection recovers to an available default without errors"),
			Setting->GetAppliedValue().Id, FLimenDisplayMonitorTestAccess::DefaultId(Setting));
	}
	else
	{
		AddInfo(TEXT("Physical-window apply checks intentionally omitted; run -RenderOffscreen for those assertions."));
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")))
	{
		TestFalse(TEXT("Offscreen rendering never repositions a physical window"), FLimenDisplayMonitorTestAccess::CanMoveWindow());
	}
	return true;
}

#endif