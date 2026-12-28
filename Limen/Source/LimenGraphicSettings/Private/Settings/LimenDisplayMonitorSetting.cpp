// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenDisplayMonitorSetting.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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
	return FSlateApplication::IsInitialized() &&
		FSlateApplication::Get().GetCachedDisplayMetricsByRef().MonitorInfo.Num() > 1 && bCanEditOverride;
}

void ULimenDisplayMonitorSetting::SetDefaults()
{
	Super::SetDefaults();
	if (WindowModeSetting.IsValid())
	{
		WindowModeSetting->OnSettingApplied.RemoveAll(this);
	}
	WindowModeSetting.Reset();
	bCanEditOverride = true;
	
	if (ULimenModularSettingsSubsystem* Owner = GetTypedOuter<ULimenModularSettingsSubsystem>();
		!bAllowEditIfWindowed && Owner)
	{
		WindowModeSetting = Owner->GetItem<ULimenWindowModeSetting>();
		if (WindowModeSetting.IsValid())
		{
			WindowModeSetting->OnSettingApplied.AddUObject(this, &ThisClass::WindowModeSettingApplied);
			WindowModeSettingApplied(WindowModeSetting.Get());
		}
	}
	
	PossibleSelections.Reset();
	DefaultSelectionId = NAME_None;
	if (!FSlateApplication::IsInitialized()) { return; }

	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);

	PossibleSelections.Reserve(DisplayMetrics.MonitorInfo.Num());
	
	for (const FMonitorInfo& Monitor : DisplayMetrics.MonitorInfo)
	{
		const FName MonitorId(Monitor.ID);
		if (MonitorId.IsNone() || PossibleSelections.Contains(MonitorId)) { continue; }

		FSelectionSettingEntry Entry;
		Entry.Id = MonitorId;
		Entry.SettingEntryDisplayText = FText::FromString(Monitor.FriendlyName);
		
		if (Monitor.bIsPrimary)
		{
			Entry.SettingEntryDescriptionText = PrimaryMonitorDescriptionTextFormat;
			DefaultSelectionId = Entry.Id;
		}
		else
		{
			Entry.SettingEntryDescriptionText = FText::Format(MonitorDescriptionTextFormat,
															  FText::AsCultureInvariant(Monitor.FriendlyName));
		}
		
		PossibleSelections.Push(MoveTemp(Entry));
	}
	if (DefaultSelectionId.IsNone() && !PossibleSelections.IsEmpty())
	{
		DefaultSelectionId = PossibleSelections[0].Id;
	}
}

void ULimenDisplayMonitorSetting::PostDataLoaded()
{
	ULimenSetting::PostDataLoaded();
	if (CanEdit() && IsValueValid(GetAppliedValue()))
	{
		SetNewValue(GetAppliedValue());
	}
	else
	{
		SetDefaultValue();
	}
	ApplySetting();
}

const FMonitorInfo* ULimenDisplayMonitorSetting::ResolveMonitor(const FDisplayMetrics& DisplayMetrics, FName MonitorId)
{
	const FMonitorInfo* Monitor = DisplayMetrics.MonitorInfo.FindByPredicate([MonitorId](const FMonitorInfo& Test)
	{
		return !MonitorId.IsNone() && FName(Test.ID) == MonitorId;
	});
	if (!Monitor)
	{
		Monitor = DisplayMetrics.MonitorInfo.FindByPredicate([](const FMonitorInfo& Test) { return Test.bIsPrimary; });
	}
	return Monitor ? Monitor : (DisplayMetrics.MonitorInfo.IsEmpty() ? nullptr : &DisplayMetrics.MonitorInfo[0]);
}

bool ULimenDisplayMonitorSetting::CanMoveGameWindow()
{
	return FSlateApplication::IsInitialized() && FApp::CanEverRender() && !IsRunningCommandlet() &&
		!FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) && GEngine && GEngine->GameViewport &&
		GEngine->GameViewport->GetWindow().IsValid();
}

void ULimenDisplayMonitorSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
#if WITH_EDITOR
	if (bApplySettingInEditor)
#endif
	{
		if (!CanMoveGameWindow()) { return; }
		const TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
		if (!GameWindow.IsValid()) { return; }
	
		FDisplayMetrics DisplayMetrics;
		FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);
	
		const FName TargetMonitorId = GetCurrentValue().Id;

		const FMonitorInfo* TargetMonitorPtr = ResolveMonitor(DisplayMetrics, TargetMonitorId);
		if (!TargetMonitorPtr) { return; }
	
		FVector2D TargetLocation;
		TargetLocation.X = TargetMonitorPtr->WorkArea.Left;
		TargetLocation.Y = TargetMonitorPtr->WorkArea.Top;
	
		GameWindow->MoveWindowTo(TargetLocation);
	}
}

void ULimenDisplayMonitorSetting::WindowModeSettingApplied(const ULimenSetting* Setting)
{
	if (!WindowModeSetting.IsValid() || WindowModeSetting.Get() != Setting) { return; }
	
	bCanEditOverride = WindowModeSetting->GetAppliedWindowMode() != EWindowMode::Windowed;
}


#undef LOCTEXT_NAMESPACE
