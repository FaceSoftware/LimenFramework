// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenDisplayMonitorSetting.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"


#define LOCTEXT_NAMESPACE "DisplayMonitorSetting"


ULimenDisplayMonitorSetting::ULimenDisplayMonitorSetting() : Super()
{
	DevelopmentName = TEXT("setting_displaymonitor");
	Category = LOCTEXT("Category", "Display");
	DisplayName = LOCTEXT("DisplayName", "Monitor");
	Description = LOCTEXT("Description", "The monitor which the game is displayed on.");

	MonitorDescriptionTextFormat = LOCTEXT("NonPrimaryMonitorEntryDescription", "Monitor with the name {MonitorName}.");
	PrimaryMonitorDescriptionTextFormat = LOCTEXT("PrimaryMonitorEntryDescription", "Your primary monitor.");
}

bool ULimenDisplayMonitorSetting::CanEdit() const
{
	return FSlateApplication::Get().GetCachedDisplayMetricsByRef().MonitorInfo.Num() > 1;
}

void ULimenDisplayMonitorSetting::SetDefaults()
{
	Super::SetDefaults();

	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);

	PossibleSelections.Reserve(DisplayMetrics.MonitorInfo.Num());
	
	for (const FMonitorInfo& Monitor : DisplayMetrics.MonitorInfo)
	{
		FSelectionSettingEntry Entry;
		Entry.Id = FName(Monitor.Name);
		Entry.SettingEntryDisplayText = FText::FromString(Monitor.FriendlyName);
		
		if (Monitor.bIsPrimary)
		{
			Entry.SettingEntryDescriptionText = PrimaryMonitorDescriptionTextFormat;
			DefaultSelectionId = FName(Entry.Id);
		}
		else
		{
			Entry.SettingEntryDescriptionText = FText::Format(MonitorDescriptionTextFormat,
															  FText::AsCultureInvariant(Monitor.FriendlyName));
		}
		
		PossibleSelections.Push(MoveTemp(Entry));
	}
}

void ULimenDisplayMonitorSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);

	const TSharedPtr<SWindow> GameWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	if (!GameWindow.IsValid()) { return; }
	
	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);
	
	const FName TargetMonitorId = GetCurrentValue().Id;

	const FMonitorInfo* TargetMonitorPtr = DisplayMetrics.MonitorInfo.FindByPredicate([&] (const FMonitorInfo& Test)
	{
		return Test.Name == TargetMonitorId;
	});
	
	checkf(TargetMonitorPtr, InvalidSelectionApplyAttemptMessage)
	
	FVector2D ScreenCenter;
	ScreenCenter.X = ((TargetMonitorPtr->WorkArea.Right - TargetMonitorPtr->WorkArea.Left) / 2.f) - (DisplayMetrics.PrimaryDisplayWidth / 2.f);
	ScreenCenter.Y = ((TargetMonitorPtr->WorkArea.Bottom - TargetMonitorPtr->WorkArea.Top) / 2.f) - (DisplayMetrics.PrimaryDisplayHeight / 2.f);
	
	GameWindow->MoveWindowTo(ScreenCenter);
}


#undef LOCTEXT_NAMESPACE
