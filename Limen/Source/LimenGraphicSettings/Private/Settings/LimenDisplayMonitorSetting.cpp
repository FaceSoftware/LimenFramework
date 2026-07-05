// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenDisplayMonitorSetting.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Settings/LimenWindowModeSetting.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "DisplayMonitorSetting"


ULimenDisplayMonitorSetting::ULimenDisplayMonitorSetting() : Super()
{
	DevelopmentName = TEXT("setting_displaymonitor");
	Category = LOCTEXT("Category", "Display");
	DisplayName = LOCTEXT("DisplayName", "Monitor");
	Description = LOCTEXT("Description", "The monitor which the game is displayed on.");

	MonitorDescriptionTextFormat = LOCTEXT("NonPrimaryMonitorEntryDescription", "Monitor with the name {0}.");
	PrimaryMonitorDescriptionTextFormat = LOCTEXT("PrimaryMonitorEntryDescription", "Your primary monitor.");
	
#if WITH_EDITORONLY_DATA
	bApplySettingInEditor = false;
#endif
	
	bCanEditOverride = true;
	bAllowEditIfWindowed = true;
}

bool ULimenDisplayMonitorSetting::CanEdit() const
{
	return FSlateApplication::Get().GetCachedDisplayMetricsByRef().MonitorInfo.Num() > 1 && bCanEditOverride;
}

void ULimenDisplayMonitorSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (!bAllowEditIfWindowed)
	{
		WindowModeSetting = GetOwnerSubsystem()->GetItem<ULimenWindowModeSetting>();
		if (WindowModeSetting.IsValid())
		{
			WindowModeSetting->OnSettingApplied.AddUObject(this, &ThisClass::WindowModeSettingApplied);
		}
	}
	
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
	
#if WITH_EDITOR
	if (bApplySettingInEditor)
#endif
	{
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
		ScreenCenter.X = ((TargetMonitorPtr->WorkArea.Right - TargetMonitorPtr->WorkArea.Left) / 2.f);
		ScreenCenter.Y = ((TargetMonitorPtr->WorkArea.Bottom - TargetMonitorPtr->WorkArea.Top) / 2.f);
	
		GameWindow->MoveWindowTo(ScreenCenter);
	}
}

void ULimenDisplayMonitorSetting::WindowModeSettingApplied(const ULimenSetting* Setting)
{
	check(WindowModeSetting == Setting)
	
	bCanEditOverride = WindowModeSetting->GetAppliedWindowMode() != EWindowMode::Windowed;
}


#undef LOCTEXT_NAMESPACE
